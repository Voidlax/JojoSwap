// To be continued, instead of Wasted, Busted and Failed.
#pragma once
#include <windows.h>

namespace tbc {

enum Word { Wasted, Busted, Failed, kWords };
struct Now { bool dead = false, caught = false, faded = false, paused = false; };

class End {
public:
    int hides(const Now& now, double t);  // a bit for each word the game shouldn't write
    // ASKED: how often the game wanted each word so far. how long the arrow has been up, -1 when it isn't
    double step(const Now& now, const int (&asked)[kWords], double t);
private:
    int m_had[kWords] = {};
    bool m_new = true;
    double m_from = -1, m_last = -99, m_dead = -99, m_caught = -99;
    Word m_word = kWords;
};

void install(HMODULE module);
bool ready();
void step(bool on, bool paused, double t);  // once a frame, draws it too

}  // namespace tbc
