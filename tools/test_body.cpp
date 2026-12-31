// who ends up in what, with the game's clothes faked
#include "fake.h"
#include "body.h"
#include "closet.h"
#include "dress.h"
#include "kits.h"
#include "outfits.h"
#include <algorithm>
#include <set>
using fake::check;

static const Ped kMe{1, 0}, kHer{2, 0}, kStreet{3, 0}, kDouble{4, 0};
static std::map<uint64_t, std::vector<uint32_t>> g_on;
static std::map<uint64_t, uint32_t> g_is = {{1, 0x072B3FF4}, {2, 0xD058819F}, {3, 5}, {4, 0}};
static std::vector<closet::Owned> g_closet;
static std::vector<Ped> g_near = {kMe, kStreet, kHer};
static int g_built, g_kept[2] = {-2, -2};
static bool g_visible = true, g_builds = true, g_ready = true;
static int g_slow = 0;
static uint32_t g_hair = 1;

namespace kits {
int add() { return 1; }
int of(uint32_t i) { for (int k = 0; k < kMany; k++) if (kCostumes[k].item == i) return k; return -1; }
int named(const char*) { return -1; }
uint32_t layer(uint32_t) { return 0; }
bool clothing(uint32_t) { return true; }
bool shows(uint32_t i) { return i == 0xBBBB; }
bool top(uint32_t i) { return i == 0x6666; }
uint32_t bald(uint32_t i) { return i == 0x7777 ? 0x612D31EA : 0; }
}
static const bool* g_others = nullptr;
namespace dress {
bool others() { return !g_others || *g_others; }
Look pieces(const Ped& p) { Look l; for (uint32_t i : g_on[p.a]) { Piece x; x.item = i; l.push_back(x); } return l; }
int ours(const Look& l) { for (const Piece& p : l) if (const int i = kits::of(p.item); i >= 0) return i; return -1; }
bool put(const Ped& p, int c, bool) { g_on[p.a].push_back(kits::kCostumes[c].item); return true; }
bool give(const Ped& p, const Piece& x) { if (g_slow > 0) return g_slow--, false; g_on[p.a].push_back(x.item); if (x.item == 0x7777) g_hair = x.state; return true; }
void off(const Ped& p, uint32_t i) { auto& v = g_on[p.a]; v.erase(std::remove(v.begin(), v.end(), i), v.end()); }
Look strip(const Ped& p, const Look& now, int c, bool over) {
    Look gone;
    for (const Piece& x : now) if (const int i = kits::of(x.item); i >= 0 ? i != c : kits::shows(x.item) || (kits::kCostumes[c].who >= kits::kPeople && kits::top(x.item)) || (over && kits::sheds(x.item))) off(p, x.item), gone.push_back(x);
    return gone;
}
}
namespace closet {
std::vector<Owned> all(const Ped&) { return g_closet; }
void mark(const Ped&, const Owned&) {}
bool wear(const Ped& p, const Owned& o, const std::vector<uint32_t>&) {
    if (!g_builds) return false;
    g_built++;
    g_on[p.a] = {0x2222, 0x7777, o.item};
    for (Owned& x : g_closet) x.worn = x.item == o.item;
    return true;
}
}
namespace outfits {
int who(const Ped& p) { return g_is[p.a] == 0x072B3FF4 ? 0 : g_is[p.a] == 0xD058819F ? 1 : -1; }
bool ready(int) { return g_ready; }
const closet::Owned* worn(const std::vector<closet::Owned>& all) { for (const auto& o : all) if (o.worn && kits::of(o.item) >= 0) return &o; return nullptr; }
int kept(int w) { return g_kept[w]; }
void keep(int w, int c) { g_kept[w] = c; }
}
extern "C" int worldGetAll(int, Entity* out, int) { std::copy(g_near.begin(), g_near.end(), out); return static_cast<int>(g_near.size()); }

