// The way to a ped's pieces and to their keys comes from Kerosene (MIT, metaped.cpp, with nvianin's and arcalone's findings).
#include "dress.h"
#include "natives.h"

#include <algorithm>
#include <cstring>

namespace dress {
namespace {

constexpr uint32_t kBuild = 1794606036;
constexpr size_t kPedOf = 0x526E340, kLookOf = 0xFE83B0, kKeyOf = 0x1A67930, kLoaded = 0x19E4DD0, kLoad = 0x7A0E80;
constexpr int kMostPieces = 256;
// some of them get their face looked at when they are drawn, and ours has the game unload it: read 0x10 of nothing
constexpr size_t kFace = 0x3998BB0;
constexpr uint8_t kFaceWas[] = {0x48, 0x8D, 0x04, 0xC1, 0x48, 0x8B, 0x40, 0x18, 0x48, 0x8B, 0x78, 0x10, 0x48, 0x85, 0xFF, 0x74, 0x49};
constexpr uint8_t kFaceNow[] = {0x48, 0x8B, 0x4C, 0xC1, 0x18, 0xE3, 0x53, 0x48, 0x8B, 0x79, 0x10, 0x48, 0x85, 0xFF, 0x74, 0x4A, 0x90};
static_assert(sizeof kFaceWas == sizeof kFaceNow);

uintptr_t g_game = 0;
bool g_faces = true;

template <class F> F* at(size_t rva) { return reinterpret_cast<F*>(g_game + rva); }
uintptr_t pedOf(const Ped& ped) { return at<uintptr_t(const Entity*)>(kPedOf)(&ped); }

int readPieces(uintptr_t ped, Piece* out) {
    __try {
        const uintptr_t look = at<uintptr_t(uint32_t)>(kLookOf)(*reinterpret_cast<uint32_t*>(ped + 0x9C));
        if (!look) return 0;
        const uint32_t count = *reinterpret_cast<uint32_t*>(look + 0x160);
        if (count > kMostPieces) return 0;
        for (uint32_t i = 0; i < count; i++) {
            const uintptr_t entry = *reinterpret_cast<uintptr_t*>(look + 0x168 + i / 3 * 8) + i % 3 * 0x28;
            const uintptr_t what = *reinterpret_cast<uintptr_t*>(entry), record = *reinterpret_cast<uintptr_t*>(entry + 8);
            Piece& p = out[i];
            p = Piece{};
            p.item = *reinterpret_cast<uint32_t*>(what + 0x50);
            p.category = *reinterpret_cast<uint32_t*>(what + 0x54);
            for (int o = 0; record && p.item && o <= 0x20; o += 4)
                if (*reinterpret_cast<uint32_t*>(record + o) == p.item && *reinterpret_cast<uint8_t*>(record + o + 11) == 0xFF) {
                    memcpy(&p.key, reinterpret_cast<void*>(record + o), 12);
                    break;
                }
        }
        return static_cast<int>(count);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;  // it is being built on another thread
    }
}

struct alignas(16) Key { uint8_t b[16] = {}; };

bool keyOf(uintptr_t ped, const Piece& p, Key* k) {
    memcpy(k->b, p.key.data(), 12);
    if (p.key[11] == 0xFF) {
        if (p.state) memcpy(k->b + 4, &p.state, 4);
        return true;
    }
    __try {
        const uint32_t body = *reinterpret_cast<uint32_t*>(*reinterpret_cast<uintptr_t*>(ped + 0x20) + 0x264);
        at<uint8_t*(uint8_t*, uint32_t, uint32_t, uint32_t)>(kKeyOf)(k->b, p.item, body != 0 && body != 0xF6A70676u, p.state);
        k->b[10] = 0x0F;  // near and far
        return memcmp(k->b, &p.item, 4) == 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
bool loaded(const Key& k) { return at<uint8_t(const uint8_t*)>(kLoaded)(k.b) != 0; }
void ask(const Key& k) {
    struct Call { const void* data; uintptr_t run, copy, destroy; };
    alignas(16) uint8_t out[16] = {};
    alignas(16) float pos[4] = {};
    const Call none[2] = {};
    at<void*(uint8_t*, const uint8_t*, uint32_t, const float*, const Call*, const Call*)>(kLoad)(out, k.b, 0, pos, &none[0], &none[1]);
}

bool place(const Ped& who, const Piece& piece, bool again) {
    const uintptr_t ped = g_game ? pedOf(who) : 0;
    Key k;
    if (!ped || !keyOf(ped, piece, &k)) return false;
    if (!loaded(k)) {
        if (again) ask(k);
        return false;
    }
    uint64_t low;
    uint32_t high;
    memcpy(&low, k.b, 8), memcpy(&high, k.b + 8, 4);
    _UNNAMED::VI_APPLY_ITEM_TO_PED(who, low, static_cast<int>(high), TRUE);
    return true;
}

bool noFace() {
    uint8_t* p = at<uint8_t>(kFace);
    if (memcmp(p, kFaceNow, sizeof kFaceNow) == 0) return true;
    DWORD was = 0;
    if (memcmp(p, kFaceWas, sizeof kFaceWas) != 0 || !VirtualProtect(p, sizeof kFaceNow, PAGE_EXECUTE_READWRITE, &was)) return false;
    memcpy(p, kFaceNow, sizeof kFaceNow);
    VirtualProtect(p, sizeof kFaceNow, was, &was);
    FlushInstructionCache(GetCurrentProcess(), p, sizeof kFaceNow);
    return true;
}

}  // namespace

bool install() {
    size_t size = 0;
    g_game = 0;
    if (getGameVersion() != kBuild) return false;
    const uintptr_t game = reinterpret_cast<uintptr_t>(getGameImage(&size));
    const struct { size_t at; const char* bytes; size_t n; } first[] = {
        {kPedOf, "\x56\x48\x83\xEC\x20\xE8", 6}, {kLookOf, "\x89\xC8\x25\x00\x00\x3E\x00\x3D", 8}, {kKeyOf, "\x56\x57\x55\x53\x48\x83\xEC\x28\x44\x89\xC0", 11},
        {kLoaded, "\x56\x57\x48\x83\xEC\x28\x48\x89\xCE", 9}, {kLoad, "\x56\x57\x48\x83\xEC\x78\x4C\x89\xC8", 9}};
    for (const auto& f : first)
        if (!game || size < 0x5300000 || memcmp(reinterpret_cast<void*>(game + f.at), f.bytes, f.n) != 0) return false;
    g_game = game;
    if (!noFace()) logLine("JojoSwap: the face check is not where it was, the others of the story stay themselves"), g_faces = false;
    return true;
}

Look pieces(const Ped& who) {
    const uintptr_t ped = g_game ? pedOf(who) : 0;
    if (!ped) return {};
    static Piece all[kMostPieces];
    return Look(all, all + readPieces(ped, all));
}

bool others() { return g_faces; }

int ours(const Look& look) {
    for (const Piece& p : look) if (const int i = kits::of(p.item); i >= 0) return i;
    return -1;
}

bool put(const Ped& who, int costume, bool again) { return costume >= 0 && place(who, Piece{kits::kCostumes[costume].item}, again); }
bool give(const Ped& who, const Piece& piece) { return place(who, piece, true); }

#ifdef JOJO_DEV
int test(const Ped& who, uint32_t item, uint8_t* key) {
    const uintptr_t ped = g_game ? pedOf(who) : 0;
    Key k;
    if (!ped || !keyOf(ped, Piece{item}, &k)) return -1;
    memcpy(key, k.b, 16);
    return place(who, Piece{item}, true);
}
#endif

void off(const Ped& who, uint32_t item) { vh::invoke<void>(0xD91AA37E72B91618ull, who, item); }

Look strip(const Ped& who, const Look& now, int costume, bool over) {
    const bool story = costume >= 0 && kits::kCostumes[costume].who >= kits::kPeople;
    Look gone;
    for (const Piece& p : now) {
        const int i = kits::of(p.item);
        if (i >= 0 ? i != costume : kits::shows(p.item) || (story && kits::top(p.item)) || (over && kits::sheds(p.item))) off(who, p.item), gone.push_back(p);
    }
    return gone;
}

}  // namespace dress
