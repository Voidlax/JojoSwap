#include "main.h"
#include "subs.h"

#include <algorithm>
#include <cstring>

namespace subs {
namespace {

// measured on a screenshot, 1080 high
constexpr float kSize = 24 / 1080.0f, kBase = 983 / 1080.0f, kLine = 35 / 1080.0f, kAscent = 1.02f;
constexpr char kWidest[] = "There's only one reason you lost... one simple answer... you know";

int g_font = -1;
struct Up { int slot = -1; std::string name, text; uint32_t colour = 0; double seconds = 0, until = -1; std::vector<std::string> lines; };
std::vector<Up> g_up;  // the newest one last
// 1794606036
constexpr uintptr_t kData = 0xab83dc8, kSlots = 0x30;
struct Theirs { uint64_t text; uint32_t age, id; int32_t ms; uint32_t pad; };
static_assert(sizeof(Theirs) == 0x18);
struct { uint32_t id = 0; double seen = 0; size_t rows = 0; } g_theirs[3];
size_t g_under = 0;
double g_since = -9;

float wide(const char* s) { return getTextWidthFont(s, kSize, g_font); }

int style(uint32_t rgb) {
    VhTextStyle s{};
    s.size = sizeof s, s.font = g_font, s.textSize = kSize, s.rgba = rgb << 8 | 0xFF;
    s.outline = 1.6f / 1080, s.outlineRgba = 0x000000E0;
    s.shadowY = 1 / 1080.0f, s.shadowBlur = 2 / 1080.0f, s.shadowRgba = 0x00000080;
    return textStyleCreate(&s);
}

template <class T> bool get(uint64_t at, T* v) { return at && memRead(reinterpret_cast<const void*>(at), v, sizeof *v); }

// without its ~s~ and the like
std::string plain(uint64_t at) {
    std::string s, out;
    while (s.size() < 1024) {
        char part[64];
        const size_t n = 64 - at % 64;  // never into the next page
        if (!memRead(reinterpret_cast<const void*>(at), part, n)) break;
        const size_t k = strnlen(part, n);
        s.append(part, k), at += n;
        if (k < n) break;
    }
    for (size_t i = 0; i < s.size(); i++) {
        const size_t end = s[i] == '~' ? s.find('~', i + 1) : std::string::npos;
        if (end == std::string::npos) out += s[i];
        else i = end;
    }
    return out;
}

// how many rows the game has up itself
size_t under(double t) {
    static size_t size = 0;
    static const uint64_t game = reinterpret_cast<uint64_t>(getGameImage(&size));
    uint64_t data = 0;
    size_t rows = 0;
    if (!game || !get(game + kData, &data)) return 0;
    for (int i = 0; i < 3; i++) {
        Theirs line{};
        auto& s = g_theirs[i];
        if (!get(data + kSlots + i * sizeof line, &line) || !line.id || !line.text) { s = {}; continue; }
        if (s.id != line.id) {
            const std::string text = plain(line.text);
            s = {line.id, t, text.empty() ? 0 : wrap("", text, wide(kWidest), wide).size()};
        }
        if (t - s.seen < line.ms / 1000.0 + 2) rows += s.rows;
    }
    // it doesn't drop between two of their lines
    if (rows >= g_under || t - g_since > 0.4) g_under = rows, g_since = t;
    return g_under;
}

}  // namespace

std::vector<std::string> wrap(const std::string& name, const std::string& text, float most, float (*wide_)(const char*)) {
    std::vector<std::string> lines(1);
    for (size_t at = 0; at < text.size();) {
        const size_t end = std::min(text.find(' ', at), text.size());
        const std::string word = text.substr(at, end - at);
        at = end + 1;
        if (word.empty()) continue;
        std::string& l = lines.back();
        const std::string longer = l.empty() ? word : l + " " + word;
        if (!l.empty() && wide_(((lines.size() == 1 ? name : "") + longer).c_str()) > most) lines.push_back(word);
        else l = longer;
    }
    return lines;
}

void install(HMODULE module) {
    wchar_t path[MAX_PATH] = {};
    GetModuleFileNameW(module, path, MAX_PATH);
    std::wstring file = path;
    file = file.substr(0, file.find_last_of(L'\\')) + L"\\JojoSwap\\subtitles.ttf";
    char utf8[MAX_PATH * 3] = {};
    WideCharToMultiByte(CP_UTF8, 0, file.c_str(), -1, utf8, sizeof utf8, nullptr, nullptr);
    g_font = createFont(utf8, 0, FALSE);
    if (g_font < 0) logLine("JojoSwap: no subtitles.ttf, the subtitles get another font"), g_font = 0;
}

void show(int slot, const std::string& name, const std::string& text, uint32_t colour, double seconds) {
    drop(slot);
    g_up.push_back({slot, name.empty() ? "" : name + ": ", text, colour, seconds});
}

void drop(int slot) { g_up.erase(std::remove_if(g_up.begin(), g_up.end(), [&](const Up& u) { return u.slot == slot; }), g_up.end()); }

void draw(double t) {
    size_t rows = 0;
    for (Up& u : g_up) if (u.until < 0) u.until = t + u.seconds, u.lines = wrap(u.name, u.text, wide(kWidest), wide);
    g_up.erase(std::remove_if(g_up.begin(), g_up.end(), [&](const Up& u) { return t > u.until; }), g_up.end());
    const size_t theirs = under(t);
    for (const Up& u : g_up) rows += u.lines.size();
    float y = kBase - kAscent * kSize - kLine * (rows + theirs - 1.0f);
    for (const Up& u : g_up) {
        bool first = true;
        for (const std::string& l : u.lines) {
            const std::string all = first ? u.name + l : l;
            const float w = wide(all.c_str());
            float x = 0.5f - w / 2;
            if (first && !u.name.empty()) {
                drawTextStyled(u.name.c_str(), x, y, 0, 0, style(u.colour));
                x += w - wide(l.c_str());  // the space at the end doesn't count on its own
            }
            drawTextStyled(l.c_str(), x, y, 0, 0, style(0xF9F9F9));
            y += kLine, first = false;
        }
    }
}

float width() { return wide(kWidest); }
std::string now() {
    std::string s;
    for (const Up& u : g_up) s += (s.empty() ? "" : " / ") + u.name + u.text;
    return s;
}

}  // namespace subs