static int g_part = 0;
int main() {
    fake::natives[0x805BFB3500369134ull] = [](const fake::Args& a) { return int(g_visible || a.a[0] != 1); };
    fake::natives[0xA848BFF0F7C2B682ull] = [](const fake::Args&) { return int(!g_visible); };
    fake::natives[0xD1F0E9882BD42914ull] = [](const fake::Args&) { return 1; };
    fake::natives[0x6DEF2C9A2589560Cull] = [](const fake::Args& a) { return int(a.a[0] == 4 ? 1 : a.a[0]); };
    fake::natives[0x6C660BB25792A0F9ull] = [](const fake::Args& a) { return Vector3{a.a[0] == 5 ? 4000.f : 1.f, 0, 0}; };
    const auto item = [](int c) { return kits::kCostumes[c].item; };
    const auto on = [&](const Ped& p) { return dress::ours(dress::pieces(p)); };
    const auto own = [](uint32_t i, bool w) { closet::Owned o; o.item = i, o.slot = 9, o.worn = w; return o; };
    double t = 100;
    Settings set;
    body::Scene s;
    s.me = kMe, s.who = 0;
    const auto run = [&](double lasts) { for (const double end = t + lasts; t < end; t += 0.02) body::step(s, set, t); };
    const std::vector<uint32_t> jeans = {0x2222, 0x5555, 0xBBBB, 0x7777};
    g_on[1] = g_on[2] = g_on[3] = jeans;
    g_closet = {own(0x5555, true), own(item(0), false), own(item(1), false)};

    run(2);
    check(g_on[1] == jeans && g_on[3] == jeans, "Jason stays Jason until he is told, so does the street");
    check(on(kHer) == 10 && body::other() == kHer && body::on(1) == 10, "Lucia is DIO");
    check(std::count(g_on[2].begin(), g_on[2].end(), 0xBBBBu) == 0, "without her glasses");
    const auto has = [&](const Ped& p, uint32_t i) { return std::count(g_on[p.a].begin(), g_on[p.a].end(), i); };
    check(has(kHer, 0x7777) == 1 && has(kHer, 0x5555), "her head back on under his, or she has no voice");
    check(g_hair == 0x612D31EA, "with nothing of it showing");
    set.outfit = 4, run(2);
    check(on(kHer) == 13 && std::count(g_on[2].begin(), g_on[2].end(), item(10)) == 0, "in another costume");
    g_slow = 5, set.lucia = false, run(4);
    check(on(kHer) == -1 && std::count(g_on[2].begin(), g_on[2].end(), 0xBBBBu) == 1, "and herself again");
    check(has(kHer, 0x7777) == 1 && g_on[2].size() == jeans.size(), "hair too, however long it takes to load");
    check(g_hair == 0, "the way it was");
    set.lucia = true;

    const auto choose = [&](uint32_t what) {
        g_visible = false, run(3);
        for (auto& o : g_closet) o.worn = o.item == what;
        g_on[1] = {0x2222, 0x7777, what};
        g_visible = true, run(2);
    };
    g_ready = false, g_kept[0] = 0, run(10);
    check(on(kMe) == 0 && !g_built, "left as Jotaro: over his clothes until the wardrobe is there");
    g_ready = true, run(10);
    check(on(kMe) == 0 && g_built == 1 && g_closet[1].worn && has(kMe, 0x7777) == 1, "then the proper way, once");
    g_visible = false, run(3), g_visible = true, run(30);
    check(on(kMe) == 0 && g_kept[0] == 0 && g_built == 1, "a look in the wardrobe changes nothing");
    for (auto& o : g_closet) o.worn = false;
    run(10);
    g_kept[0] = 1, run(10);
    check(on(kMe) == 1 && g_kept[0] == 1, "changed while the wardrobe never knew he had one on");
    g_built = 0;
    choose(item(0));
    check(on(kMe) == 0 && g_kept[0] == 0, "Jotaro out of the wardrobe");
    check(has(kMe, 0x7777) == 1, "made by the game, his hair is left to it");
    choose(item(1));
    check(on(kMe) == 1 && g_kept[0] == 1, "another of his");
    run(30);
    s.story = true, g_on[1] = jeans, run(1);
    check(on(kMe) == 1 && !g_built, "a cutscene in his own clothes: put on over them");
    check(has(kMe, 0x7777) == 1, "with a head to talk with");
    s.story = false;
    g_on[1] = jeans;
    for (auto& o : g_closet) o.worn = o.item == 0x5555;
    run(3);
    check(on(kMe) == 1 && !g_built && g_closet[0].worn, "a mission changed his clothes: over them, what he really wears is the mission's");
    run(120);
    check(on(kMe) == 1 && !g_built && g_closet[0].worn && g_kept[0] == 1, "and it stays so until it is over");
    g_on[1] = jeans, run(3);
    check(on(kMe) == 1 && g_kept[0] == 1 && !g_built, "every time, out of nowhere too");
    g_near.push_back(kDouble), g_on[4] = {0x2222, 0x7777, item(0)};
    g_visible = false, run(2);
    check(on(kDouble) == 1 && !has(kDouble, item(0)), "his double at the wardrobe wears what he does");
    g_on[4] = jeans, run(5);
    check(g_on[4] == jeans, "and tries on the rest in peace");
    g_near.pop_back(), g_visible = true, run(30);
    check(on(kMe) == 1 && g_kept[0] == 1, "with nothing changed after");
    choose(0x5555);
    run(5);
    check(on(kMe) == -1 && g_kept[0] == -1, "his own clothes out of the wardrobe stay on");
    run(40);
    check(on(kMe) == -1, "for good");
    choose(item(0)), run(40);
    for (auto& o : g_closet) o.worn = o.item == 0x5555;
    g_on[1] = jeans, run(3);
    check(on(kMe) == 0 && g_kept[0] == 0, "nobody but him takes Jotaro off");

    s.me = kHer, s.who = 1, g_on[2] = jeans;
    g_closet = {own(0x5555, true), own(item(8), false), own(item(9), false)};
    g_kept[0] = 2, g_on[1] = jeans;
    run(3);
    check(on(kHer) == 11 - 0 || on(kHer) >= 8, "played, she starts as the settings have it");
    check(on(kMe) == 2, "and he stays as he was left");
    g_kept[1] = 9, run(4);
    check(on(kHer) == 9, "another one for her");
    s.me = kMe, s.who = 0, g_closet = {own(0x5555, true)}, run(4);
    check(on(kHer) == 9 && on(kMe) == 2, "and she keeps it when he is played again");
    g_kept[1] = -1, run(4);
    check(on(kHer) == -1, "her own clothes as well");
    g_kept[1] = 9, set.lucia = false, run(4);
    check(on(kHer) == -1, "and nothing of it with her switched off");
    set.lucia = true, g_kept[1] = -2, s.me = kHer, s.who = 1, g_closet = {own(0x5555, true), own(item(8), false), own(item(9), false)}, run(4);
    const Ped parked{5, 0}, twin{6, 0};
    g_is[5] = 0x072B3FF4, g_is[6] = 0xD058819F, g_on[5] = g_on[6] = jeans;
    g_near.insert(g_near.begin(), parked), g_near.push_back(twin), run(3);
    check(on(kMe) == 2 && on(parked) == -1 && on(twin) == -1, "of two of him the near one is meant");
    s.story = true, run(3);
    check(on(kMe) == 2 && on(parked) == -1 && on(twin) >= 8, "a cutscene's own copy of her too, not the one parked far away");
    // Cal is known by his model, all of it
    const Ped cal{7, 0}, like{8, 0};
    fake::natives[0x6DEF2C9A2589560Cull] = [](const fake::Args& a) { return a.a[0] == 7 ? kits::kCast[g_part].model : a.a[0] == 8 ? kits::kCast[g_part].model & 0xFFFFFFFF : a.a[0]; };
    static bool made = false, others = false;
    g_others = &others;
    fake::natives[0x273014C35F437051ull] = [](const fake::Args&) { return made ? 1 : 0; };
    g_on[7] = g_on[8] = jeans, g_near.push_back(cal), g_near.push_back(like), run(30);
    check(on(cal) == -1 && g_on[7] == jeans, "nobody is touched while the game is still making them");
    made = true, run(3);
    check(on(cal) == -1, "nor when the game can't take it");
    others = true, run(3);
    made = false;
    check(on(cal) == kits::first(kits::Cal) && g_on[8] == jeans, "Cal is Kakyoin, somebody else isn't");
    check(has(cal, 0x7777) == 1 && !has(cal, 0xBBBB), "with a head to talk with");
    s.story = false, run(3);
    check(on(cal) == kits::first(kits::Cal) && body::other() == kHer == false, "outside of a cutscene too");
    g_on[7] = jeans, run(2);
    check(on(cal) == kits::first(kits::Cal), "whatever they dress him in");
    g_on[7] = jeans, g_on[7].push_back(0x6666), run(4);
    check(on(cal) == kits::first(kits::Cal) && !has(cal, 0x6666) && has(cal, 0x7777) == 1, "without a shirt of his own over it");
    g_on[7] = jeans, run(2);
    set.cast = false, run(3);
    check(on(cal) == -1 && has(cal, 0xBBBB) == 1 && g_on[7].size() == jeans.size(), "and himself again");
    made = true, set.cast = true, run(2), g_near.pop_back(), g_near.pop_back(), run(2);
    int right = 0;
    for (g_part = 0; g_part < static_cast<int>(std::size(kits::kCast)); g_part++) {
        g_on[7] = jeans, g_near.push_back(cal), run(3);
        right += on(cal) == kits::first(kits::kCast[g_part].who) && kits::kCostumes[on(cal)].who == kits::kCast[g_part].who;
        g_near.pop_back(), run(2);
    }
    check(right == static_cast<int>(std::size(kits::kCast)) && kits::kCast[right - 1].who == kits::kEverybody - 1, "and everybody else in the story");
    printf("%d failed\n", fake::bad);
    return fake::bad != 0;
}
