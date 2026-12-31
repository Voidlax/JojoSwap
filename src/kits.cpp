// The way to the game's list of clothes, and how it is laid out, come from Modmee (GPL-3.0, local_garment.inc).
#include "kits.h"
#include "main.h"

#include <algorithm>
#include <cstring>
#include <iterator>
#include <unordered_map>

namespace kits {
namespace {

constexpr uint32_t kBuild = 1794606036;
constexpr size_t kCatalogue = 0x0AB566C0, kLock = 0x098D4618, kTakeLock = 0x4B40, kGiveLock = 0x04D9DAB0, kInsert = 0x03E4A090;
constexpr size_t kRecord = 0x58, kState = 0xB8, kGroup = 0xD0;
struct Hide { uint32_t layer; uint8_t regions[32]; };
static_assert(sizeof(Hide) == 36);

// the whole person goes. 16 is the most any of the game's own has, and they have to be in order
constexpr uint32_t kGone[] = {0x15793985, 0x2904DB44, 0x397A7C2F, 0x64B4D967, 0x6593DC29, 0x6CEDC495, 0x752A6EBA, 0x8FF4334D,
                              0xB4D9D470, 0xBBFA031C, 0xBF1F8F5F, 0xC31870ED, 0xD23C8F39, 0xE0622B84, 0xEDF746AE, 0xF0ACEDC1};
#ifdef JOJO_DEV
constexpr uint32_t kGoneToo[] = {0x15793985, 0x2904DB44, 0x397A7C2F, 0x64B4D967, 0x6593DC29, 0x6CEDC495, 0x752A6EBA, 0x8DCE12C6,
                                 0x8FF4334D, 0xB4D9D470, 0xBBFA031C, 0xC31870ED, 0xD23C8F39, 0xE0622B84, 0xEDF746AE, 0xF0ACEDC1};
bool g_other = false;
#endif
constexpr bool rises() {
    for (size_t i = 1; i < std::size(kGone); i++) if (kGone[i] <= kGone[i - 1]) return false;
    return std::size(kGone) <= 16;
}
static_assert(rises());
constexpr uint32_t kBald[] = {0x6E40CCF6, 0x612D31EA, 0xB7D41D28, 0x337B1E77};  // the first one has to be first

constexpr uint32_t kRoot = 0x8F6CE9D7, kChild = 0xFB1EBACE;             // a biker's vest
constexpr uint32_t like(Who who) {  // a jacket of his, one of hers: what ours goes with
    for (const Who w : {Lucia, Lori, BaeLuxe, Roxy, Mia, Andrea, Nicole, Andy, Kat, CalsSister, Annabelle, Cecilia, Courtney, Evelyn, Linda, Liz, Lorena, Mandy,
                       Marta, Petra, Raina, Rosebud, Scarlet, Selina, Shanese, Shirley, Stefanie, Valentina, Vicki, Yolanda, Yvonne}) if (w == who) return 0x315C9C28;
    return 0x17EEE6FA;
}

constexpr uint32_t kClothes[] = {
    0x15793985, 0x64B4D967, 0x8FF4334D, 0x999CC69E, 0xA9E764EB, 0x8DCE12C6, 0x752A6EBA, 0xF272EE21, 0xF0ACEDC1, 0xBBFA031C, 0xBF1F8F5F,
    0xBE860974, 0x2904DB44, 0x4A2F7F1D, 0x6593DC29, 0x9C572C78, 0xE21B4D72, 0x397A7C2F, 0x26B75895, 0x5BEEADE8, 0x40380F06, 0x88B89B4E,
    0x07429D18, 0xDC7CA062, 0xF2B3D930, 0xC739A1DB, 0x5EC150E8, 0xB1A86D2D, 0x36ACE485, 0xEAAC68C0, 0xFE838E0E, 0xEC3364D2, 0xBA6D8147,
    0xDB8E40FC, 0x4564F235, 0xD060AD2D, 0xCD25A42B, 0x8B711B47, 0x05A47F11, 0x9583343F, 0x9EFFCA68, 0x2AA6E3E0, 0x349B745D, 0xBFE389A7, 0x06181077};

constexpr uint32_t kPack = 0x5BEEADE8;  // backpack, parachute

uintptr_t g_game = 0;
std::unordered_map<uint32_t, uint32_t> g_layers;
std::unordered_map<uint32_t, uint32_t> g_bald;

template <class T> T get(uintptr_t at) { return *reinterpret_cast<T*>(at); }
template <class T> void set(uint8_t* at, T v) { memcpy(at, &v, sizeof v); }

uintptr_t find(uint32_t kit) {
    const uintptr_t all = get<uintptr_t>(g_game + kCatalogue);
    if (!all || get<uint8_t>(all + 0x28) != 1) return 0;
    const uint32_t count = get<uint32_t>(all + 0x0C), groups = get<uint32_t>(all + 0x18);
    const uintptr_t records = get<uintptr_t>(all + 0x10), first = get<uintptr_t>(all + 0x20);
    for (uint32_t i = 0; i < groups; i++) {
        const uintptr_t group = first + size_t(((kit >> 7) + i) & (groups - 1)) * kGroup;
        bool room = false;
        for (int k = 0; k < 16; k++) {
            const uint8_t mark = get<uint8_t>(group + k);
            const uintptr_t slot = group + 16 + k * 12;
            if (mark >= 0x80) room = true;
            else if (mark == (kit & 0x7F) && get<uint32_t>(slot) == kit && get<uint32_t>(slot + 4) < count) return records + size_t(get<uint32_t>(slot + 4)) * kRecord;
        }
        if (room) return 0;
    }
    return 0;
}

void insert(const void* record) { reinterpret_cast<void (*)(uint8_t, const void*)>(g_game + kInsert)(0, record); }

// The game keeps a copy of all of it, so ours can live on the stack.
bool make(const Costume& c, bool root, uint32_t layer, uint32_t with, bool again) {
    const uint32_t name = root ? c.root : c.item, up = root ? 0 : c.root;
    if (!again && find(name)) return true;
    const uintptr_t old = find(root ? kRoot : kChild), states = old ? get<uintptr_t>(old + 0x10) : 0;
    uintptr_t like = with ? find(with) : old;
    if (with && like && root) like = find(get<uint32_t>(like + 4));
    if (!like || !states || get<uint32_t>(old + 8) < 1) return false;
    alignas(16) uint8_t record[kRecord], state[kState];
    memcpy(record, reinterpret_cast<void*>(old), kRecord);
    memcpy(state, reinterpret_cast<void*>(states), kState);
    set(state, joaat("base"));
    set(state + 8, c.model);
    memcpy(state + 0x10, c.looks, sizeof c.looks);
    set<uint16_t>(state + 0x38, 0);
    Hide hides[std::size(kGone)];
    uint32_t bald[std::size(kBald)];
    if (root) {
        for (size_t i = 0; i < std::size(kGone); i++) hides[i].layer = kGone[i], memset(hides[i].regions, 0xFF, 32);
        memcpy(bald, kBald, sizeof kBald);
        set(state + 0x58, 1u), set(state + 0x5C, 0u), set(state + 0x60, &hides[0]);
        set(state + 0x68, static_cast<uint16_t>(std::size(kGone))), set(state + 0x6A, static_cast<uint16_t>(std::size(kGone)));
        set(state + 0x48, static_cast<uint32_t>(std::size(kBald))), set(state + 0x4C, static_cast<uint32_t>(std::size(kBald))), set(state + 0x50, &bald[0]);
        if (layer) set(state + 0x40, layer);
#ifdef JOJO_DEV
        if (g_other) for (size_t i = 0; i < std::size(kGoneToo); i++) hides[i].layer = kGoneToo[i];
#endif
    } else {
        // set(record + 0x1C, kPainted), memset(record + 0x20, 0, 3);
        const uint8_t dye[3] = {uint8_t(c.dye >> 16), uint8_t(c.dye >> 8), uint8_t(c.dye)};
        set(record + 0x1C, 0u), memcpy(record + 0x20, dye, 3);
    }
    memcpy(record + 0x30, reinterpret_cast<void*>(like + 0x30), 16);
    set(record + 0x18, get<uint32_t>(like + 0x18));
    set(record, name), set(record + 4, up), set(record + 8, 1u), set(record + 0x0C, 1u), set(record + 0x10, &state[0]);
    insert(record);
    // it holds on to the one it was made after
    if (up) if (const uintptr_t at = find(up)) insert(reinterpret_cast<void*>(at));
    return find(name) != 0;
}

int addAll() {
    __try {
        int in = 1;
        for (const Costume& c : kCostumes) {
            if (find(c.item)) continue;
            if (!find(kRoot) || !find(kChild) || !find(like(c.who))) { in = 0; continue; }
            if (!make(c, true, kJackets, like(c.who), false) || !make(c, false, 0, like(c.who), false)) return -1;
        }
        return in;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return -1;
    }
}

#ifdef JOJO_DEV
bool varyNow(const Costume& c, uint32_t layer, uint32_t like) {
    __try {
        return make(c, true, layer, like, true) && make(c, false, 0, like, true);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
int rawNow(uint32_t item, uint32_t* out) {
    __try {
        const uintptr_t at = find(item), st = at ? get<uintptr_t>(at + 0x10) : 0;
        if (!at) return 0;
        memcpy(out, reinterpret_cast<void*>(at), kRecord);
        if (!st) return 1;
        memcpy(out + 32, reinterpret_cast<void*>(st), kState);
        for (uint32_t i = 0; i < std::min<uint32_t>(get<uint16_t>(at + 0x38), 12); i++) out[80 + i] = get<uint32_t>(get<uintptr_t>(at + 0x30) + i * 4);
        for (uint32_t i = 0; i < std::min<uint32_t>(get<uint32_t>(st + 0x48), 12); i++) out[92 + i] = get<uint32_t>(get<uintptr_t>(st + 0x50) + i * 4);
        for (uint32_t i = 0; i < std::min<uint32_t>(get<uint16_t>(st + 0x68), 16); i++) out[104 + i] = get<uint32_t>(get<uintptr_t>(st + 0x60) + i * 36);
        return 2;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return -1;
    }
}
#endif

int64_t baldNow(uint32_t item) {
    __try {
        for (int i = 0; i < 6 && item; i++) {
            const uintptr_t at = find(item), states = at ? get<uintptr_t>(at + 0x10) : 0;
            if (!at) return i ? 0 : -1;
            for (uint32_t k = 0; states && k < std::min<uint32_t>(get<uint32_t>(at + 8), 64); k++)
                for (const uint32_t b : kBald) if (get<uint32_t>(states + k * kState) == b) return b;
            item = get<uint32_t>(at + 4);
        }
        return 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return -1;
    }
}

uint32_t layerNow(uint32_t item) {
    __try {
        for (int i = 0; i < 6 && item; i++) {
            const uintptr_t at = find(item), states = at ? get<uintptr_t>(at + 0x10) : 0;
            if (!at) return 0;
            if (states && get<uint32_t>(at + 8) > 0) if (const uint32_t l = get<uint32_t>(states + 0x40)) return l;
            item = get<uint32_t>(at + 4);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    return 0;
}

struct Held {
    void* lock = reinterpret_cast<void*>(g_game + kLock);
    Held() { reinterpret_cast<void (*)(void*)>(g_game + kTakeLock)(lock); }
    ~Held() { reinterpret_cast<void (*)(void*)>(g_game + kGiveLock)(lock); }
};

}  // namespace

bool install() {
    size_t size = 0;
    g_game = 0, g_layers.clear();
    if (getGameVersion() != kBuild) return false;
    const uintptr_t game = reinterpret_cast<uintptr_t>(getGameImage(&size));
    if (!game || size < kCatalogue + 8) return false;
    const struct { size_t at; const char* bytes; size_t n; } first[] = {
        {kTakeLock, "\x41\x57\x41\x56\x56\x57\x55\x53\x48\x83\xEC\x28\x8B\x69\x1C\x48", 16},
        {kGiveLock, "\x48\x8B\x01\xFF\x49\x10\x75\x2A", 8},
        {kInsert, "\x41\x57\x41\x56\x41\x55\x41\x54\x56\x57\x55\x53\x48\x83\xEC\x68", 16}};
    for (const auto& f : first) if (memcmp(reinterpret_cast<void*>(game + f.at), f.bytes, f.n) != 0) return false;
    g_game = game;
    return true;
}

int add() {
    if (!g_game) return -1;
    const Held held;
    return addAll();
}

uint32_t layer(uint32_t item) {
    if (!g_game || !item) return 0;
    if (const auto it = g_layers.find(item); it != g_layers.end()) return it->second;
    uint32_t l;
    {
        const Held held;
        l = layerNow(item);
    }
    if (l) g_layers[item] = l;
    return l;
}

bool top(uint32_t item) {
    if (item == kBadge) return true;
    const uint32_t l = layer(item);
    return l == 0xBBFA031C || l == 0x15793985 || l == 0x64B4D967 || l == 0x752A6EBA || l == 0x8FF4334D || l == 0x6593DC29;
}

uint32_t bald(uint32_t item) {
    if (!g_game || !item) return 0;
    if (const auto it = g_bald.find(item); it != g_bald.end()) return it->second;
    int64_t is;
    {
        const Held held;
        is = baldNow(item);
    }
    if (is < 0) return 0;
    return g_bald[item] = static_cast<uint32_t>(is);
}

int of(uint32_t item) {
    for (int i = 0; i < kMany; i++) if (kCostumes[i].item == item) return i;
    return -1;
}
int named(const char* id) {
    for (int i = 0; i < kMany; i++) if (!strcmp(kCostumes[i].id, id)) return i;
    return -1;
}

#ifdef JOJO_DEV
uint32_t vary(int which, uint32_t layer, uint32_t like, bool other, uint64_t model) {
    static uint32_t n = 0;
    if (!g_game || which < 0 || which >= kMany) return 0;
    Costume c = kCostumes[which];
    c.item = 0x0A110000u + n * 2, c.root = c.item + 1, n++;
    if (model) c.model = model;
    const Held held;
    g_other = other;
    const bool ok = varyNow(c, layer, like);
    g_other = false;
    return ok ? c.item : 0;
}
int raw(uint32_t item, uint32_t* out) { const Held held; return rawNow(item, out); }
#endif

bool clothing(uint32_t item) {
    const uint32_t l = layer(item);
    return l && std::find(std::begin(kClothes), std::end(kClothes), l) != std::end(kClothes);
}
bool shows(uint32_t item) {
    if (item == kCrate) return true;
    const uint32_t l = layer(item);
    if (l == kPack) return false;
    return clothing(item) && std::find(std::begin(kGone), std::end(kGone), l) == std::end(kGone);
}

}  // namespace kits
