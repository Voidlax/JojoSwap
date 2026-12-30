#include "fake.h"
#include "subs.h"
#include <cmath>
#include <cstring>
using fake::check;
namespace {
struct Piece { std::string text; float x, y; uint32_t rgba; };
std::vector<Piece> g_drawn;
std::vector<VhTextStyle> g_styles;
struct Slot { uint64_t text = 0; uint32_t age = 0, id = 0; int32_t ms = 0; uint32_t pad = 0; };
alignas(64) char g_texts[3][256];
struct { char pad[0x30]; Slot slots[3]; } g_data;
void theirs(int i, uint32_t id, const char* s, int ms) { strcpy_s(g_texts[i], s), g_data.slots[i] = {reinterpret_cast<uint64_t>(g_texts[i]), 0, id, ms, 0}; }
}
extern "C" BOOL memRead(const void* at, void* out, size_t n) {
    if (reinterpret_cast<uintptr_t>(at) == reinterpret_cast<uintptr_t>(fake::game) + 0xab83dc8) { const void* p = &g_data; memcpy(out, &p, n); return TRUE; }
    memcpy(out, at, n);
    return TRUE;
}
extern "C" int createFont(const char*, int, BOOL) { return 64; }
extern "C" float getTextWidthFont(const char* s, float, int) { return strlen(s) * 0.0057f; }
extern "C" int textStyleCreate(const VhTextStyle* s) { return g_styles.push_back(*s), static_cast<int>(g_styles.size()) - 1; }
extern "C" void drawTextStyled(const char* s, float x, float y, float, float, int style) { g_drawn.push_back({s, x, y, g_styles[style].rgba}); }

int main() {
    subs::install(nullptr);
    subs::draw(1), check(g_drawn.empty(), "nothing to say");
    subs::show(0, "Jotaro", "Good grief.", 0xFF74A6, 2);
    subs::draw(10);
    check(g_drawn.size() == 2 && g_drawn[0].text == "Jotaro: " && g_drawn[0].rgba == 0xFF74A6FF && g_drawn[1].text == "Good grief." && g_drawn[1].rgba == 0xF9F9F9FF, "his name in its colour, the rest white");
    check(std::abs((g_drawn[0].x + g_drawn[1].x + 11 * 0.0057f) / 2 - 0.5f) < 1e-4f && std::abs(g_drawn[1].x - g_drawn[0].x - 8 * 0.0057f) < 1e-4f, "in the middle");
    const float bottom = g_drawn[0].y;
    g_drawn.clear(), subs::draw(11.9), check(g_drawn.size() == 2, "still there"), subs::drop(1), subs::draw(11.95), check(g_drawn.size() == 4, "the other one can't take it away");
    g_drawn.clear(), subs::draw(12.1), subs::draw(12.2), check(g_drawn.empty(), "gone");
    subs::show(1, "DIO", "There's only one reason you lost, one simple answer to it all, and that is that you pissed me off.", 0xFF74A6, 5), subs::draw(20);
    check(g_drawn.size() == 3 && g_drawn[2].y == bottom && g_drawn[0].y == g_drawn[1].y && g_drawn[1].y < bottom, "two lines, the last one where a single one is");
    g_drawn.clear(), subs::drop(1), subs::draw(20.1), check(g_drawn.empty(), "cut off");
    {
        const auto row = [&](float y) { return static_cast<int>(std::lround((bottom - y) * 1080 / 35)); };
        g_drawn.clear(), subs::show(0, "Jotaro", "ORA ORA ORA!", 0xFF74A6, 6), subs::draw(30), check(row(g_drawn[0].y) == 0, "on his own");
        theirs(0, 7, "~HC_0xff00ff00~Tourist:~s~ Don't kill me.", 1500), g_drawn.clear(), subs::draw(30.1), check(row(g_drawn[0].y) == 1, "above the one the game has up");
        theirs(1, 8, "~HC_0xff00ff00~Tourists:~s~ God, do you seriously have nothing better to do? Just leave already!", 1500), g_drawn.clear(), subs::draw(30.2), check(row(g_drawn[0].y) == 3, "two more rows of theirs");
        subs::show(1, "DIO", "MUDA MUDA!", 0xFF74A6, 6), g_drawn.clear(), subs::draw(30.3), check(g_drawn.size() == 4 && row(g_drawn[0].y) == 4 && row(g_drawn[2].y) == 3, "the two of them stack too");
        g_data.slots[0] = g_data.slots[1] = {}, g_drawn.clear(), subs::draw(30.4), check(row(g_drawn[2].y) == 3, "waits a moment");
        g_drawn.clear(), subs::draw(31), check(row(g_drawn[0].y) == 1 && row(g_drawn[2].y) == 0, "and comes down");
        theirs(2, 9, "Hey.", 100), subs::draw(31.1), g_drawn.clear(), subs::draw(34), check(row(g_drawn[2].y) == 0, "one that never went away");
        g_data.slots[2] = {}, subs::drop(0), subs::drop(1);
    }
    const auto wide = [](const char* s) { return static_cast<float>(strlen(s)); };
    check(subs::wrap("A: ", "one two  three", 9, wide) == std::vector<std::string>{"one", "two three"}, "the name counts in the first line, two spaces are one");
    check(subs::wrap("", "Donaudampfschifffahrt", 5, wide).size() == 1 && subs::wrap("", "", 5, wide).size() == 1, "one long word");
    printf("%d failed\n", fake::bad);
    return fake::bad != 0;
}
