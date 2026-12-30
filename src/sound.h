// Plays wav files at a place in the world, beside the game's own sound.
#pragma once
#include <windows.h>
#include <string>
#include "vec.h"

namespace sound {

struct Ears { V3 at, right{1, 0, 0}; };
struct Mix { float left, right; };
Mix heard(const Ears& ears, V3 at, float nearby);  // what reaches each ear

bool install();
void uninstall();
void volume(float all);         // 0..1
void listen(const Ears& ears);  // every frame, also moves what is playing
int play(const std::wstring& file, V3 at, float gain = 1);  // mono 16 bit 48k. -1: no
void move(int which, V3 at);
float left(int which);          // seconds still to come, 0 over
void fade(int which, double over = 0.25);
void quiet();                   // all of it, now

}  // namespace sound
