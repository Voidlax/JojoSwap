#include "fake.h"
#include "plate.h"
using fake::check;

namespace { struct Car { Entity v; uint64_t model; bool mine; std::string plate; bool drawn; int tries = 0; }; std::vector<Car> g_all;
Car* find(Entity v) { for (Car& c : g_all) if (c.v == v) return &c; return nullptr; } }
extern "C" int worldGetAll(int, Entity* out, int) { int n = 0; for (const Car& c : g_all) out[n++] = c.v; return n; }
extern "C" BOOL vehiclePlateGet(Vehicle v, char* out, int cap) { Car* c = find(v); if (!c || c->plate.empty()) return FALSE; strcpy_s(out, cap, c->plate.c_str()); return TRUE; }
extern "C" BOOL vehiclePlateSet(Vehicle v, const char* s) { Car* c = find(v); c->tries++; if (c->plate.empty() || c->drawn) return FALSE; c->plate = s; return TRUE; }

int main() {
    const uint64_t ganado = 0x65A46D35B8A9CFADull;
    fake::natives[0x6DEF2C9A2589560C] = [](const fake::Args& a) { return fake::Ret(find(a.entity(0))->model); };
    fake::natives[0xB24B442EEC7E6F09] = [](const fake::Args& a) { return fake::Ret(find(a.entity(0))->mine ? 1 : 0); };
    double t = 100;
    const auto run = [&](double s) { for (double e = t + s; t < e; t += 0.016) plate::step(t); };
    g_all = {{{1, 1}, ganado, true, "", false}, {{2, 1}, ganado, false, "AH3  76Y", false}, {{3, 1}, 0x1234B8A9CFADull, true, "AH4  76Y", false}, {{4, 1}, ganado, true, "J26  B7E", true}};
    run(0.3);
    check(g_all[0].plate.empty(), "no plate yet, waits");
    g_all[0].plate = "J26  B7E";
    run(0.3);
    check(g_all[0].plate == "ORA  ORA", "his car");
    check(g_all[1].plate == "AH3  76Y", "traffic keeps its own");
    check(g_all[2].plate == "AH4  76Y", "another model keeps its own");
    run(20);
    const int tries = g_all[3].tries;
    run(20);
    check(g_all[3].tries == tries && g_all[0].tries < 8, "gives up on one already drawn");
    g_all.erase(g_all.begin()); run(1);
    g_all.push_back({{1, 1}, ganado, true, "J26  B7E", false}); run(1);
    check(g_all.back().plate == "ORA  ORA", "the next time it's made");
    return fake::bad;
}
