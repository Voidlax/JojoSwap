#include "fake.h"
#include "names.h"
#include "sound.h"
#include "tbc.h"
using fake::check;
using namespace tbc;
namespace { int g_hide = -1, g_want[3] = {}, g_drawn = 0, g_tries = 0; float g_x = 0, g_w = 0; }
namespace names { void hide(int w) { g_hide = w; } int wanted(int i) { return g_want[i]; } }
namespace { int g_song = -1, g_played = 0, g_faded = -1; }
namespace sound {
int play(const std::wstring& f, V3, float) { check(f.find(L"tbc.wav") != f.npos, "its song"); return g_played++, g_song; }
void move(int, V3) {}
void fade(int w, double) { if (w >= 0) g_faded = w; }
}
extern "C" int createTexture(const char* p) { return strstr(p, "tbc.png") && ++g_tries > 2 ? 0 : -2; }
extern "C" void drawImage(int, float x, float, float w, float, float) { g_drawn++, g_x = x, g_w = w; }
extern "C" void drawRect(float, float, float, float, uint32_t) {}

struct Try {
    End e;
    Now n;
    int asked[3] = {5, 5, 5};
    double t = 100, up = -1;
    void run(double s, int word = -1) { for (const double end = t + s; t < end; t += 0.1) { if (word >= 0) asked[word]++; up = e.step(n, asked, t); } }
};

int main() {
    { Try a; a.run(1); check(a.up < 0, "what was asked before it came doesn't count"); }
    { Try a; a.run(1); a.run(1, Wasted), a.run(1, Busted); check(a.up < 0 && a.e.hides(a.n, a.t) == 1 << Failed, "the words in a menu stay"); }
    { Try a; a.run(1), a.n.dead = true, a.run(2); check(a.up < 0 && a.e.hides(a.n, a.t) & 1 << Wasted, "dead, but nothing up yet"); a.run(0.2, Wasted); check(a.up >= 0, "with the word comes the arrow");
      a.run(9); check(a.up > 8, "stays"); a.n.faded = true, a.run(0.2); check(a.up < 0, "until it goes black"); a.run(1, Wasted), a.n.faded = false, a.n.dead = false, a.run(3); check(a.up < 0, "and that was it"); }
    { Try a; a.run(1), a.n.dead = true, a.run(1, Wasted), a.n.dead = false, a.run(2); check(a.up < 0, "up again without going black"); }
    { Try a; a.run(1), a.n.wanted = true, a.run(1), a.n.wanted = false, a.run(2), a.run(0.2, Busted); check(a.up >= 0, "arrested"); a.run(12); check(a.up < 0, "not forever"); }
    { Try a; a.run(1), a.n.wanted = a.n.paused = true, a.run(1, Busted); check(a.up < 0 && !(a.e.hides(a.n, a.t) & 1 << Busted), "wanted, but in the menu"); }
    { Try a; a.run(1), a.run(0.2, Failed); check(a.up >= 0, "a mission failed"); }
    { Try a; a.run(1), a.n.paused = true, a.run(1, Failed); check(a.up < 0 && !(a.e.hides(a.n, a.t) & 1 << Failed), "but not in the menu"); a.n.paused = false, a.run(1); check(a.up < 0, "nor after it"); }

    // with the game
    double t = 10;
    Ped me{};
    memset(&me, 1, sizeof me);
    bool dead = false;
    int stars = 0;
    const auto of = [](auto call) { fake::id = 0; call(); return fake::id; };
    fake::natives[of([] { (void)PLAYER::PLAYER_PED_ID(); })] = [&](const fake::Args&) { return fake::Ret{me}; };
    fake::natives[of([] { (void)ENTITY::DOES_ENTITY_EXIST(Entity{}); })] = [](const fake::Args&) { return fake::Ret{1}; };
    fake::natives[of([] { (void)ENTITY::IS_ENTITY_DEAD(Entity{}); })] = [&](const fake::Args&) { return fake::Ret{dead ? 1 : 0}; };
    float wide = 16 / 9.0f;
    fake::natives[of([] { (void)GRAPHICS::_GET_ASPECT_RATIO(); })] = [&](const fake::Args&) { return fake::Ret{wide}; };
    const auto run = [&](double s, bool on = true) { for (const double e = t + s; t < e; t += 0.05) step(on, false, t); };
    step(true, false, t), check(!ready() && g_hide == 0, "without its picture the words stay");
    install(nullptr), run(1), check(ready() && g_hide == 1 << Failed, "picture's there");
    dead = true, run(1), g_want[Wasted]++, g_drawn = 0, step(true, false, t);
    check(g_drawn == 1 && g_x > 0.9f, "comes in from the right"); t += 0.05, run(1);
    check(fabs(g_x * 1920 - 110) < 1 && fabs(g_w * 1920 - 638) < 1, "to where it is in the anime");
    wide = 32 / 9.0f, run(0.1), check(fabs(g_x * 3840 - 110) < 1 && fabs(g_w * 3840 - 638) < 1, "just as big on a wide screen");
    check(g_played == 1 && g_faded < 0, "looked for the song once");
    dead = false, run(3), dead = true, g_song = 7, run(1), g_want[Wasted]++, g_drawn = 0, run(3.4);
    check(g_played == 2 && !g_drawn && g_hide & 1 << Wasted, "with the song the arrow waits for the hit");
    run(0.3), check(g_drawn > 0 && g_faded < 0, "and there it is");
    dead = false, run(3), check(g_faded == 7, "song goes with it");
    fake::natives[of([] { (void)PLAYER::GET_PLAYER_WANTED_LEVEL(Entity{}); })] = [&](const fake::Args&) { return fake::Ret{stars}; };
    check(!(g_hide & 1 << Busted), "nobody after him"), stars = 1, run(1), check(g_hide & 1 << Busted, "a star");
    g_want[Busted]++, g_drawn = 0, run(3.4), check(g_played == 3 && !g_drawn, "busted has the song too"), run(0.3), check(g_drawn > 0, "and the arrow");
    stars = 0, run(20);
    dead = true, g_faded = -1, run(1), g_want[Wasted]++, run(1), g_drawn = 0, run(1, false), check(!g_drawn && !g_hide && g_faded == 7, "switched off");
    printf("%d failed\n", fake::bad);
    return fake::bad != 0;
}
