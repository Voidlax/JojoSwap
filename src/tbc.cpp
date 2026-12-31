#include "main.h"
#include "names.h"
#include "natives.h"
#include "sound.h"
#include "tbc.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <string>

namespace tbc {
namespace {
// where it is in the anime, 1920x1080
constexpr float kX = 110 / 1920.0f, kY = 881 / 1080.0f, kWide = 638 / 1920.0f;
constexpr double kHit = 3.52;  // in the song
std::string g_path;
std::wstring g_song;
int g_arrow = -2, g_plays = -1;
bool g_up = false;
End g_end;
}  // namespace

int End::hides(const Now& now, double t) {
    if (now.dead) m_dead = t;
    if (now.wanted) m_wanted = t;
    // the menus have the same words
    return (t - m_dead < 1.5 ? 1 << Wasted : 0) | (t - m_wanted < 6 && !now.paused ? 1 << Busted : 0) | (now.paused ? 0 : 1 << Failed);
}

double End::step(const Now& now, const int (&asked)[kWords], double t) {
    const int hidden = hides(now, t);
    for (int i = 0; i < kWords; i++) {
        const bool wants = !m_new && asked[i] != m_had[i] && (hidden & 1 << i);
        m_had[i] = asked[i];
        if (!wants || now.faded) continue;
        if (m_from < 0) m_from = t, m_word = static_cast<Word>(i);
        m_last = t;
    }
    m_new = false;
    if (m_from < 0) return -1;
    const bool over = m_word == Wasted ? !now.dead && t - m_dead > 1 : t - m_last > 8;
    if (now.faded || over || t - m_from > 30) return m_from = -1;
    return t - m_from;
}

void install(HMODULE module) {
    wchar_t path[MAX_PATH] = {};
    GetModuleFileNameW(module, path, MAX_PATH);
    const auto folder = std::filesystem::path(path).parent_path() / L"JojoSwap";
    g_song = (folder / L"tbc.wav").wstring();
    const auto s = (folder / L"tbc.png").u8string();
    g_path.assign(s.begin(), s.end());
    g_arrow = createTexture(g_path.c_str());
}
bool ready() { return g_arrow >= 0; }

void step(bool on, bool paused, double t) {
    if (g_arrow == -2 && !g_path.empty()) g_arrow = createTexture(g_path.c_str());
    if (!on || !ready()) { names::hide(0), sound::fade(g_plays), g_plays = -1, g_up = false; return; }
    const Ped me = PLAYER::PLAYER_PED_ID();
    const bool there = me.valid() && ENTITY::DOES_ENTITY_EXIST(me);
    Now now;
    now.dead = there && ENTITY::IS_ENTITY_DEAD(me), now.wanted = there && PLAYER::GET_PLAYER_WANTED_LEVEL(me) > 0;  // IS_PED_BEING_ARRESTED never says yes
    now.faded = CAM::IS_SCREEN_FADED_OUT(), now.paused = paused;
    int asked[kWords];
    for (int i = 0; i < kWords; i++) asked[i] = names::wanted(i);
    double up = g_end.step(now, asked, t);
    names::hide(g_end.hides(now, t));
    if (up < 0) { sound::fade(g_plays, 1.2), g_plays = -1, g_up = false; return; }
    const Vector3 cam = CAM::GET_FINAL_RENDERED_CAM_COORD();
    const V3 ear{cam.x, cam.y, cam.z};
    if (!g_up) g_up = true, g_plays = sound::play(g_song, ear);
    sound::move(g_plays, ear);
    if (g_plays >= 0 && (up -= kHit) < 0) return;
    const float in = static_cast<float>(std::min(up / 0.45, 1.0)), slide = std::pow(1 - in, 3.0f);
    drawRect(0, 0, 1, 1, 0x5A3A1400 | static_cast<uint32_t>(in * 0x58));
    const float wide = GRAPHICS::_GET_ASPECT_RATIO(), k = wide > 1 ? 16 / 9.0f / wide : 1;
    drawImage(g_arrow, kX * k + slide * (1 - kX * k), kY, kWide * k, 0, 1);
}

}  // namespace tbc
