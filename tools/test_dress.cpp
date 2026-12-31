// the list of clothes and the change of clothes, on a list and a ped laid out like the game's
#include "fake.h"
#include "dress.h"
#include <algorithm>
#include <memory>
#include <set>
using fake::check;

template <class T> static void put(void* p, size_t off, T v) { memcpy(static_cast<uint8_t*>(p) + off, &v, sizeof v); }
template <class T> static T get(const void* p, size_t off) { T v; memcpy(&v, static_cast<const uint8_t*>(p) + off, sizeof v); return v; }

static uint8_t g_all[0x40], g_records[512 * 0x58], g_groups[64 * 0xD0];
static std::vector<std::unique_ptr<uint8_t[]>> g_heap;
static std::map<uint32_t, int> g_inserted;
static int g_locked, g_count;

static uint8_t* own(const void* from, size_t n) {
    g_heap.push_back(std::make_unique<uint8_t[]>(n + 1));
    if (n) memcpy(g_heap.back().get(), from, n);
    return g_heap.back().get();
}
static uint8_t* record(uint32_t kit) {
    for (int i = 0; i < g_count; i++) if (get<uint32_t>(g_records, i * 0x58) == kit) return g_records + i * 0x58;
    return nullptr;
}
static void insert(uint8_t, const void* from) {
    uint8_t r[0x58];
    memcpy(r, from, 0x58);
    uint8_t* s = own(get<void*>(r, 0x10), get<uint32_t>(r, 8) * 0xB8);
    for (uint32_t i = 0; i < get<uint32_t>(r, 8); i++) {
        uint8_t* st = s + i * 0xB8;
        put(st, 0x50, own(get<void*>(st, 0x50), get<uint32_t>(st, 0x48) * 4));
        put(st, 0x60, own(get<void*>(st, 0x60), get<uint16_t>(st, 0x68) * 36));
    }
    put(r, 0x10, s);
    const uint32_t kit = get<uint32_t>(r, 0);
    g_inserted[kit]++;
    if (uint8_t* old = record(kit)) { memcpy(old, r, 0x58); return; }
    memcpy(g_records + g_count * 0x58, r, 0x58);
    for (int i = 0; i < 64; i++) {
        uint8_t* g = g_groups + ((kit >> 7) + i & 63) * 0xD0;
        uint8_t* free = std::find(g, g + 16, uint8_t(0xFF));
        if (free == g + 16) continue;
        *free = kit & 0x7F;
        put(g, 16 + (free - g) * 12, kit), put(g, 20 + (free - g) * 12, uint32_t(g_count));
        break;
    }
    put(g_all, 0x0C, ++g_count);
}
static void stock(uint32_t kit, uint32_t up, uint32_t layer, int hides, int bald, uint32_t other = 0) {
    uint8_t r[0x58] = {}, s[2 * 0xB8] = {}, h[36 * 16] = {};
    uint32_t b[4] = {1, 2, 3, 4};
    put(r, 0, kit), put(r, 4, up), put(r, 8, 2u), put(r, 0xC, 2u), put(r, 0x10, &s[0]), put(r, 0x18, 0xAC82AD6Bu), put(r, 0x1C, 0xA7C8D8E0u);
    put(s, 0, 0x44E21C90u), put(s, 0xB8, other), put(s, 0x38, uint16_t(3)), put(s, 0x40, layer), put(s, 0x48, bald), put(s, 0x4C, bald), put(s, 0x50, &b[0]);
    for (int i = 0; i < hides; i++) put(h, i * 36, 0x100u * (i + 1));
    put(s, 0x58, 1u), put(s, 0x60, &h[0]), put(s, 0x68, uint16_t(hides)), put(s, 0x6A, uint16_t(hides));
    insert(0, r);
}
static void take(void*) { g_locked++; }

