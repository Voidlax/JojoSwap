#include "main.h"
#include "settings.h"
#include "kits.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>

namespace settings {

namespace {
Settings g_now;
std::wstring g_file;

}  // namespace

Settings parse(const std::string& text) {
    Settings s;
    std::istringstream lines(text);
    for (std::string line; std::getline(lines, line);) {
        line = line.substr(0, line.find('#'));
        const size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        const auto trim = [](std::string v) {
            const size_t a = v.find_first_not_of(" \t\r"), b = v.find_last_not_of(" \t\r");
            return a == std::string::npos ? std::string() : v.substr(a, b - a + 1);
        };
        const std::string key = trim(line.substr(0, eq)), value = trim(line.substr(eq + 1));
        bool good = false;
        const auto number = [&](float least, float most) {
            char* end = nullptr;
            const float v = strtof(value.c_str(), &end);
            good = end != value.c_str() && std::isfinite(v);
            return good ? std::clamp(v, least, most) : 0;
        };
        if (key == "lucia") { good = value == "on" || value == "off"; if (good) s.lucia = value == "on"; }
        if (key == "names") { good = value == "on" || value == "off"; if (good) s.names = value == "on"; }
        if (key == "cast" || key == "cal") { good = value == "on" || value == "off"; if (good) s.cast = value == "on"; }
        if (key == "to_be_continued") { good = value == "on" || value == "off"; if (good) s.ending = value == "on"; }
        if (key == "subtitles") { good = value == "on" || value == "off"; if (good) s.subtitles = value == "on"; }
        if (key == "name_colour") {
            good = value.size() == 6 && std::all_of(value.begin(), value.end(), [](unsigned char c) { return isxdigit(c); });
            if (good) s.colour = strtoul(value.c_str(), nullptr, 16);
        }
        if (key == "lucia_outfit") { const float v = number(1, kits::kHers); if (good) s.outfit = static_cast<int>(v); }
        if (key == "sound") { const float v = number(0, 100); if (good) s.sound = v; }
        if (key == "remarks") { const float v = number(0, 3600); if (good) s.remarks = v; }
        if (key == "voice") {
            good = value == "on" || value == "full" || value == "barks" || value == "off";
            if (good) s.voice = value == "barks" ? Settings::Barks : value == "off" ? Settings::Off : Settings::On;
        }
        if (!good) s.wrong += key + " = " + value + "  ";
    }
    return s;
}

const char* fresh() {
    return
        "# Save this file and the game takes it over within two seconds.\n"
        "# Jotaro is in Jason's wardrobe, with the jackets.\n"
        "\n"
        "lucia = on                  # on: Lucia is DIO. Once you play her, DIO is in her wardrobe too\n"
        "# What he wears until you pick something in her wardrobe\n"
        "lucia_outfit = 1            # 1 DIO, 2 sleeveless, 3 feathers, 4 red cape, 5 shadow, 6 pink sash, 7 striped, 8 bare chest,\n"
        "                            # Dio Brando: 9 part 1, 10 yellow, 11 feather collar. 12 Heaven Ascension DIO\n"
        "\n"
        "cast = on                   # on: Cal is Kakyoin, and most of the others in the story are somebody too. off\n"
        "\n"
        "names = on                  # on: the game writes Jotaro and DIO for Jason and Lucia, and so on. off\n"
        "\n"
        "to_be_continued = on        # on: the arrow when you die, get arrested or fail a mission. off: Wasted, Busted, Failed\n"
        "\n"
        "voice = on                  # on: their own voices in fights and in between, the story keeps its own. barks: only grunts. off\n"
        "subtitles = on              # on: what they say in english, written like the game's own subtitles. off\n"
        "name_colour = FF74A6        # of the name in them\n"
        "remarks = 240               # at least this many seconds between two remarks when nothing is going on, 0 never\n"
        "sound = 80                  # 0 to 100\n";
}

void install(HMODULE module) {
    wchar_t path[MAX_PATH] = {};
    GetModuleFileNameW(module, path, MAX_PATH);
    g_file = path;
    g_file = g_file.substr(0, g_file.find_last_of(L'.')) + L".ini";
    reload();
}

bool reload() {
    WIN32_FILE_ATTRIBUTE_DATA about{};
    const bool there = GetFileAttributesExW(g_file.c_str(), GetFileExInfoStandard, &about) != 0;
    static FILETIME read{};
    if (there && !CompareFileTime(&read, &about.ftLastWriteTime)) return false;
    if (!there) {
        std::ofstream(g_file) << fresh();
        GetFileAttributesExW(g_file.c_str(), GetFileExInfoStandard, &about);
    }
    std::ifstream in(g_file);
    static bool once = false;
    if (!in && once) return false;  // an editor still has it
    read = about.ftLastWriteTime, once = true;
    std::stringstream all;
    all << in.rdbuf();
    g_now = parse(in ? all.str() : fresh());
    if (!g_now.wrong.empty()) logLine(("JojoSwap: not understood in the ini: " + g_now.wrong).c_str());
    return true;
}
const Settings& now() { return g_now; }

}  // namespace settings
