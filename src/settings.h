// JojoSwap.ini, beside the plugin. Read again when it is saved.
#pragma once
#include <windows.h>
#include <cstdint>
#include <string>

struct Settings {
    enum Voice { On, Barks, Off };
    bool lucia = true;
    bool names = true;
    bool cast = true;
    int outfit = 1;     // hers, 1..12
    Voice voice = On;
    bool subtitles = true;
    bool ending = true;  // the arrow
    uint32_t colour = 0xFF74A6;  // of the name in them, COLOR_MISSION_STORY
    float remarks = 240; // seconds between two, 0 none
    float sound = 80;
    std::string wrong;  // what made no sense
};

namespace settings {
Settings parse(const std::string& text);
const char* fresh();
void install(HMODULE module);
bool reload();  // true when there was something new
const Settings& now();
}  // namespace settings
