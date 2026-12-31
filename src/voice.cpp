#include "voice.h"
#include "natives.h"
#include "sound.h"
#include "subs.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string_view>
#include <vector>

namespace voice {
namespace {

constexpr const wchar_t* kGrunts[] = {L"hurt", L"dead", L"hit", L"move", L"shout"};
constexpr const char* kNames[] = {"hurt", "dead", "hit", "move", "shout",
                                  "start", "gang", "shot", "fight", "strike", "down", "last", "flee", "reach", "ouch", "edge", "long", "win", "easy", "hard", "spared",
                                  "aim", "chase", "away", "back", "busted", "healed", "go", "jack", "pavement", "crash", "fall", "pushed", "boom",
                                  "drive", "wait", "phone", "clothes", "drunk", "hello", "calm", "praise", "palhurt", "time", "resume", "rush"};
static_assert(sizeof kNames / sizeof *kNames == kKinds && kKinds <= 64);
// AGAIN: seconds till it is worth a word again. CHANCE that it is, TERSE for the one who does not talk much. WAIT before he says it, KEEP: how late it still fits.
// RANK 0 only when all is quiet, 1 with some room around it, 2 at once
struct Rule { double again, chance, terse, wait, keep; int rank; };
constexpr Rule kRules[] = {
    {}, {}, {}, {}, {},
    /* start */ {45, 1, .8, 0, 4, 2}, /* gang */ {45, 1, .9, 0, 4, 2}, /* shot */ {45, 1, .8, 0, 3, 2}, /* fight */ {}, /* strike */ {},
    /* down */ {15, .6, .35, .6, 3, 1}, /* last */ {60, .9, .7, .8, 4, 2}, /* flee */ {45, .7, .6, .5, 4, 1}, /* reach */ {90, .7, .5, 0, 3, 1},
    /* ouch */ {45, .7, .5, .5, 3, 2}, /* edge */ {120, 1, 1, .8, 4, 2}, /* long */ {180, 1, 1, 0, 9, 1},
    /* win */ {0, 1, .75, 0, 4, 2}, /* easy */ {0, 1, .6, 0, 4, 2}, /* hard */ {0, 1, 1, 0, 4, 2}, /* spared */ {60, 1, .8, 0, 4, 2},
    /* aim */ {90, 1, .8, 0, 3, 1}, /* chase */ {80, 1, .7, 0, 6, 1}, /* away */ {60, 1, .8, 2, 5, 2}, /* back */ {0, 1, 1, 4, 20, 1}, /* busted */ {0, 1, 1, 4, 20, 1},
    /* healed */ {300, .8, .25, 1, 4, 1}, /* go */ {600, .7, .35, 2.5, 6, 0}, /* jack */ {120, .8, .5, .8, 5, 1}, /* pavement */ {300, 1, 0, 0, 3, 1},
    /* crash */ {180, .8, .4, 1.2, 3, 1}, /* fall */ {240, .8, .5, 1.5, 4, 1}, /* pushed */ {240, .7, .5, .8, 7, 1}, /* boom */ {120, 1, .25, .4, 3, 1},
    /* drive */ {900, 1, .6, 0, 30, 0}, /* wait */ {900, 1, .5, 0, 30, 0}, /* phone */ {900, .5, .4, 3.5, 6, 1}, /* clothes */ {90, .8, .4, 1.5, 6, 1},
    /* drunk */ {900, 1, 0, 1, 9, 1}, /* hello */ {600, 1, .9, 1.2, 9, 1}, /* calm */ {0, 1, .6, 0, 20, 0}, /* praise */ {60, .6, .35, .9, 4, 1}, /* palhurt */ {120, 1, .6, .7, 4, 2},
    /* time */ {45, 1, 1, 0, 3, 2}, /* resume */ {0, 1, 1, .1, 2, 2}, /* rush */ {},
};
static_assert(sizeof kRules / sizeof *kRules == kKinds);
constexpr double kAgain = 1800;  // before the same words come back, longer each time
constexpr double kYare = 1200;
constexpr float kEarshot = 15;  // the other one says nothing further off
constexpr Hash kPunch[] = {0xB2F377E8, 0x07CE1E61};  // INPUT_MELEE_ATTACK, INPUT_ATTACK
struct Clips { std::vector<std::wstring> of[Start]; size_t turn[Start] = {}; std::vector<Line> lines; };
struct Speaker {
    Ped ped{};
    Mouth mouth;
    int plays = -1, said = 0, cut = 0;
    Kind last = kKinds;
    Now now;
    bool muted = false;
    double told = -9;
    const Line* line = nullptr;
    float fast = 0;
    double felt = 0;
    bool lay = false;
    double spoke = -9, swung = -9, died = -1;
    bool down[2] = {};
    std::string worn;
    bool fresh = false, jail = false, creeps = false;
    double low = -1;
    Vector3 lowAt{};
};
// everybody who fought one of them, or got hit
struct Foe { Entity ped; bool after[2] = {}, hit[2] = {}, dead = false, flees = false; float far_ = 0; double seen = 0; };

std::filesystem::path g_folder;
std::map<std::string, Clips> g_clips;
Speaker g_who[2];
struct { bool story = false, menu = false, talk = false, crowd = false; double looked = -9, read = -9, menued = -9; int subs = -1;
         bool pushed = false, aims = false, people = false; int hits[2] = {}, downs[2] = {}, flees[2] = {}; } g_around;
std::vector<Foe> g_foes;

Clips& clipsOf(const std::string& who) {
    const auto it = g_clips.find(who);
    if (it != g_clips.end()) return it->second;
    Clips& c = g_clips[who];
    std::error_code e;
    for (const auto& f : std::filesystem::directory_iterator(g_folder / who, e))
        for (int k = 0; k < Start; k++) if (f.path().filename().wstring().rfind(kGrunts[k], 0) == 0) c.of[k].push_back(f.path().wstring());
    std::ifstream in(g_folder / who / L"lines.txt");
    for (std::string row; std::getline(in, row);)
        if (Line l; read(row, &l)) l.file = (g_folder / who / l.file).wstring(), c.lines.push_back(l);
    // in no order, a new one every time the game starts
    uint32_t r = GetTickCount() | 1;
    for (auto& v : c.of) for (size_t i = v.size(); i > 1; i--) r = r * 1664525 + 1013904223, std::swap(v[i - 1], v[(r >> 8) % i]);
    return c;
}

void hush(Speaker& s, bool on, double t) {
    if (!on && !s.muted) return;
    if (on && s.muted && t - s.told < 1) return;
    s.told = t, s.muted = on;
    AUDIO::DISABLE_PED_PAIN_AUDIO(s.ped, on);
}

// greeting, calming or provoking somebody who isn't at his throat
bool deals(const Ped& ped, bool* heard) {
    Entity e{};
    if (!vh::invoke<BOOL>(0x3CD0DB1EC11E0857, 0, &e, FALSE, FALSE) || !e.valid() || !ENTITY::DOES_ENTITY_EXIST(e)) return false;
    *heard = PED::GET_IS_PED_RESPONDING_TO_POSITIVE_INTERACTION(e, ped) || PED::GET_IS_PED_RESPONDING_TO_NEGATIVE_INTERACTION(e, ped);
    return *heard || !PED::IS_PED_IN_COMBAT(e, ped);
}

void cut(Speaker& s) {
    sound::fade(s.plays);
    subs::drop(static_cast<int>(&s - g_who));
}

// the player by his buttons, the other one by how long she is at it
bool swings(Speaker& s, int slot, bool punches, double t) {
    if (slot) return punches && t - s.swung > 0.8 ? s.swung = t, true : false;
    bool any = false;
    for (int i = 0; i < 2; i++) {
        const bool now = PAD::IS_CONTROL_PRESSED(0, kPunch[i]) != 0;
        any |= now && !s.down[i], s.down[i] = now;
    }
    return any;
}

// how the fights go, one of the people close by
void watch(const Entity& p, const Ped (&ours)[2], float d, double t) {
    auto f = std::find_if(g_foes.begin(), g_foes.end(), [&](const Foe& x) { return x.ped == p; });
    const bool dead = ENTITY::IS_ENTITY_DEAD(p) != 0;
    if (f != g_foes.end() && f->dead) { f->seen = t; return; }
    bool after[2] = {}, hit[2] = {};
    for (int i = 0; i < 2; i++) if (ours[i].valid()) {
        after[i] = !dead && PED::IS_PED_IN_COMBAT(p, ours[i]);
        hit[i] = ENTITY::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(p, ours[i], TRUE, FALSE) != 0;
    }
    if (f == g_foes.end()) {
        if (!after[0] && !after[1] && !hit[0] && !hit[1]) return;
        g_foes.push_back({p}), f = g_foes.end() - 1;
    }
    const bool flees = !dead && PED::IS_PED_FLEEING(p);
    for (int i = 0; i < 2; i++) {
        g_around.hits[i] += hit[i] && !f->hit[i];
        g_around.flees[i] += flees && !f->flees && (f->after[i] || hit[i]);
        f->after[i] = after[i] && !flees, f->hit[i] = hit[i];
    }
    if (dead) {
        const Entity by = PED::GET_PED_SOURCE_OF_DEATH(p);
        const int who = ours[1].valid() && by == ours[1] ? 1 : hit[0] ? 0 : hit[1] ? 1 : -1;
        if (who >= 0) g_around.downs[who]++;
    }
    f->dead = dead, f->flees = flees, f->far_ = d, f->seen = t;
}

// a wall or another car. FELL: off his feet, just now
bool bumped(Speaker& s, const Ped& ped, bool car, bool* fell, double t) {
    const bool lies = !car && PED::IS_PED_RAGDOLL(ped);
    *fell = lies && !s.lay, s.lay = lies;
    if (!car) return s.fast = 0, false;
    const float speed = ENTITY::GET_ENTITY_SPEED(PED::GET_VEHICLE_PED_IS_USING(ped, FALSE));
    if (speed >= s.fast || t - s.felt > 0.25) {
        const bool hard = s.fast - speed > 9;
        return s.fast = speed, s.felt = t, hard;
    }
    return s.fast - speed > 9 ? s.fast = speed, s.felt = t, true : false;
}

}  // namespace

double Mouth::roll(double least, double most) {
    m_seed = m_seed * 1664525 + 1013904223;
    return least + (most - least) * ((m_seed >> 8) % 1000) / 1000;
}
Kind Mouth::say(Kind k, double t) {
    m_line = true, m_calm = t, m_last[k] = t, m_next = t + (!m_fight ? roll(14, 26) : t - m_from > 60 ? roll(16, 28) : roll(9, 15)) * (m_was.terse ? 1.5 : 1);
    return k;
}
void Mouth::rest(double t) {
    m_talk = t, m_health = -1, m_line = m_fight = m_open = m_stopped = m_rush = m_time = m_rang = false, m_swings = 0, m_stop = m_moves = -99, m_calm = std::max(m_calm, t - 30);
    m_plan = kKinds, m_new = true;
}
void Mouth::happens(Kind k, double t) {
    const Rule& r = kRules[k];
    if (t - m_last[k] < r.again) return;
    const double chance = m_was.terse ? r.terse : r.chance;
    if (chance < 1 && roll(0, 1) >= chance) { m_last[k] = t - r.again / 2; return; }
    if (m_plan != kKinds && kRules[m_plan].rank > r.rank) return;
    m_plan = k, m_due = t + r.wait;
}
bool Mouth::may(Kind k, const Now& now, float every, double t) const {
    if (now.other || t - m_talk < 4) return false;
    const int rank = kRules[k].rank;
    if (now.sneaks) return false;
    if (rank == 2) return true;
    if (m_fight) return rank && t > m_next;
    if (now.busy || now.hidden || t - m_crowd < 0.6) return false;
    if (rank) return t - m_calm > 6;
    return every > 0 && !now.wanted && t - m_talk > 20 && t - m_crowd > 3 && t - m_over > 15 && t - m_calm > every;
}

// what just happened to him
void Mouth::see(const Now& now, bool hot, float every, double t) {
    const Now was = m_was;
    m_was = now;
    const bool free = !hot && !m_fight && !now.wanted && !now.busy;
    if (!now.still || !free) m_stood = t;
    if (!now.car || !free) m_drove = t;
    if (!now.pavement) m_road = t;
    if (!now.aims || m_fight) m_aimed = t;
    if (now.shoots) m_fired = t;
    if (!now.pal) m_with = t;

    // nothing much
    if (m_plan == kKinds) {
        if (t - m_stood > 25) happens(Wait, t);
        if (t - m_drove > 240 && now.mine) happens(Drive, t);
        if (now.pal && t - m_with > 60 && t - m_calm > every * 2.5) happens(Calm, t);
    }
    if (now.car && !was.car && free && now.mine) happens(Go, t);

    // around town
    if (now.pal) {
        if (t - m_met > 180) happens(Hello, t);
        m_met = t;
    }
    if (now.calls) {
        if (t - m_called > 4) m_call = t;
        m_called = t, m_rang = true;
    } else if (m_rang && t - m_called > 1) {
        m_rang = false;
        if (m_called - m_call > 15 && free) happens(Phone, t);
    }
    if (now.dressed) happens(Clothes, t);
    if (now.drunk && !was.drunk) happens(Drunk, t);
    if (now.pushed && !was.pushed && free && !now.car && !now.home) happens(Pushed, t);
    if (now.jacks && !was.jacks) happens(Jack, t);
    if (t - m_road > 1 && now.mine && free) happens(Pavement, t);
    if (t - m_aimed > 1) happens(Aim, t);
    if (now.bump && !was.bump && now.mine) happens(Crash, t);
    if (now.fell && !was.fell) happens(Fall, t);
    if (now.boom && !was.boom) happens(Boom, t);
    if (now.share - was.share > 0.3f) happens(Healed, t);
    if (now.back) happens(Back, t);
    if (now.busted) happens(Busted, t);

    // the police
    if (now.wanted && !was.wanted) m_run = t, m_chase = t + roll(15, 30);
    if (now.wanted && t > m_chase) m_chase = t + roll(100, 170), happens(Chase, t);
    if (!now.wanted && was.wanted) { m_free = t; if (t - m_run > 15) happens(Away, t); }

    // in a fight
    if (now.paldowns > was.paldowns && now.pal) happens(Praise, t);
    if (now.palhurt && !was.palhurt) happens(PalHurt, t);
    if (m_fight) {
        m_most = std::max(m_most, now.foes), m_least = std::min(m_least, now.share);
        if (!now.hot || now.foes == 0 || now.reach < 12 || now.car || t - m_fired < 6) m_near = t;
        if (t - m_near > 5) happens(Reach, t);
        if (t - m_from > 75 && hot) happens(Long, t);
        if (now.flees > was.flees) happens(Flee, t);
        if (now.downs > was.downs && now.foes > 0) happens(now.foes == 1 && m_most > 2 ? Last : Down, t);
    }
    if (m_mark - now.share > 0.25f) m_mark = now.share, m_marked = t, happens(Ouch, t);
    if (t - m_marked > 3) m_mark = now.share, m_marked = t;
    if (now.share < 0.35f && was.share >= 0.35f && hot) happens(Edge, t);

    if (now.slow && !was.slow) m_stop = t, m_moves = -99, m_stopped = true;
    if (!now.slow && was.slow) {
        if (m_stopped) m_moves = t;
        m_stop = -99, m_stopped = false;
    }
}

Kind Mouth::step(const Now& now, float left, double t, bool lines, float every, bool* stop) {
    *stop = false;
    if (m_new) {
        if (m_calm <= 0) m_calm = t, m_seed = static_cast<uint32_t>(t * 1000) | 1;
        m_new = false, m_was = now, m_mark = now.share;
        m_stood = m_drove = m_run = m_near = m_aimed = m_road = m_with = m_met = m_marked = t, m_chase = t + 20;
    }
    const int lost = m_health < 0 ? 0 : m_health - now.health;
    m_health = now.health;
    const bool died = now.dead && !m_dead, jumped = now.jumps && !m_jumped, real = now.says || now.talk || now.read;
    m_dead = now.dead, m_jumped = now.jumps;
    if (left <= 0) m_line = m_time = false;
    if (now.swing) m_swings = t - m_swing < 1 ? m_swings + 1 : 1, m_swing = t;
    if (real) m_talk = t;
    if (now.crowd) m_crowd = t;
    if (now.other) m_calm = std::max(m_calm, t);  // the two of them share the pauses
    if (now.home) every *= 2;
    if (now.terse) every *= 1.5f;
    if (died) return m_line = m_fight = m_open = m_rush = m_time = false, m_plan = kKinds, m_stop = m_moves = -99, Dead;
    if (now.dead) return m_was = now, kKinds;

    const bool hot = now.hot || now.melee || (now.hits > m_was.hits && !now.car);
    if (hot) {
        if (!m_fight) {
            m_fight = true, m_open = t - m_over > 45, m_from = m_near = t, m_next = t + roll(6, 10), m_least = now.share, m_lost = m_most = 0, m_shot = false;
            m_first = m_was;
        }
        m_hot = t;
    }
    if (m_fight && lost > 0) m_lost += lost, m_shot |= !now.melee && t - m_from < 0.8 && t - m_swing > 3 && t - m_fired > 3;
    see(now, hot, every, t);
    if (m_open && t - m_from > 0.8) {
        m_open = false;
        if (!now.wanted && (now.hot || now.melee)) happens(m_shot ? Shot : now.foes > 2 ? Gang : Start, t);
    }
    if (m_fight && !now.wanted && t - m_hot > 2.5) {
        const int downs = now.downs - m_first.downs, pals = now.paldowns - m_first.paldowns, hits = now.hits - m_first.hits;
        const double lasted = m_hot - m_from;
        m_fight = m_open = false, m_over = t;
        if (m_plan != kKinds && m_plan != Away) m_plan = kKinds;  // too late for that
        if (t - m_free < 5) {}
        else if (downs + pals > 0) {
            if (now.pal && pals > 0 && (downs == 0 || (++m_turn & 1))) m_last[Praise] = -1e6, m_plan = Praise, m_due = t;
            else if (m_least < 0.4f || lasted > 90) happens(Hard, t);
            else happens(m_lost == 0 && lasted < 30 && (++m_turn & 1) ? Easy : Win, t);
        } else if (hits > 0 && lasted > 3) happens(Spared, t);
    }

    // stopping time goes over everything but himself
    if (lines && now.slow && t - m_stop < 3 && !now.own) {
        m_stop = -99, m_plan = kKinds, m_swings = 0, m_rush = false, m_time = true;
        return say(Time, t);
    }
    // a short one still gets both, one after the other. A speech doesn't get to finish
    if (lines && t - m_moves < 6 && (left <= 0 || left > 2.5f || !m_time) && !now.own) return *stop = m_time && left > 0, m_moves = -99, m_time = true, say(Resume, t);
    if (m_time) {
        if (now.own) *stop = left > 0, m_line = m_time = false;
        return kKinds;
    }

    if (m_rush ? now.talk : now.says || (now.talk && m_line)) {  // theirs comes first
        *stop = left > 0;
        if (m_rush) m_swings = 0, m_rushed = t;
        m_line = m_rush = false;
        return kKinds;
    }
    if (m_rush) {  // for as long as he keeps punching
        if (left > 0) return kKinds;
        if (t - m_swing < 0.9 && m_rounds < 3) return m_rounds++, say(Rush, t);
        m_rush = m_line = false, m_swings = 0, m_hit = m_calm = m_rushed = t;
        return kKinds;
    }
    if (lines && !now.sneaks && m_swings >= 10 && t - m_rushed > 60 && now.punches && t - m_swing < 0.5 && !now.talk && !now.other) return m_rush = true, m_rounds = 1, m_plan = kKinds, say(Rush, t);
    if (lost >= 3 && t - m_hurt > 0.7) return m_hurt = t, m_line = false, Hurt;
    if (m_plan != kKinds && t - m_due > kRules[m_plan].keep) m_plan = kKinds;
    const bool due = m_plan != kKinds && t >= m_due;
    if (now.talk || now.read || left > 0) return kKinds;

    if (lines && due && may(m_plan, now, every, t)) {
        const Kind k = m_plan;
        m_plan = kKinds;
        return say(k, t);
    }
    if (lines && hot && !now.sneaks && !now.other && t - m_talk > 4 && t > m_next) {
        // a word with a blow, or else one in between when nothing happened for a while
        if ((m_turn & 1) && (now.swing || now.shoots)) return m_turn++, say(Strike, t);
        if (t > m_next + 5 && !now.car && now.reach < 20) return m_turn++, say(Fight, t);
    }
    if (now.melee && t - m_hit > 4) return m_hit = t, Hit;
    if (jumped && t - m_leapt > 6) return m_leapt = t, Move;
    return kKinds;
}

bool read(const std::string& row, Line* line) {
    const size_t a = row.find('\t'), b = a == std::string::npos ? a : row.find('\t', a + 1);
    if (b == std::string::npos) return false;
    *line = {};
    line->file.assign(row.begin(), row.begin() + a);
    line->text = row.substr(b + 1);
    while (!line->text.empty() && static_cast<unsigned char>(line->text.back()) < 32) line->text.pop_back();
    for (const char c : line->text) if (static_cast<unsigned char>(c) > 127 || isalnum(static_cast<unsigned char>(c))) line->key += static_cast<char>(tolower(static_cast<unsigned char>(c)));
    std::istringstream words(row.substr(a + 1, b - a - 1));
    for (std::string w; words >> w;) {  // win, or win:pal when it takes the other one next to him
        const std::string name = w.substr(0, w.find(':'));
        line->yare |= name == "yare";
        for (int k = Start; k < kKinds; k++) if (name == kNames[k]) {
            const uint64_t bit = 1ull << k;
            line->when |= bit;
            if (w.find(":pal") != w.npos) line->pal |= bit;
            if (w.find(":night") != w.npos) line->night |= bit;
            if (w.find(":dawn") != w.npos) line->dawn |= bit;
            if (w.find(":foe") != w.npos) line->foe |= bit;
        }
    }
    return line->when != 0 && line->text.size() < 512;
}

Line* choose(std::vector<Line>& all, Kind k, const Now& now, double t, uint32_t dice) {
    const auto bit = [](Kind w) { return w == kKinds ? 0 : 1ull << w; };
    // the second one is for when there is none of the first
    const Kind other = k == Gang || k == Shot ? Start : k == Last ? Down : k == Easy || k == Hard ? Win : (k == Drive || k == Wait) && now.pal ? Calm : k == Busted ? Back : kKinds;
    double yare = -1e9;
    for (const Line& l : all) if (l.yare) yare = std::max(yare, l.at);
    const bool stops = k == Time || k == Resume, foes = now.hot || now.melee || now.foes > 0;
    const auto fits = [&](const Line& l, uint64_t want) {
        return (l.when & want) && !((l.pal & want) && !now.pal) && !((l.night & want) && !now.night) && !((l.dawn & want) && !now.dawn) && !((l.foe & want) && !foes) && !(l.yare && k != Rush && t - yare < kYare);
    };
    // THE WORLD three times out of four, but never the same words twice in a row
    const auto known = [&](const Line& l) { return l.text.find(k == Time ? "World" : "time moves") != std::string::npos; };
    const Line* last = nullptr;
    if (stops) for (const Line& l : all) if ((l.when & bit(k)) && l.said && (!last || l.at > last->at)) last = &l;
    const bool again = !std::any_of(all.begin(), all.end(), [&](const Line& l) { return fits(l, bit(k)) && !(last && l.key == last->key); });
    const auto fresh = [&](const Line& l) { return again || !last || l.key != last->key; };
    const bool loud = stops && dice % 4 && std::any_of(all.begin(), all.end(), [&](const Line& l) { return fits(l, bit(k)) && fresh(l) && known(l); });
    if (stops) dice /= 4;
    for (const uint64_t want : {bit(k), bit(other)}) {
        std::vector<std::vector<Line*>> fit;  // the same words are one line, however many times they were recorded
        for (Line& l : all) {
            if (!fits(l, want)) continue;
            if (!stops && k != Rush && t - l.at < kAgain * std::clamp(l.said, 1, 4)) continue;
            if (stops && (!fresh(l) || (loud && !known(l)))) continue;
            if (k == Strike && (l.when & bit(Rush))) continue;  // not for a single kick
            const auto same = std::find_if(fit.begin(), fit.end(), [&](const auto& f) { return f[0]->key == l.key; });
            if (same != fit.end()) { same->push_back(&l); continue; }
            if (!fit.empty() && l.said > fit[0][0]->said) continue;
            if (!fit.empty() && l.said < fit[0][0]->said) fit.clear();
            fit.push_back({&l});
        }
        if (fit.empty()) continue;
        const auto& f = fit[dice % fit.size()];
        return f[dice / fit.size() % f.size()];
    }
    return nullptr;
}

void spoken(std::vector<Line>& all, const Line& l, double t) {
    const std::string key = l.key;
    for (Line& o : all) if (o.key == key) o.at = t, o.said++;
}

std::string name(const std::string& who) { return who.find("jtr") != who.npos ? "Jotaro" : who == "1dio01" ? "Dio" : who.find("dio") != who.npos ? "DIO" : ""; }

void install(HMODULE module) {
    wchar_t path[MAX_PATH] = {};
    GetModuleFileNameW(module, path, MAX_PATH);
    g_folder = std::filesystem::path(path).parent_path() / L"JojoSwap";
}

int clips(const std::string& who) {
    int n = static_cast<int>(clipsOf(who).lines.size());
    for (const auto& v : clipsOf(who).of) n += static_cast<int>(v.size());
    return n;
}

void around(const Ped& me, bool story, bool menu, double t) {
    g_around.story = story, g_around.menu = menu;
    if (menu) g_around.menued = t;
    bool talk = AUDIO::_IS_ANY_CONVERSATION_PLAYING(FALSE) != 0;
    if (t - g_around.looked > 0.25) {
        g_around.looked = t, g_around.crowd = g_around.pushed = g_around.aims = g_around.people = false;
        const Ped ours[2] = {me, g_who[1].ped};
        const bool aims = PLAYER::IS_PLAYER_FREE_AIMING(0) != 0;
        static Entity all[512];
        const Vector3 p = ENTITY::GET_ENTITY_COORDS(me, FALSE);
        const int n = std::min(worldGetAll(VH_WORLD_PEDS, all, 512), 512);
        bool told = false;
        for (int i = 0; i < n; i++) {
            if (all[i] == me || all[i] == g_who[1].ped) continue;
            const Vector3 q = ENTITY::GET_ENTITY_COORDS(all[i], FALSE);
            const float d = len(V3{q.x - p.x, q.y - p.y, q.z - p.z});
            if (d < 60) watch(all[i], ours, d, t);
            if (d < 20 && PED::IS_PED_HUMAN(all[i]) && !ENTITY::IS_ENTITY_DEAD(all[i])) {
                g_around.people |= d < 10 && !PED::IS_PED_IN_ANY_VEHICLE(all[i], FALSE, FALSE, FALSE);
                g_around.pushed |= d < 1.6f && ENTITY::IS_ENTITY_TOUCHING_ENTITY(me, all[i]);
                g_around.aims |= aims && PLAYER::IS_PLAYER_FREE_AIMING_AT_ENTITY(0, all[i]);
            }
            if (d > 30 || !AUDIO::IS_ANY_SPEECH_PLAYING(all[i])) continue;
            g_around.crowd |= d < 8;
            told |= AUDIO::IS_SCRIPTED_SPEECH_PLAYING(all[i]) != 0;  // a mission has them say it
        }
        g_around.talk = told;
        g_foes.erase(std::remove_if(g_foes.begin(), g_foes.end(), [&](const Foe& f) { return t - f.seen > (f.dead ? 120 : 10); }), g_foes.end());
    }
    // the game's own subtitles, whoever they are from
    const int subs = hudSubtitleCount();
    if (subs > g_around.subs && g_around.subs >= 0) g_around.read = t;
    g_around.subs = subs;
    g_around.talk |= talk;
}

// IS_PED_DUCKING is always false for him. a head this low that goes places is crouching, one that stays is sitting
bool sneaks(Speaker& s, const Ped& ped, double t) {
    const Vector3 at = ENTITY::GET_ENTITY_COORDS(ped, TRUE);
    const float head = PED::GET_PED_BONE_COORDS(ped, 21030, Vector3{}).z - at.z;
    if (head > 0.4f || head < -0.6f || PED::IS_PED_IN_ANY_VEHICLE(ped, FALSE, FALSE, FALSE) || PED::IS_PED_RAGDOLL(ped) || PED::IS_PED_SWIMMING(ped)) return s.low = -1, s.creeps = false;
    if (s.low < 0) s.low = t, s.lowAt = at;
    if (t - s.low > 0.5 && std::hypot(at.x - s.lowAt.x, at.y - s.lowAt.y) > 0.8f) s.creeps = true;
    return s.creeps;
}

void step(int slot, const Ped& ped, const char* who, const Settings& set, double t) {
    Speaker& s = g_who[slot];
    if (s.ped != ped) leave(slot), s.ped = ped, s.mouth = {};
    if (set.voice == Settings::Off) return leave(slot);
    s.ped = ped;
    if (s.worn != who) s.fresh = t - g_around.menued < 3, s.worn = who;
    if (g_around.story) {
        hush(s, false, t), cut(s), s.mouth.rest(t);
        return;
    }
    hush(s, true, t);
    Now& now = s.now;
    now = {};
    const bool aloud = AUDIO::IS_ANY_SPEECH_PLAYING(ped) != 0, meant = AUDIO::_IS_PED_IN_ANY_CONVERSATION(ped, FALSE) || AUDIO::IS_SCRIPTED_SPEECH_PLAYING(ped);
    now.terse = std::string_view(who).find("jtr") != std::string_view::npos;
    now.health = ENTITY::GET_ENTITY_HEALTH(ped), now.dead = ENTITY::IS_ENTITY_DEAD(ped);
    now.melee = PED::IS_PED_IN_MELEE_COMBAT(ped), now.shoots = PED::IS_PED_SHOOTING(ped);
    now.jumps = PED::IS_PED_JUMPING(ped) || PED::IS_PED_CLIMBING(ped);
    now.hot = PED::COUNT_PEDS_IN_COMBAT_WITH_TARGET(ped, 0) > 0;
    now.wanted = PLAYER::GET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_PED_ID()) > 0;
    now.busy = g_around.menu || PED::IS_PED_RUNNING_MOBILE_PHONE_TASK(ped, FALSE);
    bool heard = false;
    const bool deal = !slot && deals(ped, &heard);
    now.talk = g_around.talk || meant || heard || (now.busy && aloud);
    now.read = t - g_around.read < 2;
    now.talk |= PED::IS_PED_SWIMMING_UNDER_WATER(ped) != 0;
    now.crowd = g_around.crowd, now.sneaks = !now.hot && sneaks(s, ped, t);
    now.says = aloud, now.own = aloud && (meant || heard || now.busy);
    const int most = ENTITY::GET_ENTITY_MAX_HEALTH(ped, TRUE), least = most >= 200 ? 100 : 0;
    now.share = most > least ? std::clamp(static_cast<float>(now.health - least) / (most - least), 0.0f, 1.0f) : 1;
    const Speaker& o = g_who[1 - slot];
    bool near_enough = true;
    const Vector3 p = ENTITY::GET_ENTITY_COORDS(ped, FALSE);
    if (o.ped.valid()) {
        const Vector3 q = ENTITY::GET_ENTITY_COORDS(o.ped, FALSE);
        const float far_ = len(V3{q.x - p.x, q.y - p.y, q.z - p.z});
        const bool near_ = far_ < 10;
        near_enough = !slot || far_ < kEarshot;
        now.other = t - o.spoke < 3;
        now.pal = near_ && !o.now.dead;
        now.palhurt = near_ && (o.now.dead || o.now.share < 0.35f);
    }
    now.mine = !now.pal || static_cast<int>(t / 10) % 2 == slot;
    const bool car = PED::IS_PED_IN_ANY_VEHICLE(ped, FALSE, FALSE, FALSE) != 0;
    now.car = car, now.bump = bumped(s, ped, car, &now.fell, t);
    now.hits = g_around.hits[slot], now.downs = g_around.downs[slot], now.paldowns = g_around.downs[1 - slot], now.flees = g_around.flees[slot];
    now.reach = 999;
    for (const Foe& f : g_foes) if (f.after[slot] && !f.dead && t - f.seen < 1) now.foes++, now.reach = std::min(now.reach, f.far_);
    if (now.melee || !now.foes) now.reach = 0;
    now.jacks = PED::IS_PED_JACKING(ped), now.drunk = PED::_IS_PED_DRUNK(ped);
    now.calls = PED::IS_PED_RUNNING_MOBILE_PHONE_TASK(ped, FALSE) && now.talk;
    if (!slot) {
        now.pushed = g_around.pushed, now.aims = g_around.aims, now.boom = FIRE::IS_EXPLOSION_IN_SPHERE(-1, p, 40) != 0;
        now.pavement = car && g_around.people && ENTITY::GET_ENTITY_SPEED(ped) > 6 && !PATHFIND::IS_POINT_ON_ROAD(p, PED::GET_VEHICLE_PED_IS_USING(ped, FALSE));
        if (TASK::IS_PED_BEING_ARRESTED(ped)) s.jail = true, s.died = t;
        if (now.dead) s.jail = false, s.died = t;
        else if (s.died >= 0 && t - s.died > 1) (s.jail ? now.busted : now.back) = true, s.died = -1;
    }
    if (s.fresh && !g_around.menu) now.dressed = true, s.fresh = false;
    now.still = !car && TASK::IS_PED_STILL(ped);
    now.slow = slot == 0 && (PLAYER::IS_SPECIAL_ABILITY_ACTIVE(ped, 0) || PLAYER::IS_SPECIAL_ABILITY_ACTIVE(ped, 1));
    now.punches = PED::IS_PED_PERFORMING_MELEE_ACTION(ped, -1, 0) != 0, now.swing = swings(s, slot, now.punches, t);
    now.home = INTERIOR::GET_INTERIOR_FROM_ENTITY(ped) != 0;
    now.hidden = CAM::IS_CINEMATIC_IDLE_CAM_RENDERING() != 0;
    const int hour = CLOCK::GET_CLOCK_HOURS();
    now.night = hour >= 21 || hour < 5, now.dawn = hour == 4 || hour == 5;
    // what he shouts in a fight without anybody talking to him
    if (aloud && !now.talk && !deal && (s.mouth.rushing() || s.mouth.stopping() || (now.hot && s.mouth.quiet(t) > 20 && s.mouth.fighting())) && AUDIO::IS_AMBIENT_SPEECH_PLAYING(ped))
        AUDIO::STOP_CURRENT_PLAYING_AMBIENT_SPEECH(ped, 1), now.says = false, s.cut++;
    const V3 at{p.x, p.y, p.z + 0.6f};
    sound::move(s.plays, at);
    bool stop = false;
    const Kind k = s.mouth.step(now, sound::left(s.plays), t, set.voice == Settings::On && near_enough, set.remarks, &stop);
    if (stop) cut(s);
    else if (s.mouth.line() && sound::left(s.plays) > 0) s.spoke = t;
    if (k == kKinds) return;
    if (k == Time && aloud && !now.own && AUDIO::IS_AMBIENT_SPEECH_PLAYING(ped)) AUDIO::STOP_CURRENT_PLAYING_AMBIENT_SPEECH(ped, 1);
    Clips& c = clipsOf(who);
    const uint32_t dice = static_cast<uint32_t>(t * 1000) * 2654435761u >> 12;
    s.last = k;
    // a blow is a word or just a yell
    const Kind grunt = k == Strike && (dice & 1) ? Shout : k;
    if (grunt < Start) {
        if (c.of[grunt].empty()) return;
        cut(s);
        s.plays = sound::play(c.of[grunt][c.turn[grunt]++ % c.of[grunt].size()], at, 0.8f);
        s.said += s.plays >= 0;
        return;
    }
    Line* l = choose(c.lines, k, now, t, dice >> 1);
    if (!l) return;
    cut(s);
    s.plays = sound::play(l->file, at, 1);
    if (s.plays < 0) return;
    spoken(c.lines, *l, t), s.spoke = t, s.said++, s.line = l;
    if (set.subtitles) subs::show(slot, name(who), l->text, set.colour, std::clamp(sound::left(s.plays) + 0.4, 1.2, 30.0));
}

