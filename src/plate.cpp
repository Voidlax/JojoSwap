#include "main.h"
#include "natives.h"
#include "plate.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <vector>

namespace plate {
namespace {
constexpr const char* kText = "ORA  ORA";  // the logo covers the middle two
constexpr uint64_t kGanado = 0x65A46D35B8A9CFADull;
constexpr uint64_t kModel = 0x6DEF2C9A2589560Cull;  // the whole 64 bits of GET_ENTITY_MODEL
struct Car { Vehicle v; double since; bool done; };
std::vector<Car> g_cars;
}  // namespace

void step(double t) {
    static double looked = 0;
    if (t - looked < 0.1) return;
    looked = t;
    static Entity all[512];
    const int n = std::clamp(worldGetAll(VH_WORLD_VEHICLES, all, 512), 0, 512);
    g_cars.erase(std::remove_if(g_cars.begin(), g_cars.end(), [&](const Car& c) { return std::find(all, all + n, c.v) == all + n; }), g_cars.end());
    for (int i = 0; i < n; i++) {
        auto c = std::find_if(g_cars.begin(), g_cars.end(), [&](const Car& o) { return o.v == all[i]; });
        if (c == g_cars.end()) {
            const bool his = vh::invoke<uint64_t>(kModel, all[i]) == kGanado;
            c = g_cars.insert(g_cars.end(), {all[i], t, !his});
        }
        // it can only be changed in the first second
        if (c->done || !ENTITY::IS_ENTITY_A_MISSION_ENTITY(all[i])) continue;
        char now[9] = "";
        if (vehiclePlateGet(all[i], now, 9) && !std::strcmp(now, kText)) { c->done = true; continue; }
        const bool ok = vehiclePlateSet(all[i], kText) != 0;
        if (!ok && t - c->since < 5) continue;
        c->done = true;
        char line[80];
        snprintf(line, sizeof line, "JojoSwap: plate \"%s\" %s after %.1f s", now, ok ? "changed" : "stayed", t - c->since);
        logLine(line);
    }
}
}  // namespace plate
