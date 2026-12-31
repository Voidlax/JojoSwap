#ifdef JOJO_DEV
#include "dev.h"
#include "body.h"
#include "closet.h"
#include "dress.h"
#include "kits.h"
#include "names.h"
#include "natives.h"
#include "outfits.h"
#include "settings.h"
#include "subs.h"
#include "vec.h"
#include "voice.h"

#include <vector>
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>

namespace dev {
namespace {
std::ofstream g_log;
std::wstring folder;
struct { int cam = -1; bool on = false; float around = 0, away = 4, up = 0.6f; } g_view;
struct { std::string name; double from = 0, until = -1, gap = 0.1, next = 0; int n = 0; } g_film;
Ped g_made{};
bool g_listen = false;

void say(const char* f, ...) {
    char s[2048];
    va_list a;
    va_start(a, f), vsnprintf(s, sizeof(s), f, a), va_end(a);
    g_log << s << std::endl;
}
// what keeps the game's own subtitles off the screen, 1794606036
template <class T> T peek(uint64_t at) {
    T v{};
    SIZE_T n = 0;
    if (at) ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(at), &v, sizeof v, &n);
    return v;
}
void hud() {
    size_t size = 0;
    const uint64_t m = reinterpret_cast<uint64_t>(getGameImage(&size));
    const uint64_t d = peek<uint64_t>(m + 0xab83dc8), t = peek<uint64_t>(m + 0xa02d008), list = peek<uint64_t>(t + 8), c = peek<uint64_t>(m + 0x999abd8), ctx = peek<uint64_t>(c + 0x20);
    say("subs data %d queue %u/%u of %u names %d mode %d up %d manager %d count %d ours '%s' wide %.4f", d != 0, peek<uint32_t>(d + 0xc4), peek<uint32_t>(d + 0xc8), peek<uint32_t>(d + 0xc0), peek<uint8_t>(d + 0xe0), peek<uint8_t>(d + 0xe1),
        peek<uint8_t>(d + 0x9c), peek<uint64_t>(m + 0x9e24da8) != 0, hudSubtitleCount(), subs::now().c_str(), subs::width());
    say("subs gate %d view %u gone %u flag %d", peek<uint8_t>(m + 0x9a62df8), peek<uint32_t>(m + 0x7453ed0), peek<uint32_t>(peek<uint64_t>(m + 0x9e24df8) + 0x14), peek<uint8_t>(m + 0x74f6ba8));
    for (int i = 0, n = peek<uint16_t>(t + 0x10); i < n; i++) {
        const uint32_t h = peek<uint32_t>(list + 8 * i), v = peek<uint32_t>(list + 8 * i + 4);
        for (const uint32_t w : {0x1CF2E9E6u, 0xBA895378u, 0x2932E236u, 4u, 0xFE001AC6u, 507u, 1002u, 1003u, 0x8A2DC969u}) if (h == w) say("subs state %08X %u", h, v);
    }
    bool in = false;
    for (int i = 0, n = peek<uint16_t>(c + 0x28); i < n; i++) in |= peek<uint32_t>(ctx + 16 * i) == 0xA053BDA2;
    say("subs states %u contexts %u, ours %d", peek<uint16_t>(t + 0x10), peek<uint16_t>(c + 0x28), in);
}
std::vector<Ped> theirs(const Vector3& p, float r) {
    static Entity all[512];
    std::vector<Ped> found;
    const int n = std::clamp(worldGetAll(VH_WORLD_PEDS, all, 512), 0, 512);
    for (int i = 0; i < n; i++) {
        const uint64_t model = vh::invoke<uint64_t>(0x6DEF2C9A2589560Cull, all[i]);
        const Vector3 q = ENTITY::GET_ENTITY_COORDS(all[i], FALSE);
        if (std::hypot(q.x - p.x, q.y - p.y, q.z - p.z) < r && std::any_of(std::begin(kits::kCast), std::end(kits::kCast), [&](const kits::Part& c) { return c.model == model; })) found.push_back(all[i]);
    }
    return found;
}

void dressed(const char* who, const Ped& p) {
    std::ostringstream s;
    for (const dress::Piece& piece : dress::pieces(p)) s << std::hex << ' ' << piece.item << ':' << kits::layer(piece.item) << (kits::of(piece.item) >= 0 ? "*" : "");
    const Vector3 at = ENTITY::GET_ENTITY_COORDS(p, FALSE);
    say("%s %llx at %.2f %.2f %.2f heading %.2f health %d%s wears%s", who, vh::invoke<unsigned long long>(0x6DEF2C9A2589560Cull, p), at.x, at.y, at.z, ENTITY::GET_ENTITY_HEADING(p), ENTITY::GET_ENTITY_HEALTH(p), PED::IS_PED_READY_TO_RENDER(p) ? "" : " not ready", s.str().c_str());
}

// a camera of its own that stays beside him, 90 is his left
void look(const Ped& me) {
    if (!g_view.on) return;
    const Vector3 p = ENTITY::GET_ENTITY_COORDS(me, FALSE);
    const float a = ENTITY::GET_ENTITY_HEADING(me) + g_view.around * kPi / 180;
    const Vector3 at{p.x - std::sin(a) * g_view.away, p.y + std::cos(a) * g_view.away, p.z + g_view.up};
    if (g_view.cam < 0 || !CAM::DOES_CAM_EXIST(g_view.cam)) {
        g_view.cam = CAM::CREATE_CAMERA_WITH_PARAMS(0x019286A9, at, Vector3{0, 0, 0}, 50, TRUE, 2);
        if (!CAM::DOES_CAM_EXIST(g_view.cam)) { g_view.on = false, say("no camera"); return; }
        CAM::SET_CAM_ACTIVE(g_view.cam, TRUE);
        CAM::RENDER_SCRIPT_CAMS(TRUE, FALSE, 0, TRUE, FALSE, 0);
    }
    CAM::SET_CAM_COORD(g_view.cam, at, FALSE);
    CAM::POINT_CAM_AT_COORD(g_view.cam, Vector3{p.x, p.y, p.z});
}
void unlook() {
    if (g_view.cam >= 0) {
        CAM::RENDER_SCRIPT_CAMS(FALSE, FALSE, 0, TRUE, FALSE, 0);
        if (CAM::DOES_CAM_EXIST(g_view.cam)) CAM::DESTROY_CAM(g_view.cam, FALSE);
    }
    g_view.cam = -1, g_view.on = false;
}
void film(double now) {
    if (now > g_film.until || now < g_film.next) return;
    g_film.next = now + g_film.gap;
    char name[400];
    snprintf(name, sizeof(name), "%s_%02d.png", g_film.name.c_str(), g_film.n++);
    say("%.2f s %s %d", now - g_film.from, name, captureScreen(name, TRUE));
}

// every change of what the two of them are at
void listen(double t) {
    static std::string was[2];
    for (int i = 0; i < 2; i++)
        if (const std::string now = voice::about(i); now != was[i]) say("%.2f %s %s", t, i ? "other" : "me", (was[i] = now).c_str());
}

// Wasted and so on: when the game wants the word, once a second at most
void ends(const Ped& me, double t) {
    static int had[3];
    static double at[3] = {-9, -9, -9};
    for (int i = 0; i < 3; i++) {
        const int n = names::wanted(i);
        if (n == had[i] || t - at[i] < 1) continue;
        say("%.2f word %d wanted %d dead %d caught %d%d%d%d stars %d faded %d slow %d", t, i, n - had[i], ENTITY::IS_ENTITY_DEAD(me), TASK::IS_PED_BEING_ARRESTED(me), PLAYER::IS_PLAYER_BEING_ARRESTED(me, FALSE), PLAYER::IS_PLAYER_BEING_ARRESTED(me, TRUE), TASK::IS_PED_CUFFED(me), PLAYER::GET_PLAYER_WANTED_LEVEL(me), CAM::IS_SCREEN_FADED_OUT(), PLAYER::IS_SPECIAL_ABILITY_ACTIVE(me, 0) || PLAYER::IS_SPECIAL_ABILITY_ACTIVE(me, 1));
        had[i] = n, at[i] = t;
    }
}

// every word, with the reason for it
void words(double t) {
    static int had[2];
    for (int i = 0; i < 2; i++)
        if (const int n = voice::said(i); n != had[i]) had[i] = n, say("%.2f %s: %s", t, i ? "other" : "me", voice::about(i).c_str());
}

// the living closest to him, or the cars
std::vector<Entity> close(const Ped& me, int pool) {
    std::vector<Entity> all(512);
    all.resize(std::clamp(worldGetAll(pool, all.data(), 512), 0, 512));
    const Vector3 p = ENTITY::GET_ENTITY_COORDS(me, TRUE);
    const auto d = [&](const Entity& e) { const Vector3 q = ENTITY::GET_ENTITY_COORDS(e, FALSE); return std::hypot(q.x - p.x, q.y - p.y, q.z - p.z); };
    std::erase_if(all, [&](const Entity& e) { return e == me || e == body::other() || ENTITY::IS_ENTITY_DEAD(e) || (pool == VH_WORLD_PEDS && !PED::IS_PED_HUMAN(e)); });
    std::sort(all.begin(), all.end(), [&](const Entity& a, const Entity& b) { return d(a) < d(b); });
    return all;
}

// the loose things around him. asking the game for all of them fills its 1850 script handles and it stops, 1794606036
struct Pool { uint8_t* items; uint32_t stride, capacity, used, reserved; uint64_t pages, first; uint32_t* slots; uint32_t mask; };
bool pool(uint8_t* game, size_t at, Pool* p) {
    uint8_t* q = nullptr;
    return memRead(game + at, &q, 8) && q && memRead(q, p, sizeof(*p)) && p->items && p->slots && p->mask && p->stride >= 16 && p->stride <= 0x4000 && p->capacity <= 65536 && p->used <= p->capacity;
}
int handles(int* most) {
    size_t size = 0;
    Pool p{};
    if (getGameVersion() != 1794606036 || !pool(static_cast<uint8_t*>(getGameImage(&size)), 0x98F84A0, &p)) return -1;
    if (most) *most = p.capacity;
    return p.used;
}
bool one(uint8_t* game, uint8_t* item, const Vector3& p, float r, int make, Entity* e) {
    __try {
        alignas(16) float q[4] = {};
        reinterpret_cast<void (*)(void*, float*, int)>(game + 0x3501B0)(item, q, 1);
        const float x = q[0] - p.x, y = q[1] - p.y, z = q[2] - p.z;
        if (!(x * x + y * y + z * z <= r * r)) return false;
        alignas(16) uint64_t h[2] = {};
        reinterpret_cast<void (*)(void*, uint64_t*, int)>(game + 0x2A6520)(item, h, make);
        if (!h[0] || !h[1] || h[0] == ~0ull || h[1] == ~0ull) return false;
        e->a = h[0], e->b = h[1];
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
std::vector<Entity> loose(const Vector3& p, float r) {
    std::vector<Entity> all;
    size_t size = 0;
    auto* game = static_cast<uint8_t*>(getGameImage(&size));
    Pool o{};
    if (getGameVersion() != 1794606036 || !game || memcmp(game + 0x2A6520, "\x41\x56\x56\x57\x53\x48\x83\xec\x38", 9) || !pool(game, 0xABBE2E8, &o)) return all;
    for (uint32_t i = 0; i < o.capacity && all.size() < 32; i++) {
        uint32_t flags = 0;
        if (!memRead(o.slots + i, &flags, 4) || (flags & o.mask) != o.mask) continue;
        int most = 0;
        const int used = handles(&most);
        Entity e{};
        if (one(game, o.items + size_t(i) * o.stride, p, r, used >= 0 && used < most * 3 / 4 ? 2 : 0, &e)) all.push_back(e);
    }
    return all;
}

// what he can do with who is in front of him, and what hangs on him
void notice(const Ped& me, double t) {
    static double next = 0;
    static std::string was, held;
    if (t < next) return;
    next = t + 0.25;
    char b[200];
    std::string now;
    Entity e{};
    if (vh::invoke<BOOL>(0x3CD0DB1EC11E0857, 0, &e, FALSE, FALSE) && e.valid() && ENTITY::DOES_ENTITY_EXIST(e)) {
        snprintf(b, sizeof b, "model %llx yes %d no %d after him %d flees %d, he says %x", vh::invoke<uint64_t>(0x6DEF2C9A2589560Cull, e), PED::GET_IS_PED_RESPONDING_TO_POSITIVE_INTERACTION(e, me),
                 PED::GET_IS_PED_RESPONDING_TO_NEGATIVE_INTERACTION(e, me), PED::IS_PED_IN_COMBAT(e, me), PED::IS_PED_FLEEING(e), vh::invoke<uint32_t>(0x56C92433B5671DD7, me));
        now = b;
        size_t size = 0;
        const uint64_t m = peek<uint64_t>(reinterpret_cast<uint64_t>(getGameImage(&size)) + 0xA9B3E18), list = peek<uint64_t>(m + 0xBF8);
        for (uint32_t i = 0, n = std::min(peek<uint32_t>(m + 0xBF4), 64u); i < n; i++) {
            const uint64_t p = peek<uint64_t>(list + 8 * i);
            snprintf(b, sizeof b, " %08x/%x/%x/%x", peek<uint32_t>(p + 0x24), peek<uint32_t>(p + 0x88), peek<uint32_t>(p + 0xDC), peek<uint32_t>(peek<uint64_t>(p + 0x1F0) + 0xBD8));
            now += b;
        }
    }
    if (now != was) say("%.2f front %s", t, now.empty() ? "nobody" : now.c_str()), was = now;
    static int turn = 0;
    if (turn++ % 4) return;
    static double counted = -99;
    if (t - counted > 60) {
        int most = 0;
        const int used = handles(&most);
        counted = t, say("%.2f handles %d of %d", t, used, most);
    }
    std::string on;
    for (const Entity& o : loose(ENTITY::GET_ENTITY_COORDS(me, FALSE), 1.5f))
        if (ENTITY::IS_ENTITY_ATTACHED_TO_ENTITY(o, me)) snprintf(b, sizeof b, " %llx", vh::invoke<uint64_t>(0x6DEF2C9A2589560Cull, o)), on += b;
    if (on != held) {
        held = on, say("%.2f holds%s", t, on.empty() ? " nothing" : on.c_str());
        dressed("me", me);
    }
}

void run(const std::string& line, const Ped& me) {
    std::istringstream in(line);
    std::string cmd, what;
    in >> cmd;
    if (cmd.empty() || cmd[0] == '#') return;
    say("> %s", line.c_str());
    const Vector3 p = ENTITY::GET_ENTITY_COORDS(me, FALSE);
    if (cmd == "who") {
        say("who %d on %d %d kept %d %d ready %d menu %d %s", outfits::who(me), body::on(0), body::on(1), outfits::kept(0), outfits::kept(1), outfits::ready(outfits::who(me)), body::menu(), outfits::trouble() ? outfits::trouble() : "");
        say("said %d %d, names %d of %d", voice::said(0), voice::said(1), names::count(), names::asked());
        say("health %d of %d", ENTITY::GET_ENTITY_HEALTH(me), ENTITY::GET_ENTITY_MAX_HEALTH(me, TRUE));
        dressed("me", me);
        if (const Ped o = body::other(); o.valid()) dressed("other", o), say("model %llx", vh::invoke<uint64_t>(0x6DEF2C9A2589560Cull, o));
    } else if (cmd == "things") {  // whatever is on him or within arm's reach
        const std::vector<Entity> all = loose(p, 2.5f);
        for (const Entity& e : all) {
            const Vector3 q = ENTITY::GET_ENTITY_COORDS(e, FALSE);
            const bool on = ENTITY::IS_ENTITY_ATTACHED_TO_ENTITY(e, me);
            if (on || std::hypot(q.x - p.x, q.y - p.y, q.z - p.z) < 2)
                say("%llx %s%s at %.2f %.2f %.2f", vh::invoke<uint64_t>(0x6DEF2C9A2589560Cull, e), on ? "on him" : "near", ENTITY::IS_ENTITY_VISIBLE(e) ? "" : " unseen", q.x - p.x, q.y - p.y, q.z - p.z);
        }
        say("of %d", static_cast<int>(all.size()));
    } else if (cmd == "keep") {  // keep 0 3jtr01, keep 0 own
        int i = 0;
        in >> i >> what;
        outfits::keep(i & 1, what == "own" ? -1 : kits::named(what.c_str()));
    } else if (cmd == "vary") {  // vary 3jtr01 a9e764eb c6bc76f 1 0: layer, like, the other hides, model. 0 the vest's
        uint32_t layer = 0, like = 0;
        uint64_t model = 0;
        int other = 0;
        in >> what >> std::hex >> layer >> like >> other >> model;
        say("vary %08x", kits::vary(kits::named(what.c_str()), layer, like, other != 0, model));
    } else if (cmd == "raw") {
        uint32_t item = 0, w[120] = {};
        in >> std::hex >> item;
        const int ok = kits::raw(item, w);
        std::ostringstream s;
        for (int i = 0; i < 120; i++) { if (i == 0 || i == 32 || i == 80 || i == 92 || i == 104) s << " |"; if (w[i] || i < 80) s << std::hex << ' ' << w[i]; }
        say("raw %d%s", ok, s.str().c_str());
    } else if (cmd == "test") {  // test 0a110000 0: is it loaded, and on
        uint32_t item = 0;
        int slot = 0;
        in >> std::hex >> item >> slot;
        uint8_t k[16] = {};
        const int ok = dress::test(slot ? body::other() : me, item, k);
        std::ostringstream s;
        for (uint8_t b : k) s << std::hex << ' ' << int(b);
        say("test %d key%s", ok, s.str().c_str());
    } else if (cmd == "off") {  // off dc09f658 1
        uint32_t item = 0;
        int slot = 0;
        in >> std::hex >> item >> slot;
        vh::invoke<void>(0xD91AA37E72B91618ull, slot ? body::other() : me, item);
    } else if (cmd == "text") {  // text 1234abcd
        uint32_t label = 0;
        char is[512] = {};
        in >> std::hex >> label;
        const int n = textLabelGet(label, is, sizeof is);
        say("text %d %.60s", n, is);
    } else if (cmd == "dress") {  // the way the game does it
        uint32_t item = 0;
        in >> std::hex >> item;
        say("dress %d", closet::dress(me, {item}, true));
    } else if (cmd == "closet") {
        for (const closet::Owned& o : closet::all(me)) if (o.worn || kits::of(o.item) >= 0) say("%08x in %08x worn %d on %08x", o.item, o.slot, o.worn, kits::layer(o.item));
    } else if (cmd == "wear") {  // wear 3jtr01, or the item itself
        in >> what;
        const int i = kits::named(what.c_str());
        const uint32_t item = i >= 0 ? kits::kCostumes[i].item : std::stoul(what, nullptr, 16);
        for (const closet::Owned& o : closet::all(me)) if (o.item == item) { say("wear %d", closet::wear(me, o)); break; }
    } else if (cmd == "spawn") {  // spawn 0xkey 3 1: as Lucia
        std::string key;
        float away = 3;
        int as = -1;
        in >> key >> away >> as;
        const float yaw = ENTITY::GET_ENTITY_HEADING(me);
        const bool ok = spawnPed(std::stoull(key, nullptr, 0), {p.x - std::sin(yaw) * away, p.y + std::cos(yaw) * away, p.z}, yaw + kPi, &g_made);
        if (ok && as >= 0) body::pretend(g_made, as);
        say("spawn %s %llx", ok ? "ok" : "failed", static_cast<unsigned long long>(g_made.a));
    } else if (cmd == "row") {  // row 1.2 4: whoever of the story is around, side by side in front of him
        float gap = 1.2f, away = 4;
        in >> gap >> away;
        const float yaw = ENTITY::GET_ENTITY_HEADING(me);
        std::vector<Ped> all;
        for (const Ped& o : theirs(p, 40)) all.push_back(o);
        for (size_t i = 0; i < all.size(); i++) {
            const float side = (static_cast<float>(i) - (all.size() - 1) / 2.f) * gap;
            const bool seen = ENTITY::IS_ENTITY_VISIBLE(all[i]);
            ENTITY::SET_ENTITY_VISIBLE(all[i], TRUE);
            ENTITY::SET_ENTITY_COORDS(all[i], {p.x - std::sin(yaw) * away + std::cos(yaw) * side, p.y + std::cos(yaw) * away + std::sin(yaw) * side, p.z - 1}, FALSE, FALSE, FALSE, FALSE, -1.0f);
            ENTITY::SET_ENTITY_HEADING(all[i], yaw + kPi);
            dressed(seen ? "seen" : "unseen", all[i]);
        }
        say("row of %d", static_cast<int>(all.size()));
    } else if (cmd == "gone") {
        int n = 0;
        for (Ped o : theirs(p, 90)) {
            ENTITY::SET_ENTITY_AS_MISSION_ENTITY(o, TRUE, TRUE);
            PED::DELETE_PED(reinterpret_cast<Any>(&o)), n++;
        }
        say("gone %d", n);
    } else if (cmd == "peel") {  // peel 0 4: the first four of what the first one has on, off
        static std::vector<uint32_t> had;
        int from = 0, count = 0;
        in >> from >> count;
        const std::vector<Ped> all = theirs(p, 40);
        if (all.empty()) return say("nobody");
        if (!from) { had.clear(); for (const dress::Piece& x : dress::pieces(all[0])) if (kits::of(x.item) < 0) had.push_back(x.item); }
        std::ostringstream s;
        for (int i = from; i < from + count && i < static_cast<int>(had.size()); i++) vh::invoke<void>(0xD91AA37E72B91618ull, all[0], had[i]), s << std::hex << ' ' << had[i] << ':' << kits::layer(had[i]);
        say("peel %d of %d%s", from, static_cast<int>(had.size()), s.str().c_str());
    } else if (cmd == "swap") {  // swap d058819f
        uint32_t h = 0;
        in >> std::hex >> h;
        vh::invoke<void>(0xA0A1CFBB9A79C349ull, h, FALSE, FALSE, FALSE, uint64_t(0), 0);
    } else if (cmd == "talk") {  // talk 9c023eca 0: me 0, other 1
        uint32_t h = 0;
        int slot = 0;
        in >> std::hex >> h >> slot;
        alignas(16) uint64_t request[9] = {0, 0, h, 0xA7D938A5FFFFFFFFull, 0x400000000ull, 2, 0, 0, 0x0001010100000002ull};
        say("talk %d", vh::invoke<BOOL>(0xD72BDB9D71FB0122ull, slot ? body::other() : me, &request[0]));
    } else if (cmd == "attack") {  // attack 3
        int n = 1;
        in >> n;
        const auto all = close(me, VH_WORLD_PEDS);
        for (int i = 0; i < n && i < int(all.size()); i++) TASK::TASK_COMBAT_PED(all[i], me, 0, 0, 16, 0);
        say("attack, of %d", int(all.size()));
    } else if (cmd == "kill") {
        if (const auto all = close(me, VH_WORLD_PEDS); !all.empty()) PED::APPLY_DAMAGE_TO_PED(all[0], 1000, 0, me, FALSE, 0);
    } else if (cmd == "street") {  // to where the cars are
        for (const Entity& e : close(me, VH_WORLD_VEHICLES)) if (ENTITY::GET_ENTITY_SPEED(e) > 4) {
            Vector3 q = ENTITY::GET_ENTITY_COORDS(e, FALSE);
            q.x += 5, q.y += 5, say("street %.0f %.0f %.1f", q.x, q.y, q.z), ENTITY::SET_ENTITY_COORDS(me, q, FALSE, FALSE, FALSE, FALSE, -1.0f);
            break;
        }
    } else if (cmd == "car") {
        for (const Entity& e : close(me, VH_WORLD_VEHICLES)) if (ENTITY::GET_ENTITY_SPEED(e) < 1) { TASK::TASK_WARP_PED_INTO_VEHICLE(me, e, -1); break; }
    } else if (cmd == "speed") {
        float v = 15;
        in >> v;
        VEHICLE::SET_VEHICLE_FORWARD_SPEED(PED::GET_VEHICLE_PED_IS_USING(me, FALSE), v, FALSE);
    } else if (cmd == "boom") {
        FIRE::ADD_EXPLOSION({p.x + 25, p.y, p.z}, 0, 1.0f, TRUE, FALSE, 0.2f);
    } else if (cmd == "colours") {  // names, one a line in JojoSwap-colours.txt
        std::ifstream names(folder + L"JojoSwap-colours.txt");
        for (std::string n; names >> n;) {
            uint32_t h = 0;
            for (const char c : n) h += static_cast<uint8_t>(tolower(c)), h += h << 10, h ^= h >> 6;
            h += h << 3, h ^= h >> 11, h += h << 15;
            int64_t v[8] = {-1, 0, -1, 0, -1, 0, -1, 0};
            HUD::_GET_COLOR_FROM_NAME(h, reinterpret_cast<Any>(&v[0]), reinterpret_cast<Any>(&v[2]), reinterpret_cast<Any>(&v[4]), reinterpret_cast<Any>(&v[6]));
            say("colour %s %d %d %d %d", n.c_str(), static_cast<int>(v[0]), static_cast<int>(v[2]), static_cast<int>(v[4]), static_cast<int>(v[6]));
        }
    } else if (cmd == "sub") {
        std::string text;
        std::getline(in >> std::ws, text);
        subs::show(2, "Jotaro", text, settings::now().colour, 6);
    } else if (cmd == "gamesub") {
        std::string text;
        std::getline(in >> std::ws, text);
        say("gamesub %u", hudSubtitle(text.c_str(), 5000));
    } else if (cmd == "subs") {
        hud();
    } else if (cmd == "listen") {
        g_listen = !g_listen;
    } else if (cmd == "hurt") {
        int n = 10;
        in >> n;
        PED::APPLY_DAMAGE_TO_PED(me, n, 0, me, FALSE, 0);
    } else if (cmd == "stars") {  // stars 2, 0 none
        int n = 1;
        in >> n;
        if (n) PLAYER::VI_RAISE_PLAYER_WANTED_LEVEL(me, n); else PLAYER::CLEAR_PLAYER_WANTED_LEVEL(me);
        say("stars %d", PLAYER::GET_PLAYER_WANTED_LEVEL(me));
    } else if (cmd == "arrest") {  // whoever is closest does it
        const auto all = close(me, VH_WORLD_PEDS);
        if (all.empty()) return say("nobody");
        TASK::TASK_ARREST_PED(all[0], me);
        say("arrest %llx at %.1f, wanted %d", static_cast<unsigned long long>(all[0].a), std::hypot(ENTITY::GET_ENTITY_COORDS(all[0], FALSE).x - p.x, ENTITY::GET_ENTITY_COORDS(all[0], FALSE).y - p.y), PLAYER::GET_PLAYER_WANTED_LEVEL(me));
    } else if (cmd == "jump") {
        TASK::TASK_JUMP(me, FALSE);
    } else if (cmd == "tp") {
        Vector3 to = p;
        in >> to.x >> to.y >> to.z;
        ENTITY::SET_ENTITY_COORDS(me, to, FALSE, FALSE, FALSE, FALSE, -1.0f);
    } else if (cmd == "head") {
        float h = 0;
        in >> h;
        ENTITY::SET_ENTITY_HEADING(me, h * kPi / 180);
    } else if (cmd == "clock") {
        int h = 12;
        in >> h;
        CLOCK::SET_CLOCK_TIME(h, 0, 0, FALSE);
    } else if (cmd == "shot") {
        in >> what;
        say("shot %d", captureScreen(what.c_str(), TRUE));
    } else if (cmd == "cam") {  // cam 90 4 0.6
        in >> g_view.around >> g_view.away >> g_view.up;
        g_view.on = true;
    } else if (cmd == "camoff") {
        unlook();
    } else if (cmd == "film") {  // film 1.9 0.15 C:/somewhere/walk
        double lasts = 1;
        in >> lasts >> g_film.gap >> g_film.name;
        g_film.from = g_film.next = GetTickCount64() / 1000.0, g_film.until = g_film.from + lasts, g_film.n = 0;
    } else {
        say("?");
    }
}
}  // namespace

void step(HMODULE module, const Ped& me, double t) {
    static ULONGLONG looked = 0;
    look(me), film(t);
    words(t), ends(me, t);
    if (g_log.is_open()) notice(me, t);
    if (g_listen) listen(t);
    if (GetTickCount64() - looked < 200) return;
    looked = GetTickCount64();
    if (folder.empty()) {
        wchar_t path[MAX_PATH] = {};
        GetModuleFileNameW(module, path, MAX_PATH);
        folder = path, folder = folder.substr(0, folder.find_last_of(L"\\/") + 1);
        g_log.open(folder + L"JojoSwap-dev.log");
    }
    const std::wstring file = folder + L"JojoSwap-dev.txt";
    std::ifstream in(file);
    if (!in) return;
    std::vector<std::string> lines;
    for (std::string s; std::getline(in, s);) lines.push_back(s);
    in.close();
    DeleteFileW(file.c_str());
    for (const std::string& s : lines) {
        try { run(s, me); } catch (...) { say("what?"); }
    }
}
}  // namespace dev
#endif
