// getting into the wardrobe, and what he had on when the game was closed
#include "fake.h"
#include "closet.h"
#include "kits.h"
#include "outfits.h"
#include <fstream>
#include <set>
using fake::check;

static int g_kits = 1;
static std::vector<closet::Owned> g_closet;
static std::set<uint32_t> g_has;
static bool g_vise = true;

namespace kits {
int add() { return g_kits; }
int of(uint32_t i) { for (int k = 0; k < kMany; k++) if (kCostumes[k].item == i) return k; return -1; }
int named(const char* id) { for (int k = 0; k < kMany; k++) if (!strcmp(kCostumes[k].id, id)) return k; return -1; }
uint32_t layer(uint32_t) { return kJackets; }
}
namespace closet { std::vector<Owned> all(const Ped&) { return g_closet; } }

int main() {
    const Ped me{1, 0};
    double t = 100;
    const auto run = [&](int who, double s) { for (const double end = t + s; t < end; t += 0.02) outfits::tick(me, who, t); };
    fake::natives[0x5649534557524448ull] = [](const fake::Args& a) { return int(g_has.count(static_cast<uint32_t>(a.a[1]))); };
    fake::natives[0x5649534549494144ull] = [](const fake::Args&) { return int(g_vise ? 1 : -1); };
    fake::natives[0x56495345494E414Dull] = fake::natives[0x56495345494B4954ull] = fake::natives[0x564953455341444Cull] = [](const fake::Args&) { return 1; };
    fake::natives[0x5649534557475254ull] = [](const fake::Args& a) { return g_has.insert(static_cast<uint32_t>(a.a[0])), 1; };
    outfits::install(nullptr);
    outfits::keep(kits::Jason, 2), outfits::keep(kits::Lucia, kits::first(kits::Lucia) + 1);
    outfits::install(nullptr);
    check(outfits::kept(0) == 2 && outfits::kept(1) == kits::first(kits::Lucia) + 1, "still on after a restart");
    outfits::keep(kits::Jason, -1), outfits::install(nullptr);
    check(outfits::kept(0) == -1, "his own clothes too");

    run(kits::Lucia, 130);
    check(!outfits::ready(1) && !outfits::trouble(), "nothing in hers yet, no fuss about it");
    closet::Owned o; o.item = 0x5555, o.slot = 9;
    g_closet = {o}, run(kits::Lucia, 65);
    check(outfits::ready(1) && static_cast<int>(g_has.size()) == kits::kHers, "in it once there is something");
    run(kits::Jason, 5);
    check(outfits::ready(0) && static_cast<int>(g_has.size()) == kits::first(kits::Cal), "and in his");
    g_has.clear(), run(kits::Jason, 8);
    check(static_cast<int>(g_has.size()) == kits::first(kits::Lucia) && outfits::ready(0), "again when another save is loaded");
    run(kits::Lucia, 8);
    check(static_cast<int>(g_has.size()) == kits::first(kits::Cal), "for both");

    outfits::install(nullptr), g_vise = false, run(kits::Jason, 125);
    check(!outfits::ready(0) && outfits::trouble(), "says it when it can't");
    g_vise = true, run(kits::Jason, 65);
    check(outfits::ready(0) && !outfits::trouble(), "and gets in later all the same");
    outfits::keep(kits::Jason, -1);
    printf("%d failed\n", fake::bad);
    return fake::bad != 0;
}
