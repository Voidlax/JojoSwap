// The items come from VISE's wardrobe natives (docs/native-wardrobe-store.md there, natives by Clairikus).
#include "outfits.h"
#include "natives.h"

#include <fstream>
#include <string>

namespace outfits {
namespace {

constexpr double kAgain = 0.5, kLookAgain = 5, kRest = 60;
constexpr int kMostTries = 240;
// layers it could be listed with, best first
constexpr uint32_t kLayers[] = {kits::kJackets, 0xBBFA031C, 0x752A6EBA, 0x15793985};

std::wstring g_file;
std::string g_trouble;
int g_kept[kits::kPeople] = {-2, -2};

enum Step { Kit, Place, Item, Name, Own, List, Grant, Done };
constexpr const char* kSteps[] = {"clothes", "place", "item", "name", "own look", "menu", "wardrobe"};
struct Wardrobe {
    int step = Kit, at = 0, tries = 0;
    double next = 0, look = 0;
    uint32_t like = 0, slot = 0;
    bool told = false;
} g_of[kits::kPeople];

int vise(uint64_t native, uint64_t a) { return vh::invoke<int>(native, a); }
int vise(uint64_t native, uint64_t a, uint64_t b) { return vh::invoke<int>(native, a, b); }
bool there(uint32_t item) { return vise(0x5649534557524448ull, 0, item) != 0; }

int nextOf(int who, int at) {
    while (at < kits::kMany && kits::kCostumes[at].who != who) at++;
    return at;
}

bool place(const Ped& player, int who, Wardrobe& w) {
    const std::vector<closet::Owned> all = closet::all(player);
    for (const uint32_t layer : kLayers) {
        for (const closet::Owned& o : all) {
            if (!o.slot || kits::of(o.item) >= 0 || kits::layer(o.item) != layer) continue;
            w.like = o.item, w.slot = o.slot;
            char line[112];
            snprintf(line, sizeof line, "JojoSwap: %s's go in %08X, like %08X on %08X", who ? "Lucia" : "Jason", w.slot, w.like, layer);
            logLine(line);
            return true;
        }
    }
    return false;
}

}  // namespace

int who(const Ped& ped) {
    const uint32_t h = static_cast<uint32_t>(PERSCHAR::VI_GET_PERSCHAR_CHARACTER_HASH(PERSCHAR::_GET_PERSCHAR_INDEX_FROM_PED_INDEX(ped)));
    for (int i = 0; i < kits::kPeople; i++) if (h == kits::kPerson[i]) return i;
    return -1;
}

void install(HMODULE module) {
    wchar_t path[MAX_PATH] = {};
    GetModuleFileNameW(module, path, MAX_PATH);
    g_file = path;
    g_file = g_file.substr(0, g_file.find_last_of(L"\\/") + 1) + L"JojoSwap-worn.txt";
    g_trouble.clear();
    for (int i = 0; i < kits::kPeople; i++) g_of[i] = {}, g_kept[i] = -2;
    std::ifstream in(g_file);
    for (std::string name, id; in >> name >> id;) {
        const int i = name == "lucia";
        g_kept[i] = id == "own" ? -1 : kits::named(id.c_str());
        if (id != "own" && (g_kept[i] < 0 || kits::kCostumes[g_kept[i]].who != i)) g_kept[i] = -2;
    }
}

int kept(int who) { return g_kept[who]; }
void keep(int who, int costume) {
    if (g_kept[who] == costume) return;
    g_kept[who] = costume;
    std::ofstream out(g_file);
    for (int i = 0; i < kits::kPeople; i++) if (g_kept[i] != -2) out << (i ? "lucia " : "jason ") << (g_kept[i] < 0 ? "own" : kits::kCostumes[g_kept[i]].id) << "\n";
}

void tick(const Ped& player, int who, double t) {
    if (who < 0) return;
    Wardrobe& w = g_of[who];
    if (w.step == Done) {
        if (t < w.look) return;
        w.look = t + kLookAgain;
        if (kits::add() <= 0) w = {};
        else if (!there(kits::kCostumes[nextOf(who, 0)].item)) w.step = Grant, w.at = nextOf(who, 0);  // another save was loaded
        return;
    }
    if (t < w.next) return;
    const kits::Costume& c = kits::kCostumes[w.at < kits::kMany ? w.at : 0];
    int got = 0;
    switch (w.step) {
        case Kit: got = kits::add(); break;
        case Place: got = place(player, who, w); break;
        case Item: got = vise(0x5649534549494144ull, c.item, w.like) == 1; break;
        case Name: got = vh::invoke<int>(0x56495345494E414Dull, uint64_t(c.item), c.name) > 0; break;
        case Own: got = vise(0x56495345494B4954ull, c.item) == 1; break;
        case List: got = vise(0x564953455341444Cull, c.item, w.like) > 0; break;
        case Grant: got = there(c.item) || vh::invoke<int>(0x5649534557475254ull, uint64_t(c.item), uint64_t(w.slot), uint64_t(1)) >= 0; break;
    }
    if (got > 0) {
        w.tries = 0;
        if (w.step < Item) { w.step++, w.at = nextOf(who, 0); return; }
        w.at = nextOf(who, w.at + 1);  // every one of theirs through a step, then the next step
        if (w.at < kits::kMany) return;
        w.step++, w.at = nextOf(who, 0);
        if (w.step == Done) g_trouble.clear(), w.told = false;
        if (w.step == Done) logLine(who ? "JojoSwap: DIO is in Lucia's wardrobe" : "JojoSwap: Jotaro is in Jason's wardrobe");
    } else if (got < 0 || ++w.tries >= kMostTries) {
        w.tries = 0, w.next = t + kRest;  // she may have nothing in hers yet
        if (w.told) return;
        w.told = true;
        const std::string line = std::string("JojoSwap: could not get into the wardrobe. It needs VISE 1.1.0 (") + kSteps[w.step] + ")";
        if (w.step != Place) g_trouble = line;
        logLine(line.c_str());
    } else {
        w.next = t + kAgain;
    }
}

bool ready(int who) { return who >= 0 && g_of[who].step == Done; }
const closet::Owned* worn(const std::vector<closet::Owned>& all) {
    for (const closet::Owned& o : all) if (o.worn && kits::of(o.item) >= 0) return &o;
    return nullptr;
}
const char* trouble() { return g_trouble.empty() ? nullptr : g_trouble.c_str(); }

}  // namespace outfits
