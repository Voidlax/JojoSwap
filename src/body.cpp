#include "body.h"
#include "closet.h"
#include "dress.h"
#include "natives.h"
#include "outfits.h"

#include <algorithm>
#include <unordered_map>

namespace body {
namespace {

constexpr double kLook = 0.25, kLookAround = 0.5, kSure = 0.6, kAfterMenu = 8, kAfterStory = 20, kProperly = 6, kGiveUp = 15, kLoaded = 60, kDouble = 4;

struct Body {
    Ped ped{};
    int on = -1, tries = 0;
    bool was = false;   // had it on
    bool over = false;  // over their own, not made anew by the game
    bool whole = false;  // the game is done making them
    double since = 0;
    double next = 0, missing = -1, asked = -9, proper = -9, owes = 0, shed = 0;
    dress::Look gone;  // their own, taken off
    dress::Look owed;  // on its way back to them
    std::unordered_map<uint32_t, std::pair<double, int>> fights;  // when it was last taken off, how often in a row
    dress::Look again;            // parts of the head, back on once ours is there: they come back bald
    std::vector<uint32_t> bald;  // those that did. she has no voice without them
} g_who[4];  // the player, the other one, and whoever else a cutscene brings that is one of them
std::vector<std::pair<int, Body>> g_cast;  // the others of the story

bool g_menu = false;
double g_hidden = -1, g_menuAt = -99, g_storyAt = -99, g_around = 0;
Ped g_pretend{};
int g_pretendWho = -1;
std::vector<uint32_t> g_before;  // worn when the wardrobe opened
bool g_noted = false;
bool g_proper[kits::kPeople];  // the wardrobe has been told, or a mission dressed them: hands off what is really worn

bool nobody(const Ped& p) { return !p.valid() || !ENTITY::DOES_ENTITY_EXIST(p); }

// the old one can still be under the new one. LATEST: the one that isn't WANT, if there are two
int onOf(const dress::Look& now, int want, bool latest) {
    int on = -1;
    for (const dress::Piece& p : now) {
        const int i = kits::of(p.item);
        if (i >= 0 && (on < 0 || (i == want) != latest)) on = i;
    }
    return on;
}

void keepFor(Body& b, const dress::Piece& p) {
    if (kits::of(p.item) < 0 && p.item != kits::kCrate && std::find(b.gone.begin(), b.gone.end(), p) == b.gone.end() && b.gone.size() < 32) b.gone.push_back(p);
}

void put(Body& b, int costume, double t) {
    const bool ask = t - b.asked > 1;
    if (ask) b.asked = t;
    if (!dress::put(b.ped, costume, ask)) { b.next = 0; return; }
    b.next = t + kLook, b.over = true, b.again.clear(), b.bald.clear();
    for (const dress::Piece& p : b.owed) keepFor(b, p);
    b.owed.clear();
    if (++b.tries == 1 || b.tries == 40) {
        char line[96];
        snprintf(line, sizeof line, "JojoSwap: %s put on %s%s", kits::kCostumes[costume].id, &b == g_who ? "the player" : kits::kCostumes[costume].who >= kits::kPeople ? "one of the story" : "the other one", b.tries > 1 ? ", again and again" : "");
        logLine(line);
    }
}

void back(Body& b, double t) {
    if (b.on >= 0) dress::off(b.ped, kits::kCostumes[b.on].item);
    for (const uint32_t i : b.bald) dress::off(b.ped, i);
    for (const dress::Piece& p : b.gone) if (!dress::give(b.ped, p)) b.owed.push_back(p);
    b.gone.clear(), b.again.clear(), b.bald.clear(), b.on = -1, b.over = false, b.owes = t;
}

void settle(Body& b, const dress::Look& now, double t) {
    if (t - b.owes > kGiveUp) b.owed.clear();
    std::erase_if(b.owed, [&](const dress::Piece& p) { return std::find(now.begin(), now.end(), p) != now.end() || dress::give(b.ped, p); });
}

// what the game keeps putting back on him stays on
void tidy(Body& b, const dress::Look& now, int costume, double t) {
    if (t - b.shed > kGiveUp) b.again.clear();
    std::erase_if(b.again, [&](const dress::Piece& p) { return dress::give(b.ped, p) ? b.bald.push_back(p.item), true : false; });
    dress::Look rest;
    for (const dress::Piece& p : now) {
        if (std::find(b.bald.begin(), b.bald.end(), p.item) != b.bald.end()) continue;
        const auto it = b.fights.find(p.item);
        if (kits::of(p.item) >= 0 || it == b.fights.end() || it->second.second < 4) rest.push_back(p);
    }
    for (const dress::Piece& p : dress::strip(b.ped, rest, costume, b.over)) {
        keepFor(b, p);
        if (kits::of(p.item) < 0 && !kits::shows(p.item) && !kits::top(p.item)) { b.again.push_back(p), b.again.back().state = kits::bald(p.item), b.shed = t; continue; }
        if (kits::of(p.item) >= 0) continue;
        auto& [at, times] = b.fights[p.item];
        times = t - at < 3 ? times + 1 : 1, at = t;
        if (times != 4) continue;
        char line[96];
        snprintf(line, sizeof line, "JojoSwap: %08x on %08x keeps coming back, it stays", p.item, kits::layer(p.item));
        logLine(line);
    }
}

// the wardrobe hides him and dresses a double
void menuNow(const Ped& me, double t) {
    if (ENTITY::IS_ENTITY_VISIBLE(me) || !ENTITY::_IS_ENTITY_FROZEN(me)) g_hidden = -1;
    else if (g_hidden < 0) g_hidden = t;
    g_menu = g_hidden >= 0 && t - g_hidden > 0.15;
    if (g_menu) g_menuAt = t;
}

// ours is still worn and it isn't being shown anything he doesn't have on
bool cameIn(const Ped& me, int costume, const dress::Look& now, const dress::Look& first) {
    const std::vector<closet::Owned> all = closet::all(me);
    const closet::Owned* o = outfits::worn(all);
    if (!o || kits::of(o->item) != costume) return false;
    return std::all_of(now.begin(), now.end(), [&](const dress::Piece& p) {
        return p.item == kits::kCrate || std::any_of(first.begin(), first.end(), [&](const dress::Piece& f) { return f.item == p.item; }) ||
               std::any_of(all.begin(), all.end(), [&](const closet::Owned& c) { return c.worn && c.item == p.item; });
    });
}

// it comes in what was last chosen there, not in what he has on
void twin(const Scene& s, double t) {
    static bool done = false;
    static double next = 0, off = -1;
    static dress::Look first;
    if (g_hidden < 0) return first.clear(), off = -1, void(done = false);
    const int on = g_who[0].on;
    if (!g_menu || on < 0 || kits::kCostumes[on].who != s.who || t < next) return;
    if (done ? first.empty() : t - g_hidden > kDouble) return;
    next = t + 0.1;
    static Entity all[512];
    const int n = worldGetAll(VH_WORLD_PEDS, all, 512);
    const auto model = ENTITY::GET_ENTITY_MODEL(s.me);  // nobody to the game, only a copy of him
    for (int i = 0; i < n; i++) {
        if (all[i] == s.me || all[i] == g_pretend || ENTITY::GET_ENTITY_MODEL(all[i]) != model || !ENTITY::IS_ENTITY_VISIBLE(all[i])) continue;
        const dress::Look now = dress::pieces(all[i]);
        if (now.empty()) continue;
        const bool has = onOf(now, on, false) == on;
        if (!done) {
            if (first.empty()) first = now;
            if (has) dress::strip(all[i], now, on, true), done = true;
            else dress::put(all[i], on, true);
        } else if (has) {
            if (off >= 0) dress::strip(all[i], now, on, true);
            off = -1;
        } else if (!cameIn(s.me, on, now, first)) {
            off = -1;
        } else if (off < 0) {
            off = t;
        } else if (t - off > 0.3) {
            dress::put(all[i], on, true);  // out of a list it is back in what he came in
        }
        return;
    }
}

int wanted(int who, const Settings& set, bool played) {
    const int hers = kits::first(kits::Lucia) + std::clamp(set.outfit, 1, kits::kHers) - 1;
    if (who == kits::Jason) return outfits::kept(who);
    if ((played || set.lucia) && outfits::kept(who) != -2) return outfits::kept(who);
    return set.lucia ? hers : -1;
}

// so the wardrobe knows too
bool properly(Body& b, const Scene& s, const std::vector<closet::Owned>& all, int costume, double t) {
    if (g_proper[s.who] || !outfits::ready(s.who) || t - b.proper < kProperly) return false;
    b.proper = t;
    for (const closet::Owned& o : all) {
        if (o.item != kits::kCostumes[costume].item || !closet::wear(s.me, o)) continue;
        g_proper[s.who] = true;
        b.tries++, b.next = t + 1, b.over = false, b.gone.clear(), b.owed.clear(), b.again.clear(), b.bald.clear();
        return true;
    }
    return false;
}

// a hat or glasses there took ours off with it
bool onlySmall(const std::vector<closet::Owned>& all) {
    bool some = false;
    for (const closet::Owned& o : all) {
        if (!o.worn || std::find(g_before.begin(), g_before.end(), o.item) != g_before.end()) continue;
        if (kits::clothing(o.item)) return false;
        some = true;
    }
    return some;
}

void player(const Scene& s, const Settings& set, double t) {
    Body& b = g_who[0];
    if (b.ped != s.me) b = {}, b.ped = s.me, b.missing = -1, b.since = t;
    if (s.who < 0) return void(b.on = -1);
    menuNow(s.me, t);
    if (s.story) g_storyAt = t;
    if (g_menu) b.over = false, b.fights.clear();
    if (!g_menu) g_noted = false;
    else if (!g_noted) {
        g_noted = true, g_before.clear();
        std::vector<closet::Owned> all = closet::all(s.me);
        if (b.on >= 0 && b.on == wanted(s.who, set, true) && !outfits::worn(all) && outfits::ready(s.who)) {
            for (const closet::Owned& o : all) if (o.item == kits::kCostumes[b.on].item) { closet::mark(s.me, o); break; }
            all = closet::all(s.me);
        }
        for (const closet::Owned& o : all) if (o.worn) g_before.push_back(o.item);
    }
    twin(s, t);
    if (g_menu || t < b.next) return;
    b.next = t + kLook;
    const dress::Look now = dress::pieces(s.me);
    if (now.empty()) return;
    int want = wanted(s.who, set, true);
    b.on = onOf(now, want, t - g_menuAt < kAfterMenu);
    if (b.on >= 0 && kits::kCostumes[b.on].who == s.who && b.on != want) {
        // chosen at the wardrobe just now, or it was never written down
        if (t - g_menuAt < kAfterMenu || want < 0) outfits::keep(s.who, want = b.on);
    }
    if (want < 0) {
        if (b.on >= 0) back(b, t);
        else b.gone.clear(), settle(b, now, t);
        return;
    }
    if (b.on == want) {
        b.missing = -1, b.was = true;
        if (b.over && !s.story && t - g_storyAt > kAfterStory && properly(b, s, closet::all(s.me), want, t)) return;
        if (t - g_menuAt > 1) tidy(b, now, want, t);
        return;
    }
    if (b.missing < 0) b.missing = t;
    if (t - b.missing < kSure && !s.story) return;  // it is gone for a moment whenever the game dresses him
    if (b.was && b.on < 0 && t - b.since > kLoaded && t - g_menuAt >= kAfterMenu) g_proper[s.who] = true;
    if (!s.story) {
        const std::vector<closet::Owned> all = closet::all(s.me);
        const closet::Owned* worn = outfits::worn(all);
        const bool his = t - g_menuAt < kAfterMenu;
        if (!worn && b.on < 0 && !all.empty() && outfits::ready(s.who) && his && outfits::kept(s.who) >= 0 && b.was) {
            if (onlySmall(all)) {
                g_proper[s.who] = false, b.proper = -9;
                if (properly(b, s, all, want, t)) return;
            }
            outfits::keep(s.who, -1), b.gone.clear(), b.was = false;  // something else out of the wardrobe
            return;
        }
        if (properly(b, s, all, want, t)) return;
    }
    put(b, want, t);
}

void lookAround(const Scene& s) {
    struct Near { float d; Ped ped; bool twin; };
    std::vector<Near> found;
    static Entity all[512];
    const Vector3 me = ENTITY::GET_ENTITY_COORDS(s.me, FALSE);
    const int n = std::min(worldGetAll(VH_WORLD_PEDS, all, 512), 512);
    for (int i = 0; i < n; i++) {
        if (all[i] == s.me) continue;
        const int who = all[i] == g_pretend ? g_pretendWho : outfits::who(all[i]);
        if (who < 0 || (who == s.who && !s.story)) continue;  // his double has its own mind outside of them
        const Vector3 at = ENTITY::GET_ENTITY_COORDS(all[i], FALSE);
        const float x = at.x - me.x, y = at.y - me.y, z = at.z - me.z;
        found.push_back({all[i] == g_pretend ? -1 : x * x + y * y + z * z, all[i], who == s.who});
    }
    std::stable_sort(found.begin(), found.end(), [](const Near& a, const Near& b) { return a.twin != b.twin ? b.twin : a.d < b.d; });
    Ped want[4]{};
    if (!found.empty() && !found[0].twin) want[1] = found[0].ped;
    if (s.story)
        for (const Near& o : found) {
            if (o.ped == want[1] || o.d > 100 * 100) continue;
            if (!want[2].valid()) want[2] = o.ped;
            else if (!want[3].valid()) want[3] = o.ped;
        }
    // everyone keeps what was taken off them, whatever place they get
    Body old[4];
    for (int i = 1; i < 4; i++) old[i] = std::move(g_who[i]);
    for (int i = 1; i < 4; i++) {
        g_who[i] = {}, g_who[i].ped = want[i];
        for (int k = 1; k < 4; k++) if (want[i].valid() && old[k].ped == want[i]) { g_who[i] = std::move(old[k]), old[k] = {}; break; }
    }
}

void wear(Body& b, int want, double t) {
    b.next = t + kLook;
    const dress::Look now = dress::pieces(b.ped);
    if (now.empty()) return;
    b.on = onOf(now, want, false);
    if (want < 0) { b.on >= 0 ? back(b, t) : settle(b, now, t); return; }
    if (b.on == want) tidy(b, now, want, t);
    else {
        // dressed in something new, what he had before is no use
        const auto loose = [](const dress::Piece& p) { return kits::of(p.item) < 0 && (kits::shows(p.item) || kits::top(p.item)); };
        if (b.on < 0 && std::any_of(now.begin(), now.end(), loose)) std::erase_if(b.gone, loose);
        put(b, want, t);
    }
}

void other(Body& b, const Scene& s, const Settings& set, double t) {
    if (!b.ped.valid() || t < b.next) return;
    if (nobody(b.ped)) return void(b = {});
    const int who = b.ped == g_pretend ? g_pretendWho : outfits::who(b.ped);
    if (who >= 0) wear(b, wanted(who, set, who == s.who), t);
    else b.next = t + kLook;
}

int castAs(const Ped& ped) {
    const uint64_t model = vh::invoke<uint64_t>(0x6DEF2C9A2589560Cull, ped);
    for (const kits::Part& p : kits::kCast) if (p.model == model) return p.who;
    return -1;
}

void lookForCast(const Scene& s) {
    static Entity all[512];
    const int n = std::clamp(worldGetAll(VH_WORLD_PEDS, all, 512), 0, 512);
    std::erase_if(g_cast, [&](const auto& c) { return std::find(all, all + n, c.second.ped) == all + n; });
    for (int i = 0; i < n; i++) {
        if (all[i] == s.me || std::any_of(g_cast.begin(), g_cast.end(), [&](const auto& c) { return c.second.ped == all[i]; })) continue;
        const int who = castAs(all[i]);
        if (who < 0) continue;
        g_cast.push_back({who, {}});
        g_cast.back().second.ped = all[i];
    }
}

void cast(const Settings& set, double t) {
    for (auto& [who, b] : g_cast) {
        if (t < b.next || nobody(b.ped)) continue;
        // whoever made them waits for that, and it never comes with ours on
        if (!b.whole && !(b.whole = PED::IS_PED_READY_TO_RENDER(b.ped) || dress::ours(dress::pieces(b.ped)) >= 0)) continue;
        wear(b, set.cast && dress::others() ? kits::first(static_cast<kits::Who>(who)) : -1, t);
    }
}

void others(const Scene& s, const Settings& set, double t) {
    if (t >= g_around) {
        g_around = t + kLookAround;
        if (!g_menu) lookAround(s);
        lookForCast(s);
    }
    cast(set, t);
    for (int i = 1; i < 4; i++) other(g_who[i], s, set, t);
}

}  // namespace

void step(const Scene& scene, const Settings& set, double t) {
    if (kits::add() <= 0) return;
    player(scene, set, t);
    others(scene, set, t);
}
void forget() {
    for (Body& b : g_who) b = {};
    g_cast.clear();
    for (bool& p : g_proper) p = false;
}
void undress() {
    for (Body& b : g_who) if (!nobody(b.ped) && b.on >= 0) back(b, 0);
    for (auto& [who, b] : g_cast) if (!nobody(b.ped) && b.on >= 0) back(b, 0);
    forget();
}
Ped other() { return nobody(g_who[1].ped) ? Ped{} : g_who[1].ped; }
int on(int slot) { return g_who[slot].on; }
bool menu() { return g_menu; }
void pretend(const Ped& ped, int who) { g_pretend = ped, g_pretendWho = who; }

}  // namespace body
