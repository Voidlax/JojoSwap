#include "fake.h"
#include "sound.h"
#include "subs.h"
#include "voice.h"
#include <algorithm>
using fake::check;
using namespace voice;
namespace { float g_left = 0, g_long = 0; int g_played = 0, g_faded = 0; }
namespace sound { int play(const std::wstring&, V3, float) { return g_left = g_long, ++g_played; } void move(int, V3) {} float left(int) { return g_left; } void fade(int, double) { g_faded++; } }
namespace { std::vector<Entity> g_world; }
extern "C" int worldGetAll(int, Entity* out, int) { int n = 0; for (const Entity& e : g_world) out[n++] = e; return n; }
namespace { int g_subs = 5, g_cleared = 0; std::string g_text; }
namespace { bool g_up = false; int g_shown = 0; }
namespace subs { void show(int, const std::string&, const std::string& text, uint32_t, double) { g_text = text, g_up = true, g_shown++; } void drop(int slot) { if (!slot && g_up) g_up = false, g_cleared++; } }
extern "C" int hudSubtitleCount() { return g_subs; }

struct Man {
    Mouth m;
    Now n;
    double t = 1000;
    float left = 0;
    bool stop = false, lines = true;
    int said[kKinds + 1] = {};
    Man() { n.health = 200; }
    Kind step(double dt = 0.1) { t += dt; const Kind k = m.step(n, left, t, lines, 90, &stop); said[k]++; return k; }
    void run(double s) { for (double e = t + s; t < e;) step(); }
    int all() const { int c = 0; for (int i = 0; i < kKinds; i++) c += said[i]; return c; }
};

