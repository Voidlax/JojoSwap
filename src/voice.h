// Their own voices around what the game has them say: fights, pain, falls, a remark now and then. Never over a conversation.
#pragma once
#include <windows.h>
#include <cstdint>
#include <string>
#include <vector>
#include "main.h"
#include "settings.h"
#include "vec.h"

namespace voice {

// up to Shout grunts, by the name of the file. From Start on lines, by lines.txt
enum Kind { Hurt, Dead, Hit, Move, Shout,
            Start, Gang, Shot, Fight, Strike, Down, Last, Flee, Reach, Ouch, Edge, Long, Win, Easy, Hard, Spared,
            Aim, Chase, Away, Back, Busted, Healed, Go, Jack, Pavement, Crash, Fall, Pushed, Boom,
            Drive, Wait, Phone, Clothes, Drunk, Hello, Calm, Praise, PalHurt, Time, Resume, Rush, kKinds };

struct Now {                 // of one of them, this frame
    int health = 0;
    float share = 1;         // of the health there can be
    bool dead = false, melee = false, shoots = false, jumps = false;
    bool hot = false;        // somebody is after them
    bool wanted = false;
    bool says = false;       // the game has this one say something
    bool talk = false;       // a conversation is on, or a phone call
    bool own = false;        // and it's his turn in it
    bool read = false;       // somebody's subtitle came up, a passer-by's will do
    bool crowd = false;      // somebody close by is speaking
    bool busy = false;       // at a wardrobe, on the phone
    bool other = false;      // the other one of ours is in the middle of a line, or just was
    bool swing = false;      // throws a punch, one frame each
    bool punches = false;    // is at it
    bool home = false;       // inside somewhere, half as many of those
    bool sneaks = false;
    bool hidden = false;     // the idle camera, it takes the subtitles away
    bool pal = false;        // the other one is next to him
    bool palhurt = false;    // and doing badly
    bool car = false, still = false, slow = false, night = false, dawn = false;
    bool terse = false;      // not one to talk
    bool mine = true;        // in the same car only one of them has a word about it
    bool bump = false, fell = false, pavement = false, jacks = false, aims = false, pushed = false, boom = false, drunk = false;
    bool calls = false;      // talks on the phone
    bool dressed = false, back = false, busted = false;  // one frame: new clothes, alive again, out again
    int foes = 0;            // who is after them and still can
    float reach = 0;         // how far the nearest is
    int hits = 0, downs = 0, paldowns = 0, flees = 0;  // these only go up
};

// When and what. No sound in here.
class Mouth {
public:
    Mouth() { for (double& l : m_last) l = -1e6; }
    // the kind to play now, kKinds none. LEFT: seconds of the last one still to come. EVERY: seconds between remarks, 0 none.
    // STOP: end what is playing
    Kind step(const Now& now, float left, double t, bool lines, float every, bool* stop);
    void rest(double t);     // a scene of the story is on
    bool line() const { return m_line; }
    bool fighting() const { return m_fight; }
    bool rushing() const { return m_rush; }
    bool stopping() const { return m_time; }  // on the words he stops time with
    double quiet(double t) const { return t - m_talk; }  // since the last conversation
private:
    Kind say(Kind k, double t);
    void happens(Kind k, double t);  // maybe worth a word
    void see(const Now& now, bool hot, float every, double t);
    bool may(Kind k, const Now& now, float every, double t) const;
    double roll(double least, double most);
    int m_health = -1;
    uint32_t m_seed = 7;
    unsigned m_turn = 0;
    Kind m_plan = kKinds;
    double m_due = 0;
    Now m_was;
    bool m_dead = false, m_jumped = false, m_line = false, m_fight = false, m_open = false, m_new = true, m_stopped = false, m_rush = false, m_time = false;
    int m_swings = 0;
    double m_swing = -9;
    double m_hurt = -9, m_hit = -9, m_talk = -99, m_crowd = -99, m_from = 0, m_hot = -99, m_over = -99, m_next = 0, m_calm = 0, m_leapt = -9;
    double m_run = 0, m_free = -99, m_chase = 0, m_stood = 0, m_drove = 0, m_fired = -99, m_near = 0, m_aimed = 0, m_road = 0, m_with = 0, m_met = 0, m_call = 0, m_called = -99;
    double m_last[kKinds];
    float m_mark = 1, m_least = 1;   // how he was a moment ago, and the worst in this fight
    double m_marked = 0;
    int m_lost = 0, m_most = 0;
    Now m_first;                     // when the fight began
    bool m_shot = false, m_rang = false;
    double m_rushed = -99, m_stop = -99, m_moves = -99;
    int m_rounds = 0;
};

struct Line { std::wstring file; std::string text, key; uint64_t when = 0, pal = 0, night = 0, dawn = 0, foe = 0; double at = -1e9; int said = 0; bool yare = false; };
bool read(const std::string& row, Line* line);  // of lines.txt
std::string name(const std::string& who);  // for the subtitles
// one that fits, the least said ones first. nullptr: better nothing
Line* choose(std::vector<Line>& all, Kind k, const Now& now, double t, uint32_t dice);
void spoken(std::vector<Line>& all, const Line& l, double t);  // and every other take of the same words

void install(HMODULE module);
int clips(const std::string& who);   // how many there are
void around(const Ped& me, bool story, bool menu, double t);  // once a frame, before the two of them
void step(int slot, const Ped& ped, const char* who, const Settings& set, double t);  // slot 0 the player, 1 the other one
void leave(int slot);                // not one of ours any more: their own voice again
int said(int slot);                  // how many so far
std::string about(int slot);         // for the dev build

}  // namespace voice