// the ped
struct Worn { uint32_t item; uint8_t key[12]; };
static std::vector<Worn> g_on;
static uint8_t g_ped[0x400], g_kind[0x400], g_what[32][0x60], g_rec[32][0x40], g_entries[11][3 * 0x28], g_look[0x400];
static std::set<uint32_t> g_there, g_asked;
static bool g_fresh = false;
static uintptr_t pedOf(const Entity* e) { return e->a ? reinterpret_cast<uintptr_t>(g_ped) : 0; }
static uintptr_t lookOf(uint32_t) {
    put(g_look, 0x160, static_cast<uint32_t>(g_on.size()));
    for (size_t i = 0; i < g_on.size(); i++) {
        put(g_look, 0x168 + i / 3 * 8, &g_entries[i / 3][0]);
        put(g_entries[i / 3], i % 3 * 0x28, &g_what[i][0]), put(g_entries[i / 3], i % 3 * 0x28 + 8, &g_rec[i][0]);
        put(g_what[i], 0x50, g_on[i].item), put(g_what[i], 0x54, g_on[i].item == 0x7777 ? 0x864B03AEu : 0u);
        memset(g_rec[i], 0, 0x40), memcpy(g_rec[i] + 8, g_on[i].key, 12);
    }
    return reinterpret_cast<uintptr_t>(g_look);
}
static Worn made(uint32_t item) {
    Worn w{item, {}};
    memcpy(w.key, &item, 4), w.key[11] = 0xFF;
    return w;
}
static uint8_t* keyOf(uint8_t* out, uint32_t item, uint32_t, uint32_t state) { memcpy(out, made(item).key, 12), memcpy(out + 4, &state, 4); return out; }
static uint32_t g_state = 0;
static uint8_t loaded(const uint8_t* k) { return g_there.count(get<uint32_t>(k, 0)) != 0; }
static void* load(uint8_t*, const uint8_t* k, uint32_t, const float*, const void*, const void*) { g_asked.insert(get<uint32_t>(k, 0)); return nullptr; }