void leave(int slot) {
    Speaker& s = g_who[slot];
    if (s.ped.valid() && ENTITY::DOES_ENTITY_EXIST(s.ped)) hush(s, false, 0);
    cut(s);
    s.ped = {}, s.plays = -1, s.muted = false, s.fast = 0, s.spoke = s.swung = -9;
}

int said(int slot) { return g_who[slot].said; }
std::string about(int slot) {
    const Speaker& s = g_who[slot];
    const Now& n = s.now;
    char line[420];
    snprintf(line, sizeof line, "%d said, %d cut, last %s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s | %s", s.said, s.cut, s.last < kKinds ? kNames[s.last] : "none", g_around.story ? " story" : "", n.says ? " says" : "",
             n.talk ? " talk" : "", n.crowd ? " crowd" : "", n.busy ? " busy" : "", n.foes ? (" foes " + std::to_string(n.foes)).c_str() : n.hot ? " hot" : "", n.wanted ? " wanted" : "", s.mouth.fighting() ? " fight" : "", n.pal ? " pal" : "",
             n.car ? " car" : "", n.bump ? " bump" : "", n.slow ? " slow" : "", n.share < 0.35f ? " low" : "", s.mouth.rushing() ? " rush" : "", n.sneaks ? " sneaks" : n.hidden ? " idlecam" : n.home ? " inside" : "", s.line ? s.line->text.c_str() : "");
    std::string all = line;
    for (const auto& [on, what] : {std::pair(n.fell, " fell"), std::pair(n.pavement, " pavement"), std::pair(n.jacks, " jacks"), std::pair(n.aims, " aims"), std::pair(n.pushed, " pushed"), std::pair(n.boom, " boom"),
                                   std::pair(n.drunk, " drunk"), std::pair(n.calls, " calls"), std::pair(n.dressed, " dressed"), std::pair(n.back, " back"), std::pair(n.busted, " busted"), std::pair(n.dead, " dead")}) if (on) all += what;
    if (n.hits + n.downs + n.paldowns + n.flees) all += " hits " + std::to_string(n.hits) + " downs " + std::to_string(n.downs) + " pals " + std::to_string(n.paldowns) + " fled " + std::to_string(n.flees);
    return all;
}

}  // namespace voice
