// Jotaro for Jason, DIO for Lucia, Kakyoin for Cal and so on.
#include "main.h"
#include "body.h"
#include "closet.h"
#include "dev.h"
#include "dress.h"
#include "kits.h"
#include "names.h"
#include "natives.h"
#include "outfits.h"
#include "plate.h"
#include "settings.h"
#include "sound.h"
#include "subs.h"
#include "tbc.h"
#include "voice.h"

#include <algorithm>
#include <cmath>

namespace {
HMODULE g_module = nullptr;

V3 vec(const Vector3& v) { return {v.x, v.y, v.z}; }

void talk(int slot, const Ped& ped, double t) {
    const int on = body::on(slot);
    if (ped.valid() && on >= 0) voice::step(slot, ped, kits::kCostumes[on].voice, settings::now(), t);
    else voice::leave(slot);
}

void scriptMain() {
    const uint32_t build = getGameVersion();
    if (build && build != 1794606036) {
        const char* off = "JojoSwap is off: it is made for GTA VI 1.0.2.1, this is another version";
        logLine(off);
        double shown = 0, last = GetTickCount64() / 1000.0;
        for (; shown < 12; WAIT(0)) {
            const double t = GetTickCount64() / 1000.0, dt = std::min(t - last, 0.1);
            last = t;
            if (PLAYER::PLAYER_PED_ID().valid() && !CAM::IS_SCREEN_FADED_OUT()) shown += dt, drawText(off, 0.5f, 0.9f, 0.022f, 0xFFFFFFFF, 1);
        }
        return;
    }
    settings::install(g_module), outfits::install(g_module), voice::install(g_module), subs::install(g_module), tbc::install(g_module);
    const bool kit = kits::install(), look = dress::install(), shut = closet::install(), heard = sound::install(), named = names::install(g_module);
    char line[160];
    snprintf(line, sizeof line, "JojoSwap: loaded. Kits %s, clothes %s, wardrobe %s, sound %s, names %s, clips %d %d %d %d", kit ? "on" : "OFF", look ? "on" : "OFF",
             shut ? "on" : "OFF", heard ? "on" : "OFF", named ? "on" : "OFF", voice::clips("3jtr01"), voice::clips("4jtr01"), voice::clips("3dio01"), voice::clips("1dio01"));
    logLine(line);
    names::on(settings::now().names, settings::now().cast);
    if (!kit || !look) return;
    sound::volume(settings::now().sound / 100);

    int timer = 0;
    double moved = 0, looked = 0, told = 0, last = GetTickCount64() / 1000.0;
    for (;; WAIT(0)) {
        const double t = GetTickCount64() / 1000.0, dt = std::min(t - last, 0.1);
        last = t;
        if (t - looked > 2) {
            looked = t;
            if (settings::reload()) sound::volume(settings::now().sound / 100), names::on(settings::now().names, settings::now().cast);
        }
        plate::step(t);
        if (const int now = MISC::GET_GAME_TIMER(); now != timer) timer = now, moved = t;
        const bool paused = t - moved > 0.3;
        tbc::step(settings::now().ending, paused, t);
        const Ped me = PLAYER::PLAYER_PED_ID();
        if (!me.valid() || !ENTITY::DOES_ENTITY_EXIST(me)) { voice::leave(0), voice::leave(1); continue; }
        body::Scene s;
        s.me = me, s.who = outfits::who(me);
        s.story = vh::invoke<BOOL>(0x5729033625EDA6F2) || STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS() || CAM::IS_SCREEN_FADED_OUT();
        const float turn = CAM::GET_FINAL_RENDERED_CAM_ROT(2).z;
        if (!paused) sound::listen({vec(CAM::GET_FINAL_RENDERED_CAM_COORD()), {std::cos(turn), std::sin(turn), 0}});
        dev::step(g_module, me, t);
        if (!s.story) outfits::tick(me, s.who, t);
        body::step(s, settings::now(), t);
        voice::around(me, s.story, body::menu(), t);
        if (!paused) talk(0, me, t), talk(1, body::other(), t);
        if (!s.story && !paused) subs::draw(t);
        if (outfits::trouble() && told < 12) told += dt, drawText(outfits::trouble(), 0.5f, 0.9f, 0.022f, 0xFFFFFFFF, 1);
    }
}

void unload() {
    voice::leave(0), voice::leave(1);
    body::undress(), sound::uninstall();
}
}  // namespace

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_module = module;
        scriptRegister(module, scriptMain);
        unloadHandlerRegister(module, unload);
    } else if (reason == DLL_PROCESS_DETACH) {
        scriptUnregister(module);
    }
    return TRUE;
}