int main() {
    using namespace kits;
    fake::function(0x4B40, {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x28, 0x8B, 0x69, 0x1C, 0x48}, {0x83, 0xC4, 0x28, 0x5B, 0x5D, 0x5F, 0x5E, 0x41, 0x5E, 0x41, 0x5F}, reinterpret_cast<void*>(&take));
    fake::function(0x04D9DAB0, {0x48, 0x8B, 0x01, 0xFF, 0x49, 0x10, 0x75, 0x2A}, {0xC3}, nullptr);
    fake::game[0x04D9DAB0 + 8 + 0x2A] = 0xC3;
    fake::function(0x03E4A090, {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x68}, {0x48, 0x81, 0xC4, 0xA8, 0, 0, 0}, reinterpret_cast<void*>(&insert));
    fake::function(0x526E340, {0x56, 0x48, 0x83, 0xEC, 0x20, 0xE8, 0, 0, 0, 0}, {0x48, 0x83, 0xC4, 0x28, 0x5E}, reinterpret_cast<void*>(&pedOf));
    fake::function(0xFE83B0, {0x89, 0xC8, 0x25, 0, 0, 0x3E, 0, 0x3D, 0, 0, 0, 0}, {}, reinterpret_cast<void*>(&lookOf));
    fake::function(0x1A67930, {0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x28, 0x44, 0x89, 0xC0}, {0x48, 0x83, 0xC4, 0x48}, reinterpret_cast<void*>(&keyOf));
    fake::function(0x19E4DD0, {0x56, 0x57, 0x48, 0x83, 0xEC, 0x28, 0x48, 0x89, 0xCE}, {0x48, 0x83, 0xC4, 0x28, 0x5F, 0x5E}, reinterpret_cast<void*>(&loaded));
    fake::function(0x7A0E80, {0x56, 0x57, 0x48, 0x83, 0xEC, 0x78, 0x4C, 0x89, 0xC8}, {0x48, 0x81, 0xC4, 0x88, 0, 0, 0}, reinterpret_cast<void*>(&load));

    memset(g_groups, 0xFF, sizeof g_groups);
    put(g_all, 0x10, &g_records[0]), put(g_all, 0x18, 64u), put(g_all, 0x20, &g_groups[0]);
    put(fake::game, 0x0AB566C0, &g_all[0]);

    // looks at the face of the entry it is given
    const uint8_t was[] = {0x57, 0x48, 0x89, 0xD0, 0x48, 0x8D, 0x04, 0xC1, 0x48, 0x8B, 0x40, 0x18, 0x48, 0x8B, 0x78, 0x10, 0x48, 0x85, 0xFF, 0x74, 0x49, 0x48, 0x89, 0xF8, 0x5F, 0xC3};
    const uint8_t none[] = {0x5F, 0x31, 0xC0, 0xC3};
    memcpy(fake::game + 0x3998BAC, was, sizeof was), memcpy(fake::game + 0x3998C0A, none, sizeof none);
    const auto face = reinterpret_cast<uint64_t (*)(const uint64_t*, uint64_t)>(fake::game + 0x3998BAC);
    const uint64_t data[] = {0, 0, 0x1234}, empty[] = {0, 0, 0}, parts[] = {1, 2, 3, reinterpret_cast<uint64_t>(data), 5, 1, 2, 3, 0, 5, 1, 2, 3, reinterpret_cast<uint64_t>(empty), 5};

    fake::version++;
    check(!install() && !dress::install(), "another version of the game is left alone");
    check(add() == -1, "and nothing goes in there");
    fake::version--;
    check(!memcmp(fake::game + 0x3998BAC, was, sizeof was) && face(parts, 0) == 0x1234, "nor is a face");
    check(install() && dress::install() && dress::others(), "this one is known");
    check(face(parts, 0) == 0x1234 && face(parts, 5) == 0 && face(parts, 10) == 0, "a face that isn't loaded is no face");
    check(dress::install() && dress::others() && face(parts, 0) == 0x1234, "twice is fine");
    check(add() == 0, "waits for the list");
    g_all[0x28] = 1;
    check(add() == 0, "waits for the ones ours are made after");
    stock(0x8F6CE9D7, 0, 0xA9E764EB, 8, 1), stock(0xFB1EBACE, 0x8F6CE9D7, 0, 0, 0);
    stock(0xE82180AB, 0, 0x8DCE12C6, 2, 0), stock(0x17EEE6FA, 0xE82180AB, 0, 0, 0);
    stock(0x8E6DE204, 0, 0x8DCE12C6, 2, 0), stock(0x315C9C28, 0x8E6DE204, 0, 0, 0);
    stock(0x1111, 0, 0xB4D9D470, 0, 0), stock(0x2222, 0x1111, 0, 0, 0);      // a body
    stock(0x3333, 0, 0x15793985, 0, 0), stock(0x4444, 0x3333, 0, 0, 0);      // a shirt
    stock(0x5555, 0x4444, 0, 0, 0);                                          // in another colour
    stock(0xCCCC, 0, 0xBBFA031C, 0, 0), stock(0xDDDD, 0xCCCC, 0, 0, 0);      // overalls
    stock(kBadge, 0x1111, 0, 0, 0);
    stock(0xAAAA, 0, 0x9C572C78, 0, 0), stock(0xBBBB, 0xAAAA, 0, 0, 0);      // glasses
    stock(0x6666, 0, 0xB4D9D470, 0, 0, 0x612D31EA), stock(0x7777, 0x6666, 0, 0, 0);  // hair
    const int before = g_count;
    check(add() == 1 && g_count == before + 2 * kMany, "two records for each of the " + std::to_string(kMany));
    check(add() == 1 && g_count == before + 2 * kMany, "once");
    std::set<uint32_t> names;
    std::set<uint64_t> pictures, models;
    for (int i = 0; i < kMany; i++) {
        const Costume& c = kCostumes[i];
        names.insert(c.item), names.insert(c.root), models.insert(c.model), pictures.insert(std::begin(c.looks), std::end(c.looks));
        const uint8_t *kid = record(c.item), *up = kid ? record(get<uint32_t>(kid, 4)) : nullptr;
        const std::string n = c.id;
        check(kid && up && of(c.item) == i && named(c.id) == i, n + " hangs on its own root");
        if (!kid || !up) continue;
        const uint8_t *ks = get<const uint8_t*>(kid, 0x10), *us = get<const uint8_t*>(up, 0x10);
        const int hides = get<uint16_t>(us, 0x68);
        const uint8_t* h = get<const uint8_t*>(us, 0x60);
        bool good = hides == 16 && get<uint32_t>(us, 0x48) == 4 && get<uint32_t>(us, 0x40) == kJackets && get<uint64_t>(ks, 8) == c.model && !memcmp(ks + 0x10, c.looks, 24);
        for (int k = 0; k < hides; k++) good = good && (!k || get<uint32_t>(h, k * 36) > get<uint32_t>(h, k * 36 - 36)) && get<uint32_t>(h, k * 36) != kJackets;
        check(good, n + " is itself and hides the rest");
    }
    check(names.size() == 2 * kMany && models.size() == kMany && pictures.size() == 3 * kMany, "none of them share anything");
    check(g_count == before + 2 * kMany, "two each");
    const uint32_t another = vary(0, 0xA9E764EB, 0, false, 0);
    check(another && layer(another) == 0xA9E764EB && layer(kCostumes[0].item) == kJackets && of(another) < 0, "one can be made differently");
    check(shows(0xBBBB) && !shows(0x5555) && !shows(0x2222), "glasses stick out, a shirt and a body don't");
    check(sheds(0x7777) && !sheds(0xBBBB) && !sheds(0x2222) && !sheds(0x5555) && !sheds(0x9999), "hair goes, a body stays");

    put(g_ped, 0x20, &g_kind[0]);
    const Ped him{1, 0};
    g_on = {made(0x2222), made(0x5555), made(0xBBBB)};
    g_there = {0x2222, 0x5555, 0xBBBB};
    fake::natives[0xD91AA37E72B91618ull] = [](const fake::Args& a) {
        g_on.erase(std::remove_if(g_on.begin(), g_on.end(), [&](const Worn& w) { return w.item == static_cast<uint32_t>(a.a[2]); }), g_on.end());
        return 0;
    };
    fake::natives[0x33E80177B03DA5B6ull] = [](const fake::Args& a) { g_state = static_cast<uint32_t>(static_cast<uint64_t>(a.a[2]) >> 32); return g_on.push_back(made(static_cast<uint32_t>(a.a[2]))), 1; };
    check(dress::pieces(him).size() == 3 && dress::ours(dress::pieces(him)) == -1, "reads what he has on");
    check(!dress::put(him, 3, false) && g_asked.empty(), "not loaded, not asked");
    check(!dress::put(him, 3, true) && g_asked.count(kCostumes[3].item) && g_on.size() == 3, "asks for it");
    g_there.insert(kCostumes[3].item);
    check(dress::put(him, 3, false) && dress::ours(dress::pieces(him)) == 3 && g_on.size() == 4, "goes on over the rest");
    const dress::Look gone = dress::strip(him, dress::pieces(him), 3, true);
    check(gone.size() == 1 && gone[0].item == 0xBBBB && g_on.size() == 3, "only the glasses go");
    check(dress::give(him, gone[0]) && g_on.back().item == 0xBBBB, "and come back");
    int part = 0;
    while (kCostumes[part].who < kPeople) part++;
    const dress::Look had = dress::pieces(him);
    check(top(0x5555) && !top(0x2222) && !top(0xBBBB), "that one is a shirt");
    check(top(0xDDDD) && top(kBadge) && !shows(0xDDDD) && !shows(kBadge), "overalls and a badge come off like one");
    const auto off = dress::strip(him, {dress::Piece{0x5555}, dress::Piece{0x2222}}, part, true);
    check(off.size() == 1 && off[0].item == 0x5555, "on the others the shirt goes too");
    g_on.insert(g_on.begin(), made(0x5555));
    g_there.insert(0x7777);
    dress::Piece hair{0x7777};
    hair.state = kits::bald(0x7777);
    check(hair.state == 0x612D31EA && dress::give(him, hair) && g_state == hair.state, "hair can go on without a hair showing");
    hair = dress::pieces(him).back(), hair.state = kits::bald(0x7777);
    check(hair.key[11] == 0xFF && dress::give(him, hair) && g_state == hair.state, "also when it was seen on him before");
    hair.state = 0;
    check(dress::give(him, hair) && g_state == 0, "and be itself again");
    printf("%d failed\n", fake::bad);
    return fake::bad != 0;
}
