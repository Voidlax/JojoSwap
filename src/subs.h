// What they say, written the way the game writes its own.
#pragma once
#include <windows.h>
#include <cstdint>
#include <string>
#include <vector>

namespace subs {

void install(HMODULE module);
void show(int slot, const std::string& name, const std::string& text, uint32_t colour, double seconds);  // 0xRRGGBB, of the name
void drop(int slot);         // only when it is his
void draw(double t);         // once a frame
std::string now();           // what is up, for the dev build
float width();               // of the widest line, about 0.373 on a 16:9 screen
std::vector<std::string> wrap(const std::string& name, const std::string& text, float most, float (*wide)(const char*));

}  // namespace subs