int main() {
    const auto punch = [](Man& a, double s, double every) { double next = a.t; for (const double e = a.t + s; a.t < e;) { a.n.punches = true, a.n.swing = a.t >= next; if (a.n.swing) next += every; if (a.step(0.05) != kKinds) a.left = 2; else a.left = std::max(a.left - 0.05f, 0.0f); } a.n.punches = a.n.swing = false; };
    { Man a; a.run(3600); check(a.all() == 0, "nothing happens, nothing is said"); }
    { Man a; a.n.pal = true; a.run(200); check(a.all() == 0, "quiet at first"); a.run(3400); check(a.said[Calm] >= 8 && a.said[Calm] <= 16 && a.all() == a.said[Calm], "with the other one there a word now and then"); }
    { Man a, b; a.n.pal = b.n.pal = true; for (int i = 0; i < 36000; i++) { a.n.other = b.left > 0, a.left = std::max(0.0f, a.left - 0.1f); if (a.step() != kKinds) a.left = 4; b.n.other = a.left > 0, b.left = std::max(0.0f, b.left - 0.1f); if (b.step() != kKinds) b.left = 4; }
      check(a.all() + b.all() >= 6 && a.all() + b.all() <= 18, "two of them don't say twice as much"); }
    { Man a; a.n.pal = a.n.home = true; a.run(3600); check(a.all() >= 3 && a.all() <= 8, "less of it at home"); }
    { Man a; a.step(); a.n.car = true; a.run(1); a.n.talk = true; a.run(8); a.n.talk = false; a.run(12); check(a.all() == 0, "what was meant for before a conversation is not said after it"); }
    { Man a; a.n.says = true, a.n.hot = a.n.melee = a.n.jumps = true; a.run(300); a.n.health = 100; a.run(5); check(a.all() == 0, "never over himself, not even in a fight"); }
    { Man a; a.n.pal = true; while (a.step() != Calm) {} a.left = 5; a.step(); check(!a.stop, "lets himself finish"); a.n.talk = true; a.step(); check(a.stop, "stops when somebody starts to talk"); }
    { Man a; a.step(), a.n.talk = true, a.n.health = 150; check(a.step() == Hurt, "pain is short, a conversation goes on under it"); a.left = 1, a.step(); check(!a.stop, "and isn't cut off"); }
    { Man a; a.n.crowd = a.n.pal = true; a.run(1400); check(a.all() == 0, "not when somebody next to him speaks"); }
    { Man a; a.n.busy = a.n.pal = true; a.run(1400); check(a.all() == 0, "not at the wardrobe"); }
    { Man a; a.step(); a.n.wanted = true; a.run(10); check(a.all() == 0, "a star is nothing"); a.run(80); check(a.said[Chase] == 1 && a.all() == 1, "but they keep coming"); a.n.wanted = false; a.run(4); check(a.said[Away] == 1, "and gone again"); }
    { Man a; a.run(100); a.n.bump = true; a.step(); a.n.bump = false; a.run(3); const int one = a.said[Crash]; for (int i = 0; i < 6; i++) a.run(10), a.n.bump = true, a.step(), a.n.bump = false; a.run(3); check(a.said[Crash] <= 1 && one <= 1, "into a wall, and into the next, he says nothing"); }
    { int go = 0, crash = 0, fall = 0; for (int i = 0; i < 40; i++) { Man a; a.t += i * 7; a.run(120); a.n.car = true; a.run(5); go += a.said[Go]; a.run(5); a.n.bump = true; a.step(); a.n.bump = false; a.run(5); crash += a.said[Crash]; a.n.car = false; a.run(20); a.n.fell = true; a.step(); a.n.fell = false; a.run(5); fall += a.said[Fall]; }
      check(go > 18 && go < 40 && crash > 20 && crash < 40 && fall > 20 && fall < 40, "off he drives, crashes and falls, most of the time with a word: " + std::to_string(go) + " " + std::to_string(crash) + " " + std::to_string(fall)); }
    { int on = 0, off = 0; for (int i = 0; i < 40; i++) { Man a; a.t += i * 7; a.step(); for (int k = 0; k < 5; k++) { a.n.slow = true; a.run(k * .7 + .1); a.n.slow = false; a.run(1); } on += a.said[Time], off += a.said[Resume]; } check(on == 200 && off == 200, "a word every time it stops and every time it moves: " + std::to_string(on) + " " + std::to_string(off)); }
    { Man a; a.step(); a.n.slow = true; a.step(); a.left = 2; a.n.slow = false; a.run(1); check(!a.said[Resume], "a short one, he finishes"); a.left = 0; check(a.step() == Resume, "and then it moves"); }
    { Man a; a.step(); a.n.slow = true; a.step(); a.left = 9; a.run(1); check(!a.stop && !a.said[Resume], "a speech goes on for as long as it is stopped"); a.n.slow = false; check(a.step() == Resume && a.stop, "and not a moment longer"); a.left = 1; a.run(3); check(a.said[Resume] == 1 && !a.stop, "once"); }
    { Man a; a.step(); a.n.slow = true; a.step(); a.left = 2; a.n.slow = false; a.step(); a.n.slow = true; check(a.step() == Time, "off and on again"); a.left = 0; a.run(3); check(!a.said[Resume], "it hasn't moved yet"); }
    { Man a; a.step(); a.n.slow = true; a.run(3); a.n.talk = a.n.crowd = true; a.n.slow = false; a.run(1); check(a.said[Resume] == 1, "whoever is talking"); }
    { Man a; a.step(); a.n.slow = true; a.run(3); punch(a, 3, 0.3); a.left = 1; a.n.slow = false; check(a.step() == Resume, "over a grunt too"); }
    { Man a; a.step(); a.n.sneaks = a.n.pal = a.n.aims = true; a.run(900); a.n.melee = true; a.run(3); a.n.downs++, a.n.hits++; a.n.melee = false; a.run(8); check(a.all() == a.said[Hit], "not a word while he sneaks"); a.n.slow = true; check(a.step() == Time, "but time still stops"); }
    { Man a; a.step(); a.n.hot = true, a.n.foes = 1; a.run(60); const int first = a.all(); a.run(60); a.run(60); const int later = a.all() - first; a.run(0); check(later < first * 2, "less of it in a long one: " + std::to_string(first) + " " + std::to_string(later)); }
    { Man a; a.step(); a.n.read = a.n.talk = a.n.other = a.n.crowd = a.n.says = a.n.hot = a.n.busy = a.n.hidden = true; a.run(20); const int had = a.all(); a.n.slow = true; check(a.step() == Time && !had, "whoever else is talking");
      a.left = 3; for (int i = 0; i < 20; i++) { a.n.health -= 5, a.n.swing = true; check(a.step() == kKinds && !a.stop, "all of it, hurt or not"); } a.n.own = true; a.step(); check(a.stop && !a.m.stopping(), "until it's his turn in a conversation"); }
    { Man a; a.step(); a.n.own = a.n.says = a.n.talk = a.n.slow = true; a.run(1); check(a.all() == 0, "not in the middle of his own words"); a.n.own = a.n.says = false; check(a.step() == Time, "right after them"); }
    { Man a; a.step(); a.n.own = a.n.says = a.n.talk = a.n.slow = true; a.run(5); a.n = {}, a.n.health = 200, a.n.slow = true; a.run(3); check(a.said[Time] == 0, "but not seconds late"); }
    { Man a; a.step(); punch(a, 4, 0.3); check(a.m.rushing(), "at it"); a.left = 2, a.n.slow = true; check(a.step() == Time && !a.m.rushing(), "time stops in the middle of an ORA ORA"); }
    { Man a; a.lines = false; a.step(); a.n.slow = true; a.run(3); check(a.all() == 0, "not with grunts only"); }
    { Man a; a.step(); a.n.slow = true; a.step(); a.m.rest(a.t); a.n.slow = false; a.run(3); check(a.said[Resume] == 0, "nothing of it after a scene"); }
    { Man a; a.n.slow = true; a.run(5); a.n.slow = false; a.run(5); check(a.all() == 0, "nor if it was stopped when he came"); }
    { Man a; a.step(); a.n.hot = true; a.run(4); a.n.share = 0.2f; a.run(1.5); check(a.said[Edge] == 1, "badly hurt"); a.n.pal = true, a.n.palhurt = true; a.run(1.5); check(a.said[PalHurt] == 1, "the other one is"); }
    { Man a; a.n.still = true; a.run(600); check(a.said[Wait] == 1 && a.all() == 1, "waits a long time"); }
    { Man a; a.n.car = true; a.run(200); check(a.all() == 0, "drives"); a.run(600); check(a.said[Drive] == 1 && a.all() == 1, "and still drives"); }
    { Man a; a.run(100); a.n.pushed = true; a.run(0.5); a.n.pushed = false, a.n.crowd = true; a.run(3); check(a.all() == 0, "lets the one he ran into have his say"); }
    { int n = 0; for (int i = 0; i < 40; i++) { Man a; a.t += i * 3; a.run(100); a.n.pushed = true; a.step(); a.n.pushed = false, a.n.crowd = true; a.run(3); a.n.crowd = false; a.run(3); n += a.said[Pushed]; } check(n > 20 && n < 40, "then he has his"); }
    { Man a; a.n.pal = true; a.run(5); a.n.pal = false; a.run(100); a.n.pal = true; a.run(5); check(a.all() == 0, "gone for a moment"); a.n.pal = false; a.run(300); a.n.pal = true; a.run(5); check(a.said[Hello] == 1 && a.all() == 1, "meets the other one again"); }
    { Man a; a.run(100); a.n.dressed = true; a.step(); a.n.dressed = false; a.run(5); check(a.said[Clothes] <= 1 && a.all() == a.said[Clothes], "new clothes"); }
    { int n = 0; for (int i = 0; i < 40; i++) { Man a; a.t += i * 3; a.run(50); a.n.calls = a.n.talk = true; a.run(i < 20 ? 40 : 8); a.n.calls = a.n.talk = false; a.run(10); n += a.said[Phone]; check(i < 20 || !a.all(), "a short call is nothing"); } check(n > 3 && n < 17, "after a long call sometimes"); }
    { Man a; a.n.aims = true; a.run(0.8); check(a.all() == 0, "a look"); a.n.aims = false; a.run(30); a.n.aims = true; a.run(3); check(a.said[Aim] == 1, "holds a gun at someone"); a.run(60); check(a.all() == 1, "and says it once"); }
    { Man a; a.run(60); a.n.car = a.n.pavement = true; a.run(3); check(a.said[Pavement] == 1, "the sidewalk is wide enough"); }
    {
        std::vector<Line> all(5);
        check(read("line_000.wav\tcalm:pal\tHey.\r", &all[0]) && all[0].text == "Hey." && all[0].file == L"line_000.wav" && all[0].pal, "reads a line");
        check(!read("line_000.wav\tpal\tHey.", &all[1]) && !read("line_000.wav", &all[1]), "one for no moment at all is none");
        read("b\twait:night go\tB", &all[1]), read("c\tdown win:pal\tC", &all[2]), read("d\tcalm:pal:dawn start\tD", &all[3]), read("e\ttime\tE", &all[4]);
        Now n;
        const auto text = [&](Kind k, double t = 1000, uint32_t dice = 0) { const Line* l = choose(all, k, n, t, dice); return l ? l->text : std::string(); };
        check(text(Wait).empty() && text(Go) == "B", "alone by day: nothing"); n.night = true; check(text(Wait) == "B", "by night"); n.night = false;
        check(text(Win).empty() && text(Down) == "C" && text(Last) == "C", "the same words, once to the other one and once to nobody");
        n.pal = true; check(text(Hard) == "C" && text(Calm, 1000, 1) == "Hey.", "to the other one"); n.dawn = true; check(text(Calm, 1000, 1) == "D", "before the sun comes up"); n.dawn = false;
        all[0].at = 900, all[0].said = 1; check(text(Calm).empty() && text(Wait).empty() && text(Calm, 2800) == "Hey.", "nothing twice till much later"); all[0].said = 3; check(text(Calm, 2800).empty() && text(Calm, 6400) == "Hey.", "and later still each time");
        check(text(Shot) == "D" && text(Gang) == "D" && text(Praise).empty() && text(Chase).empty() && text(Flee).empty(), "nothing that doesn't fit");
        all[4].at = 990, all[4].said = 3; check(text(Time) == "E", "but time may stop often");
        { std::vector<Line> w(6); read("a\ttime\tStar Platinum, The World!", &w[0]), read("b\ttime\tI stopped time...", &w[1]), read("c\ttime\tI stopped time...", &w[2]), read("d\ttime\tFive seconds.", &w[3]), read("e\ttime:foe\tHow does it feel?", &w[4]), read("f\tresume\tAnd time moves again...", &w[5]);
          int c[5] = {}, twice = 0, foe = 0; std::string was; const auto go = [&](int from) { for (int i = from; i < from + 400; i++) { Line* l = choose(w, Time, n, 1000 + i * 9, (1000 + i * 9) * 1000 * 2654435761u >> 13); c[l - &w[0]]++, twice += l->key == was, was = l->key, spoken(w, *l, 1000 + i * 9); } };
          go(0), foe = c[4]; check(c[0] > 140 && c[0] < 200 && c[1] + c[2] > 80 && c[3] > 80 && !twice, "THE WORLD most often, the others in turn, never twice in a row: " + std::to_string(c[0]) + " " + std::to_string(c[1] + c[2]) + " " + std::to_string(c[3]) + " " + std::to_string(twice));
          n.hot = true, go(400), n.hot = false; check(!foe && c[4] > 50, "some only to somebody: " + std::to_string(foe) + " " + std::to_string(c[4]));
          bool one = true; for (int i = 0; i < 9; i++) { Line* l = choose(w, Resume, n, 9000 + i * 9, i); one &= l == &w[5]; if (l) spoken(w, *l, 9000 + i * 9); } check(one, "the only one there is, every time"); }
        std::vector<Line> y(5);
        read("a\taway yare\tYare yare.", &y[0]), read("b\taway yare\tYare yare.", &y[1]), read("c\taway yare\tWhat a pain.", &y[2]), read("d\taway\tNot bad.", &y[3]), read("e\tcrash yare\tHere we go.", &y[4]);
        int d = 0; for (uint32_t i = 0; i < 300; i++) d += choose(y, Away, n, 1000, i)->text == "Not bad.";
        check(d == 100, "two takes of the same words are one line");
        { Line p, q; read("a\tcrash\tTch...", &p), read("b\tcrash\tTch!", &q); check(p.key == q.key && !p.key.empty(), "nor does a dot make another line"); }
        spoken(y, y[0], 1000); check(y[1].said == 1 && y[1].at == 1000 && y[2].said == 0, "and count as one");
        check(choose(y, Away, n, 1010, 0)->text == "Not bad." && choose(y, Away, n, 1010, 1)->text == "Not bad." && !choose(y, Crash, n, 1010, 0) && choose(y, Crash, n, 2300, 0), "one yare yare every twenty minutes");
    }
    { int loud = 0, terse = 0; for (int q = 0; q < 2; q++) for (int i = 0; i < 60; i++) { Man a; a.t += i * 7; a.n.terse = q; a.run(60); a.n.boom = true; a.step(); a.n.boom = false; a.run(4); (q ? terse : loud) += a.said[Boom]; } check(loud == 60 && terse > 3 && terse < 30, "one of them shrugs at an explosion"); }
    { Man a; a.n.terse = true; a.run(60); a.n.drunk = true; a.run(5); check(a.all() == 0, "and never sings when drunk"); }
    const auto fight = [](Man& a, double s, int foes = 1) { a.n.hot = true, a.n.foes = foes; a.run(s); a.n.downs++, a.n.hits++, a.n.hot = false, a.n.foes = 0; a.run(5); };
    { Man a; a.n.hot = true, a.n.foes = 1; a.step(); a.run(2); check(a.said[Start] == 1 && a.all() == 1, "a line at the start of a fight"); a.n.shoots = true; a.run(120);
      check(a.said[Fight] + a.said[Strike] >= 4 && a.said[Strike] >= 1 && a.said[Fight] + a.said[Strike] + a.said[Long] <= 14, "more in it: " + std::to_string(a.said[Fight]) + " " + std::to_string(a.said[Strike]) + " " + std::to_string(a.said[Long]));
      a.n.downs++, a.n.hits++, a.n.hot = false; a.run(4); check(a.said[Hard] == 1 && a.said[Start] == 1, "and one at the end");
      const int had = a.all(); a.run(10); check(a.all() == had, "then a pause"); a.n.hot = true; a.run(3); check(a.said[Start] == 1, "the same fight again has no second start"); }
    { Man a; a.n.hot = true; a.run(20); a.n.hot = false; a.run(10); check(a.said[Win] + a.said[Easy] + a.said[Hard] + a.said[Spared] == 0, "nothing won when they just lose him"); }
    { Man a; a.n.hot = true; a.run(8); a.n.hits++, a.n.hot = false; a.run(10); check(a.said[Spared] == 1, "beaten, not killed"); }
    { Man a; a.step(); fight(a, 10); fight(a, 10); check(a.said[Easy] == 1 && a.said[Win] == 1, "easy ones"); a.n.share = 0.5f; a.run(5); a.n.hot = true; a.run(5); a.n.share = 0.3f; fight(a, 10); check(a.said[Hard] == 1, "and hard ones"); }
    { Man a; a.step(); a.n.hot = true, a.n.foes = 5; a.run(2); check(a.said[Gang] == 1 && a.said[Start] == 0, "five of them"); a.run(20); a.n.downs = 4, a.n.foes = 1; a.run(2); check(a.said[Down] == 0 && a.said[Last] <= 1, "one is left"); }
    { Man a; a.run(20); a.n.hot = true, a.n.health = 180; a.step(); a.left = 0; a.run(2); check(a.said[Shot] == 1, "shot at out of nowhere"); }
    { int down = 0, flee = 0; for (int i = 0; i < 40; i++) { Man a; a.t += i * 3; a.step(); a.n.hot = true, a.n.foes = 4; a.run(16.5); const int had = a.all(); a.n.downs++, a.n.foes--; a.run(3.5); down += a.said[Down]; (void)had; a.run(13); a.n.flees++; a.run(4); flee += a.said[Flee]; } check(down > 8 && down < 36 && flee > 8 && flee < 36, "one goes down, one runs: " + std::to_string(down) + " " + std::to_string(flee)); }
    { Man a; a.step(); a.n.hot = a.n.wanted = true, a.n.foes = 3; a.run(20); a.n.downs++, a.n.hits++; a.n.hot = false, a.n.foes = 0; a.run(30); check(a.said[Win] + a.said[Easy] + a.said[Start] + a.said[Gang] == 0, "not over while they look for him"); a.n.wanted = false; a.run(3); check(a.said[Away] == 1 && a.said[Win] + a.said[Easy] + a.said[Hard] == 0, "over when they stop"); }
    { Man a; a.step(); a.n.pal = a.n.hot = true; a.run(20); a.n.paldowns++, a.n.hot = false; a.run(5); check(a.said[Praise] == 1 && a.said[Win] + a.said[Easy] == 0, "the other one did it"); }
    { Man a; a.n.other = true; a.n.hot = true; a.run(60); check(a.all() == 0, "one of the two at a time"); }
    { Man a; a.lines = false; a.n.melee = true; a.run(30); a.n.melee = false; a.run(300); check(a.said[Hit] > 5 && a.all() == a.said[Hit], "barks: grunts only"); }
    { Man a; a.step(); a.n.jumps = true; check(a.step(3) == Move && a.step() == kKinds, "a jump"); for (int i = 0; i < 100; i++) a.n.jumps = i % 10 == 0, a.step(); check(a.said[Move] == 2, "not every one of them"); }
    { Man a; a.step(); a.n.dead = true, a.n.health = 0; check(a.step() == Dead && a.step() == kKinds, "dies once"); a.n = {}, a.n.health = 200; a.run(3); check(a.all() == 1, "gets up"); a.n.back = true; a.step(); a.n.back = false; a.run(8); check(a.said[Back] == 1, "and has something to say about it"); }
    { Man a; a.step(); a.m.rest(a.t); a.n.health = 90; check(a.step() == kKinds, "what a scene does to him doesn't hurt"); a.run(18); check(a.all() == 0, "nor does he comment on it"); }

    { Man a; a.step(); punch(a, 2.5, 0.35); check(a.all() == 0, "a few punches are a few punches"); a.run(3); punch(a, 7, 0.35); check(a.said[Rush] == 2 && a.all() == 2, "ORA ORA ORA when he keeps at it");
      a.run(0.6); check(a.m.rushing() && !a.stop, "a breath"); a.left = 3; a.run(2); check(a.m.rushing() && !a.stop, "says all of it when he stops"); a.left = 0; a.step(); check(!a.m.rushing() && !a.stop && !a.m.line(), "and then silence"); const int had = a.all(); a.run(10); check(a.all() == had, "nothing after it"); punch(a, 9, 0.3); check(a.all() == had, "nor right again"); a.run(60); punch(a, 30, 0.3); check(a.said[Rush] == had + 3 && !a.m.rushing(), "later again, three and enough"); }
    { Man a; a.step(); punch(a, 12, 1.3); check(a.all() == 0, "not for slow ones"); a.lines = false; punch(a, 5, 0.3); check(a.said[Rush] == 0, "nor with grunts only"); }
    { Man a; a.step(); for (int i = 0; i < 20; i++) a.n.swing = i & 1, a.step(); check(a.all() == 0, "nor for the button alone"); }
    { Man a; a.step(); punch(a, 5, 0.3); check(a.m.rushing(), "at it"); a.n.talk = true; a.step(0.05); check(a.stop && !a.m.rushing(), "till somebody speaks"); punch(a, 4, 0.3); check(a.said[Rush] <= 3 && !a.m.rushing(), "and not over them"); a.n.talk = false; const int had = a.said[Rush]; punch(a, 20, 0.3); check(a.said[Rush] == had, "doesn't start over after it"); }
    { Man a; a.step(); punch(a, 4, 0.3); check(a.m.rushing(), "at it"); const int had = a.all(); a.left = 5, a.n.read = a.n.says = true; for (int i = 0; i < 20; i++) { a.step(); check(!a.stop, "whoever gets hit can scream"); } check(a.m.rushing() && a.all() == had, "still at it"); }
    { Man a; a.n.pal = true; while (a.step() != Calm) {} a.left = 5; a.n.read = true; a.step(); check(!a.stop && a.m.line(), "a passer-by doesn't shut him up"); }
    { Man a; a.n.read = a.n.pal = true; a.run(900); check(a.all() == 0, "but he waits for them"); }
    { Man a; a.step(); punch(a, 3, 0.3); a.n.punches = true, a.n.swing = true, a.n.health = 150, a.left = 1; check(a.step(0.05) == kKinds, "a blow doesn't stop him"); }
    { Man a; a.n.hidden = a.n.still = true; a.run(900); check(a.all() == 0, "nothing while its subtitle can't be seen"); }
    check(name("4jtr01") == "Jotaro" && name("3jtr01") == "Jotaro" && name("1dio01") == "Dio" && name("bdio01") == "DIO" && name("3dio01") == "DIO", "whose words they are");

    // with the game: a scene gives him his own voice back, all of it
    const uint64_t kPain = 0x6BF04F17565BE3E1ull, kSpeak = 0xAADF1C2C629B28BFull, kCut = 0x90F124F047413F35ull;
    int pain = 0;
    fake::natives[kPain] = [&](const fake::Args& a) { return pain = a.num(2), fake::Ret{}; };
    Settings set;
    Ped me{};
    memset(&me, 1, sizeof me);
    around(me, false, false, 10), step(0, me, "3jtr01", set, 10);
    check(pain == 1, "his own grunts are off");
    around(me, true, false, 11), step(0, me, "3jtr01", set, 11);
    check(pain == 0, "but not in a scene");
    // he speaks in a mission's gunfight
    fake::natives[0xA05C61368D6F8DCAull] = [](const fake::Args&) { return fake::Ret{1}; };
    fake::natives[0x66F840526F8D374Bull] = fake::natives[0x72FB8748ABF848D7ull] = fake::natives[0xA05C61368D6F8DCAull];
    fake::natives[0x0FE6A1905D353621ull] = fake::natives[0xA05C61368D6F8DCAull];
    for (double t = 40; t < 100; t += 0.1) around(me, false, false, t), step(0, me, "3jtr01", set, t);
    check(!fake::calls[kCut] && !fake::calls[kSpeak], "nothing of a conversation is ever cut");
    fake::natives[0x0FE6A1905D353621ull] = [](const fake::Args&) { return fake::Ret{0}; };
    for (double t = 100; t < 110; t += 0.1) around(me, false, false, t), step(0, me, "3jtr01", set, t);
    check(!fake::calls[kCut], "nor right after one");
    // a line with its subtitle, gone when a scene starts or when the game shows one of its own
    const uint64_t kCombat = [&] { fake::id = 0; Entity e{}; (void)PED::COUNT_PEDS_IN_COMBAT_WITH_TARGET(e, 0); return fake::id; }();
    wchar_t path[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, path, MAX_PATH);
    const std::wstring dir = std::wstring(path).substr(0, std::wstring(path).find_last_of(L'\\')) + L"\\JojoSwap";
    CreateDirectoryW(dir.c_str(), nullptr), CreateDirectoryW((dir + L"\\test").c_str(), nullptr), CreateDirectoryW((dir + L"\\gang").c_str(), nullptr), CreateDirectoryW((dir + L"\\stop").c_str(), nullptr);
    if (FILE* f = _wfopen((dir + L"\\test\\lines.txt").c_str(), L"wb")) fputs("line_000.wav\tstart\tYare yare.\nline_001.wav\tstart\tOut of my way.\n", f), fclose(f);
    install(nullptr);
    check(clips("test") == 2, "finds the lines");
    leave(0), fake::natives.clear();
    double t = 200;
    const auto play = [&](double s, bool story = false) { for (const double e = t + s; t < e; t += 0.1) around(me, story, false, t), step(0, me, "test", set, t); };
    play(1), fake::natives[kCombat] = [](const fake::Args&) { return fake::Ret{1}; };
    play(0.5), check(g_text.empty(), "not yet");
    g_long = 3, play(0.5), check((g_text == "Yare yare." || g_text == "Out of my way.") && g_shown == 1, "his line and what it says");
    play(0.5), check(!g_cleared, "his own subtitle doesn't stop him"); g_subs++, play(0.3), check(!g_cleared, "nor does a passer-by's");
    fake::natives[0x0FE6A1905D353621] = [](const fake::Args&) { return fake::Ret{1}; }, play(0.3), check(g_cleared == 1, "a conversation does"), fake::natives.erase(0x0FE6A1905D353621);
    // focus is in one of two slots
    {
        const auto was = fake::natives;
        const int shown = g_shown, cleared = g_cleared;
        const uint64_t focus = [&] { fake::id = 0; (void)PLAYER::IS_SPECIAL_ABILITY_ACTIVE(Entity{}, 0); return fake::id; }();
        if (FILE* f = _wfopen((dir + L"\\stop\\lines.txt").c_str(), L"wb")) fputs("a\ttime\tThe World!\n", f), fclose(f);
        for (int slot = 0; slot < 2; slot++) {
            leave(0), fake::natives.clear(), g_text.clear(), g_long = 2, g_left = 0;
            const auto stop = [&](double s) { for (const double e = t + s; t < e; t += 0.1) around(me, false, false, t), step(0, me, "stop", set, t); };
            stop(1), fake::natives[focus] = [slot](const fake::Args& a) { return fake::Ret{a.num(2) == slot}; };
            check(g_text.empty(), "time goes on"), stop(0.3), check(g_text == "The World!", "and stops, slot " + std::to_string(slot));
        }
        leave(0), g_text.clear(), g_long = g_left = 0, fake::natives = was, g_shown = shown, g_cleared = cleared;
    }
    // in the middle of a fight he talks to somebody who has nothing to do with it
    {
        const auto was = fake::natives;
        const uint64_t loud = [&] { fake::id = 0; Entity e{}; (void)AUDIO::IS_ANY_SPEECH_PLAYING(e); return fake::id; }(), mine = [&] { fake::id = 0; Entity e{}; (void)AUDIO::IS_AMBIENT_SPEECH_PLAYING(e); return fake::id; }();
        play(25), fake::natives[loud] = fake::natives[mine] = [](const fake::Args&) { return fake::Ret{1}; };
        fake::calls[kCut] = 0, play(1);
        check(fake::calls[kCut] > 0, "the old voice stays out of a fight");
        fake::natives[0x3CD0DB1EC11E0857] = [](const fake::Args& a) { *reinterpret_cast<Entity*>(a.a[1]) = {77, 1}; return fake::Ret{1}; };
        const uint64_t is = [&] { fake::id = 0; Entity e{}; (void)ENTITY::DOES_ENTITY_EXIST(e); return fake::id; }();
        fake::natives[is] = [](const fake::Args&) { return fake::Ret{1}; };
        fake::natives.erase(loud), play(25), fake::natives[loud] = fake::natives[mine];
        fake::calls[kCut] = 0, play(1), check(!fake::calls[kCut], "but not out of a talk");
        fake::natives = was;
    }
    fake::natives.erase(kCombat), g_long = g_left = 0, play(60), g_long = 3, fake::natives[kCombat] = [](const fake::Args&) { return fake::Ret{1}; };
    play(1.2), check(g_shown == 2, "the next fight"); play(0.2, true), check(g_cleared == 2, "nothing of his in a scene");
    set.subtitles = false, leave(0), fake::natives.erase(kCombat), g_long = g_left = 0, play(1900), fake::natives[kCombat] = [](const fake::Args&) { return fake::Ret{1}; };
    const int before = g_shown, had = said(0); play(2), check(g_shown == before && said(0) > had, "off: only the voice");
    // three of them come for him, he gets two, the last one runs
    if (FILE* f = _wfopen((dir + L"\\gang\\lines.txt").c_str(), L"wb")) fputs("a\tgang\tGang.\nb\tdown\tDown.\nc\tlast\tLast.\nd\tflee\tFlee.\ne\twin easy\tWin.\nf\tback\tBack.\ng\tclothes\tClothes.\n", f), fclose(f);
    fake::natives.clear(), leave(0), g_text.clear(), set.subtitles = true, set.remarks = 240, g_long = g_left = 0;
    const auto of = [](auto call) { fake::id = 0; call(); return fake::id; };
    Entity e{};
    std::map<uint64_t, bool> dead, runs, hit;
    bool gone = false;
    const auto on = [&](std::map<uint64_t, bool>& m, int at) { return [&m, at](const fake::Args& a) { const auto i = m.find(a.entity(at).a); return fake::Ret{i != m.end() && i->second}; }; };
    fake::natives[of([&] { (void)ENTITY::IS_ENTITY_DEAD(e); })] = on(dead, 0);
    fake::natives[of([&] { (void)PED::IS_PED_FLEEING(e); })] = on(runs, 0);
    fake::natives[of([&] { (void)ENTITY::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(e, e, TRUE, FALSE); })] = on(hit, 0);
    fake::natives[of([&] { (void)PED::IS_PED_IN_COMBAT(e, e); })] = [&](const fake::Args& a) { return fake::Ret{!gone && a.entity(0).a < 10 && !dead[a.entity(0).a]}; };
    fake::natives[kCombat] = [&](const fake::Args&) { int n = 0; for (const Entity& w : g_world) n += !gone && !dead[w.a]; return fake::Ret{n}; };
    fake::natives[of([&] { (void)ENTITY::GET_ENTITY_HEALTH(e); })] = [](const fake::Args&) { return fake::Ret{100}; };
    std::vector<std::string> heard;
    const auto live = [&](double s, bool menu = false, const char* who = "gang") { for (const double end = t + s; t < end; t += 0.1) { around(me, false, menu, t), step(0, me, who, set, t); if (!g_text.empty()) heard.push_back(g_text), g_text.clear(); } };
    const auto has = [&](const char* w) { return std::find(heard.begin(), heard.end(), w) != heard.end(); };
    live(60), check(heard.empty(), "nobody there");
    g_world = {{1, 1}, {2, 2}, {3, 3}, {40, 40}}, dead[40] = true, live(2), check(heard.size() == 1 && has("Gang."), "three of them");
    live(18), hit[1] = dead[1] = true, live(4), hit[2] = dead[2] = true, live(4), check(heard.size() >= 2 && (has("Down.") || has("Last.")), "two are down");
    const size_t before_run = heard.size(); (void)before_run;
    live(20), gone = runs[3] = true, live(6), check(has("Win.") && heard.back() == "Win.", "and that was it");
    g_world.clear(), dead[me.a] = true, live(5), dead[me.a] = false, live(3), check(heard.back() == "Win.", "dead"), live(4), check(heard.back() == "Back.", "and back");
    bool said_it = false;
    for (int i = 0; i < 6 && !said_it; i++) live(1000), live(2, true, i & 1 ? "gang" : "test"), live(2, true), live(5), said_it = has("Clothes.");
    check(said_it, "new clothes, when the menu is shut");
    printf("%d failed\n", fake::bad);
    return fake::bad != 0;
}
