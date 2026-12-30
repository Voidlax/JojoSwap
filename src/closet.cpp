// The game's own ways to its inventory and to dressing somebody from it, found for Mandom.
#include "closet.h"
#include "natives.h"

#include <algorithm>
#include <cstring>

namespace closet {
namespace {

constexpr uint32_t kBuild = 1794606036;
constexpr size_t kPedOf = 0x526E340, kPedPool = 0xABB6918, kNewLook = 0x1AD8D40, kTie = 0x1AD8A60, kFill = 0x2772770, kMake = 0x27993D0;
constexpr size_t kMade = 0x384FD20, kCopyMade = 0x2FA9450, kFailed = 0x2799220, kCopyFailed = 0x13B41F0, kNothing = 0x4380;
constexpr uint32_t kCharacter = 0x4F31C2D3u, kWardrobe = 0x350BCC77u, kWardrobeSlot = 0x3DABBFA7u, kMan = 0x28B9713Fu, kWoman = 0xF31883A7u, kLucia = 0xD058819Fu;

uintptr_t g_game = 0;

struct Call { const void* data; uintptr_t run, copy, destroy; };
struct Slot { uint32_t ped, look, flag, ref[2]; };
static_assert(sizeof(Slot) == 0x14);

template <class F> F* at(size_t rva) { return reinterpret_cast<F*>(g_game + rva); }
uintptr_t pedOf(const Ped& ped) { return at<uintptr_t(const Entity*)>(kPedOf)(&ped); }

uint32_t slotOf(uintptr_t ped) {
    const uintptr_t pool = *at<uintptr_t>(kPedPool);
    const uint32_t i = static_cast<uint32_t>((ped - *reinterpret_cast<uintptr_t*>(pool)) / *reinterpret_cast<uint32_t*>(pool + 8)) & 0x1FFFF;
    return ((*reinterpret_cast<uint32_t**>(pool + 0x28))[i] & 0xFFFE0000u) | i;
}

// The game makes it on its own time, puts it on the ped and frees it.
bool make(uintptr_t ped, uint32_t look) {
    const Slot slot{slotOf(ped), look, 0, {0, 0}};
    const Call made{&slot, g_game + kMade, g_game + kCopyMade, g_game + kNothing}, failed{&look, g_game + kFailed, g_game + kCopyFailed, g_game + kNothing};
    return at<uint8_t(uint32_t, uint8_t, const Call*, const Call*)>(kMake)(look, 1, &made, &failed) != 0;
}

struct alignas(16) Thing {  // of the inventory
    uint8_t b[128] = {};
    uint32_t get(int o) const { uint32_t v; memcpy(&v, b + o, 4); return v; }
    uint32_t item() const { return get(0x10); }
    uint32_t children() const { return get(0x38); }
    bool hasParent() const { return (get(0x14) | get(0x18) | get(0x1C) | get(0x20)) != 0; }
    Any id() const { return reinterpret_cast<Any>(b); }
};
bool child(int bag, const Thing& of, uint32_t i, Thing& out) {
    out = Thing{};
    return INVENTORY::_INVENTORY_GET_INVENTORY_ITEM_CHILD(bag, of.id(), static_cast<int>(i), reinterpret_cast<Any>(out.b)) != FALSE;
}

void equip(int bag, const std::array<uint64_t, 2>& id, bool on) {
    alignas(16) uint64_t copy[4] = {id[0], id[1], 0, 0};
    INVENTORY::_INVENTORY_EQUIP_ITEM_WITH_GUID(bag, reinterpret_cast<Any>(copy), on, 0);
}
int bagOf(const Ped& ped) { return INVENTORY::_INVENTORY_GET_INVENTORY_ID_FROM_PED(ped); }

bool build(const Ped& player, const std::vector<uint32_t>& items) {
    const uintptr_t ped = pedOf(player);
    uint32_t look = 0xFFFFFFFFu;
    uint8_t created = 0;
    at<uintptr_t(uint32_t*, uint8_t*, uint8_t)>(kNewLook)(&look, &created, 2);
    if ((look & 0xFFFF) == 0xFFFF || !at<uint8_t(uintptr_t, uint32_t)>(kTie)(ped, look)) return false;
    for (uint32_t i : items) {
        const uint32_t ref[2] = {i, 0};
        at<uintptr_t(uint32_t, uintptr_t, const uint32_t*, uintptr_t, uintptr_t, uint32_t)>(kFill)(look, ped, ref, 0, 0, 0);
    }
    return make(ped, look);
}

}  // namespace

bool install() {
    size_t size = 0;
    g_game = 0;
    if (getGameVersion() != kBuild) return false;
    g_game = reinterpret_cast<uintptr_t>(getGameImage(&size));
    const struct { size_t at; const char* bytes; size_t n; } first[] = {
        {kPedOf, "\x56\x48\x83\xEC\x20\xE8", 6}, {kTie, "\x41\xB0\x02\xE9", 4}, {kMake, "\x41\x56\x56\x57\x53\x48\x81\xEC", 8},
        {kMade, "\x56\x57\x48\x83\xEC\x78\x44\x8B\x01", 9}, {kFill, "\x55\x41\x57\x41\x56\x41\x55\x41\x54", 9}};
    for (const auto& f : first)
        if (!g_game || size < 0xABBF000 || memcmp(at<void>(f.at), f.bytes, f.n) != 0) g_game = 0;
    return g_game != 0;
}

std::vector<Owned> all(const Ped& player) {
    std::vector<Owned> out;
    const int bag = bagOf(player);
    if (bag == -1) return out;
    alignas(16) uint64_t none[4] = {}, id[4] = {};
    if (!INVENTORY::INVENTORY_GET_GUID_FROM_ITEMID(bag, reinterpret_cast<Any>(none), kWardrobe, kWardrobeSlot, reinterpret_cast<Any>(id))) return out;
    Thing root;
    for (int up = 0; up < 8; up++) {
        root = Thing{};
        if (!INVENTORY::INVENTORY_GET_INVENTORY_ITEM(bag, reinterpret_cast<Any>(id), reinterpret_cast<Any>(root.b), FALSE)) return out;
        if (!root.hasParent()) break;
        memcpy(id, root.b + 0x14, 16);
    }
    // Both characters' wardrobes are in there: the player's is the one with their body in it.
    const uint32_t body = static_cast<uint32_t>(PERSCHAR::VI_GET_PERSCHAR_CHARACTER_HASH(PERSCHAR::_GET_PERSCHAR_INDEX_FROM_PED_INDEX(player))) == kLucia ? kWoman : kMan;
    Thing character, closet, t;
    for (uint32_t i = 0; i < root.children() && i < 64; i++) {
        if (!child(bag, root, i, character) || character.item() != kCharacter) continue;
        for (uint32_t j = 0; j < character.children() && j < 256; j++) {
            if (!child(bag, character, j, closet) || closet.item() != kWardrobe) continue;
            bool theirs = false;
            for (uint32_t n = 0; n < closet.children() && n < 8192; n++) {
                if (!child(bag, closet, n, t)) continue;
                if (t.item() == kMan || t.item() == kWoman) {
                    theirs = theirs || t.item() == body;
                    continue;  // never taken off
                }
                Owned o;
                o.item = t.item(), o.slot = t.get(0x24), o.worn = t.b[0x28] != 0;
                memcpy(o.id.data(), t.b, 16);
                out.push_back(o);
            }
            if (theirs) return out;
            out.clear();
        }
    }
    return out;
}

bool wear(const Ped& player, const Owned& piece, const std::vector<uint32_t>& keep) {
    if (!g_game) return false;
    const int bag = bagOf(player);
    std::vector<uint32_t> items{piece.item};
    for (const Owned& o : all(player)) {
        if (!o.worn) continue;
        if (o.slot == piece.slot) equip(bag, o.id, false);
        else items.push_back(o.item);
    }
    equip(bag, piece.id, true);
    for (uint32_t i : keep) if (std::find(items.begin(), items.end(), i) == items.end()) items.push_back(i);
    return build(player, items);
}

void mark(const Ped& player, const Owned& piece) {
    const int bag = bagOf(player);
    if (bag == -1) return;
    for (const Owned& o : all(player)) if (o.worn && o.slot == piece.slot) equip(bag, o.id, false);
    equip(bag, piece.id, true);
}

bool dress(const Ped& player, std::vector<uint32_t> items, bool worn) {
    if (!g_game) return false;
    if (worn) {
        std::vector<uint32_t> his;
        for (const Owned& o : all(player)) if (o.worn) his.push_back(o.item);
        if (his.empty()) return false;
        for (uint32_t i : items) if (std::find(his.begin(), his.end(), i) == his.end()) his.push_back(i);
        items = his;
    }
    return !items.empty() && build(player, items);
}

}  // namespace closet
