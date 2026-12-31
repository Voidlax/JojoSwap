#include "main.h"
#include "names.h"

#include <array>
#include <atomic>
#include <cstring>
#include <mutex>
#include <unordered_map>

namespace names {
namespace {
struct Words { char head[24]; const char* text; };
using Get = bool (*)(void*, void*, Words*, void*);

std::atomic<bool> g_on{true}, g_cast{true};
struct Name { const char *is, *becomes; bool cast = false; };
// first hit wins, nothing on the right = somebody or something else
constexpr Name kNames[] = {
    {"Jason_The", nullptr}, {"Blue Jay", nullptr}, {"blue jay", nullptr}, {"Scrub Jay", nullptr}, {"scrub jay", nullptr},
    {"Stevie Jay", nullptr}, {"Jay Norris", nullptr}, {"St. Lucia", nullptr}, {"Lorena Caminos", "C-Moon", true}, {"Lorena Caminos", nullptr},
    {"Mia Caminos", "Lisa Lisa", true}, {"MiaCaminos", "LisaLisa", true}, {"Mia Caminos", nullptr}, {"Caminos Associates", nullptr},
    {"LUCIA CAMINOS", "DIO BRANDO"}, {"JasonDuval", "JotaroKujo"}, {"LuciaCaminos", "DIOBrando"},
    {"Jason", "Jotaro"}, {"JASON", "JOTARO"}, {"jason", "jotaro"}, {"Lucia", "DIO"}, {"LUCIA", "DIO"}, {"lucia", "dio"},
    {"Luciaaaa", "DIOOOO"}, {"Luuuuuuu", "DIOOOOOO"}, {"Lu-Chia", "Dee-Oh"}, {"Lu-see-uh", "Dee-oh"},
    {"Lucita", "Diocito"}, {"Lulu-Jane", nullptr}, {"Lulu", "DiDi"}, {"Lu Lu", "DiDi"}, {"Lu", "DIO"}, {"LU!", "DIO!"}, {"lu", "dio"},
    {"Ms. Caminos. She'll", "Mr. Brando. He'll"}, {"Miss Caminos", "Mr. Brando"}, {"Ms. Caminos", "Mr. Brando"}, {"Caminos", "Brando"},
    {"Duval", "Kujo"}, {"DUVAL", "KUJO"},
    {"Jay-Jay", "JoJo"}, {"Jaybird", "JoJobird"}, {"Jay", "JoJo"}, {"jay", "jojo"}, {"RUNNIG JAY", "RUNNIG JOJO"},
    {"Hey J,", "Hey JoJo,"}, {"J, where", "JoJo, where"}, {"J said", "JoJo said"}, {"said to J,", "said to JoJo,"},
    {"hustle J", "hustle JoJo"}, {"Nice J!", "Nice JoJo!"}, {"prank J", "prank JoJo"}, {"text ever J", "text ever JoJo"},
    {"ass, J?", "ass, JoJo?"}, {"J! You came", "JoJo! You came"},
    {"Cal Pistol", nullptr}, {"0 Cal", nullptr}, {"5 Cal", nullptr}, {"Cal Hampton", "Noriaki Kakyoin", true}, {"Cal", "Kakyoin", true}, {"CAL", "KAKYOIN", true}, {"Hampton", "Kakyoin", true},
    {"Brian Bradley", "Joseph Joestar", true}, {"Brian Heder", "Joseph Joestar", true}, {"Brian", "Joseph", true}, {"BRIAN", "JOSEPH", true}, {"Heder", "Joestar", true}, {"Lori Scott", nullptr}, {"Lori", "Anasui", true}, {"Donnie Carter", nullptr}, {"Donnie", "Ghiaccio", true},
    {"Raul", "Polnareff", true}, {"Boobie Time", nullptr}, {"Boobie Ike", "Muhammad Avdol", true}, {"Boobie", "Avdol", true},
    {"Tommy Richman", nullptr}, {"TOMMY RICHMAN", nullptr}, {"TracksuitTommy", nullptr}, {"Tommy \"Two Thumbs", nullptr}, {"Fuck, Tommy", nullptr}, {"Tommy O'Callahan", nullptr}, {"Tommy Malone", nullptr},
    {"Tommy Rundleford", nullptr}, {"FMLTommy", nullptr}, {"Tommy two", nullptr}, {"good Tommy", nullptr}, {"Tracksuit Tommy", nullptr}, {"with Tommy, who", nullptr}, {"said Tommy, while", nullptr}, {"Tommy said his", nullptr}, {"Baby Tom\xC3\xA1s", "Baby Giorno"}, {"Tom\xC3\xA1s", "Giorno"}, {"Tommy", "Giorno"},
    {"Dre'Quan Priest", "Bruno Bucciarati", true}, {"Dre'Quan", "Bucciarati", true}, {"Bae-Luxe", "Jolyne", true}, {"D and Luxe", "D and Jolyne", true}, {"Hurricane Roxy", nullptr}, {"During Roxy", nullptr}, {"Roxy Girl", nullptr}, {"Roxy", "Ermes", true},
    {"Cousin Mia", nullptr}, {"Mia Johnson", nullptr}, {"Mia", "Lisa Lisa", true}, {"Wyman", "Josuke", true},
    {"Dragon Billy", nullptr}, {"Silly Billy", nullptr}, {"Billy Blue", nullptr}, {"Billy", "Diego", true}, {"Karim", "Fugo", true}, {"Queen Andrea", nullptr}, {"Andrea", "Trish", true},
    {"Nicole Park", "Foo Fighters", true}, {"Nicole", "Foo Fighters", true}, {"Kordell Grant", "Wamuu", true}, {"Kordell", "Wamuu", true}, {"Grant", "Wamuu", true}, {"Kenton Rees", "Rohan Kishibe", true}, {"Kenton", "Rohan", true},
    {"Randy Scuzzles", nullptr}, {"Randy Kozlov", "Funny Valentine", true}, {"Randy", "Valentine", true}, {"Slam Dunk", nullptr}, {"Dunk Porter", "Okuyasu Nijimura", true}, {"Dunk", "Okuyasu", true},
    {"Andy Lisher", nullptr}, {"Andy", "Yukako", true}, {"Nate Bozer", "Caesar Zeppeli", true}, {"Nate", "Caesar", true},
    {"Mattia Tauro", "Hol Horse", true}, {"MattiaILToro", "HolHorse", true}, {"Mattia", "Hol Horse", true}, {"mattia", "hol horse", true},
    {"Kat", "Mariah", true},
    {"Papa Audacity", "Father Pucci", true}, {"Dr. Merle", "Tooru", true}, {"DR. MERLE", "TOORU", true}, {"THE REAL MERLE", "THE REAL TOORU", true},
    {"Pete Daven", nullptr}, {"Pete Moretti", nullptr}, {"Pete Galecki", nullptr}, {"Pete Wozniak", nullptr}, {"Pizza Pete", nullptr}, {"Lil' Pete", nullptr}, {"Pilot Pete", "Stroheim", true}, {"said Pete", nullptr}, {"Pete", "Stroheim", true},
    {"Kyle Lewicki", nullptr}, {"Kyle \"Big Horn\"", nullptr}, {"Kyle McKittrick", "Johnny Joestar", true}, {"Kyle", "Johnny", true}, {"FOR KYLE", "FOR JOHNNY", true}, {"Felipe Pantone", nullptr}, {"Felipe", "Risotto", true},
    {"San Francisco", nullptr}, {"Francisco Delgado", "Esidisi", true}, {"Francisco", "Esidisi", true}, {"El Gallo", nullptr}, {"Giorgio Gallo", "Will Zeppeli", true}, {"Georgio Gallo", "Will Zeppeli", true}, {"Giorgio", "Zeppeli", true},
    {"Vinny Capsik", "Weather", true}, {"Vinny", "Weather", true}, {"Tyrone Russo", "Diavolo", true}, {"Tyrone", "Diavolo", true}, {"Yago Jim\xC3\xA9nez", "Guido Mista", true}, {"Yago", "Mista", true},
    {"Abe Gonzalez", "Yoshikage Kira", true}, {"Abraham Gonzalez", "Yoshikage Kira", true}, {"Abe", "Kira", true}, {"Joey Rackett", "Fugami", true}, {"Joey and Ruth", nullptr}, {"Joey", "Shigechi", true}, {"Manuel's dead", nullptr}, {"Manuel", "Vanilla Ice", true},
    {"Noah Marcus", nullptr}, {"Noah", "Gyro", true}, {"Andr\xC3\xA9s de Le\xC3\xB3n", "N'Doul", true}, {"Andr\xC3\xA9s de L\xC3\xA9on", "N'Doul", true}, {"Andr\xC3\xA9s'", "N'Doul's", true}, {"Andr\xC3\xA9s", "N'Doul", true}, {"ANDR\xC3\x89S DE LE\xC3\x93N", "N'DOUL", true},
    {"Danny McLean", "Prosciutto", true}, {"Danny", "Prosciutto", true}, {"DANNY MCLEAN", "PROSCIUTTO", true}, {"Dook", "Abbacchio", true}, {"rapper Freddie", nullptr}, {"Freddie", "Speedwagon", true},
    {"Zach", "Keicho", true}, {"Santino", "Otoishi", true}, {"Sparky", "Narancia", true}, {"Kai", "Joshu", true}, {"Jalen Wang", "Josuke Higashikata", true}, {"Jalen", "Gappy", true}, {"Kevin Kueh", "Hayato Kawajiri", true}, {"Kevin", "Hayato", true},
    {"C\xC3\xA9sar Navarro", "Pesci", true}, {"Cesar Navarro", "Pesci", true}, {"C\xC3\xA9sar", "Pesci", true}, {"Gustavo", "Kars", true}, {"Benicio \"BB\" Banda", "Vinegar Doppio", true}, {"Benicio \"BB\"", "Doppio", true}, {"Benicio", "Doppio", true},
    {"Carter Mining", nullptr}, {"Damarion Carter", nullptr}, {"Daryl Carter", nullptr}, {"Colby Carter", nullptr}, {"Carter: Muscles", nullptr}, {"Carter Abbott", "Koichi Hirose", true}, {"Carter", "Koichi", true},
    {"Chester Fuller", nullptr}, {"Chester", "The Hand", true}, {"San Diego", nullptr}, {"recognize Diego", nullptr}, {"featuring Diego", nullptr}, {"Diego", "The World", true}, {"Dwnply", "Echoes", true}, {"DWNPLY", "ECHOES", true}, {"Emilio's Auto Center", nullptr}, {"Emilio Rayos", "Killer Queen", true}, {"Emilio", "Killer Queen", true},
    {"Judd Beaven", "Silver Chariot", true}, {"Judd", "Silver Chariot", true}, {"Levi", "Sticky Fingers", true}, {"Ricky-Joe", nullptr}, {"Ricky", "Purple Haze", true}, {"Wade Howard", "King Crimson", true}, {"Wade", "King Crimson", true},
    {"Maleek Rivers", "Star Platinum", true}, {"MaleekRivers", "StarPlatinum", true}, {"Maleek", "Star Platinum", true}, {"MALEEK RIVERS", "STAR PLATINUM", true}, {"MALEEK", "STAR PLATINUM", true}, {"Beefslap", "Crazy Diamond", true},
    {"Big Mike's Club", nullptr}, {"Big Mikes", nullptr}, {"Big Mike", "The World", true}, {"Swampy Sal", nullptr}, {"Sal.t", nullptr}, {"Sal, Tony", nullptr}, {"Sal owes", nullptr}, {"Sal", "Cream", true},
    {"Annabelle Hotel", nullptr}, {"Annabelle", "Whitesnake", true}, {"Cecilia Chop", nullptr}, {"Cecilia Richardson", "D4C", true}, {"Cecilia Richards", "D4C", true}, {"Cecilia", "D4C", true}, {"Courtney?", nullptr}, {"Courtney", "Diver Down", true},
    {"Evelyn Miller", nullptr}, {"Evelyn Andrews Antiques", nullptr}, {"Evelyn Andrews", "Magician's Red", true}, {"Evelyn", "Magician's Red", true}, {"Linda Sykes", "Wonder of U", true}, {"Linda", "Wonder of U", true},
    {"Liz Jackson", "White Album", true}, {"Liz", "White Album", true}, {"Lorena", "C-Moon", true}, {"Mandy", "Moody Blues", true}, {"Marta \"Beb\xC3\xA9\" Ruiz", "Red Hot Chili Pepper", true}, {"Marta \"Beb\xC3\xA9\"", "Red Hot Chili Pepper", true}, {"Marta", "Chili Pepper", true},
    {"Petra Navarro", "Gold Experience", true}, {"Petra", "Gold Experience", true}, {"Raina Koleva", "Gold Experience Requiem", true}, {"Raina", "Requiem", true}, {"Rosebud", "Spice Girl", true},
    {"Scarlet &", nullptr}, {"Scarlet Crochet", nullptr}, {"Scarlet Macaw", nullptr}, {"Scarlet Paisley", nullptr}, {"Scarlet Sun", "Weather Report", true}, {"Scarlet", "Weather Report", true}, {"Selina", "Made in Heaven", true}, {"Shanese", "Nut King Call", true},
    {"Shirley Baker", "Heaven's Door", true}, {"Shirley", "Heaven's Door", true}, {"Stefanie Gates", "Echoes Act 2", true}, {"Stefanie", "Echoes Act 2", true}, {"Valentina", "Stone Free", true},
    {"Vicki", "Kiss", true}, {"VICKI", "KISS", true}, {"Yolanda", "Soft & Wet", true}, {"Bourgogne, Yvonne", nullptr}, {"Yvonne", "Tusk", true},
};
constexpr auto kFirst = [] {
    std::array<bool, 256> is{};
    for (const Name& n : kNames) is[static_cast<unsigned char>(n.is[0])] = true;
    return is;
}();

bool letter(unsigned char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= 0xC3 && c <= 0xC9); }
const Name* find(const char* p) {
    for (const Name& n : kNames) {
        const size_t len = strlen(n.is);
        if (strncmp(p, n.is, len) || (n.cast && !g_cast)) continue;
        const char* e = p + len;
        if (!n.becomes || !letter(e[-1])) return &n;
        if (*e == 's') e++;
        if (!letter(*e) && *e != '_' && !(*e >= '0' && *e <= '9')) return &n;
    }
    return nullptr;
}

struct Card { uint64_t was; const char* now; };
constexpr Card kCards[] = {
#include "cards.inc"
};

uint64_t key(const char* s) {
    uint64_t h = 0xcbf29ce484222325;
    for (; *s; s++) h = (h ^ static_cast<unsigned char>(*s)) * 0x100000001b3;
    return h;
}

Get g_get = nullptr;
std::atomic<int> g_asked{0}, g_hidden{0}, g_wanted[3];
constexpr const char* kEnds[] = {"Wasted", "Busted", "Failed"};
std::mutex g_lock;
// never freed, the game keeps the pointers
auto& g_made = *new std::unordered_map<std::string, std::string>;

bool onGet(void* self, void* b, Words* out, void* d) {
    const bool ok = g_get(self, b, out, d);
    g_asked++;
    std::string s;
    if (!ok || !out || !out->text) return ok;
    for (int i = 0; i < 3; i++) if (!strcmp(out->text, kEnds[i])) {
        g_wanted[i]++;
        if (g_hidden & 1 << i) out->text = " ";
        return ok;
    }
    if (!g_on) return ok;
    if (const char* now = card(out->text)) out->text = now;
    if (!swap(out->text, &s)) return ok;
    std::lock_guard hold(g_lock);
    out->text = g_made.try_emplace((g_cast ? "+" : "-") + std::string(out->text), std::move(s)).first->second.c_str();
    return ok;
}
}  // namespace

const char* card(const char* text) {
    static const auto& all = *[] {
        auto* m = new std::unordered_map<uint64_t, const char*>;
        for (const Card& c : kCards) m->emplace(c.was, c.now);
        return m;
    }();
    const auto it = all.find(key(text));
    return it == all.end() ? nullptr : it->second;
}

bool swap(const char* text, std::string* out) {
    const char* from = text;
    bool any = false;
    for (const char* p = text; *p;) {
        // BLIP_PICKER_JASON is an icon
        const bool start = p == text || (!letter(p[-1]) && p[-1] != '_' && (p - text < 2 || (p[-1] & 0xC0) != 0x80 || !letter(p[-2]) || (p[-2] & 0x80) == 0));
        const Name* hit = start && kFirst[static_cast<unsigned char>(*p)] ? find(p) : nullptr;
        if (!hit) { p++; continue; }
        const size_t len = strlen(hit->is);
        if (!hit->becomes) { p += len; continue; }
        if (!any) out->clear();
        out->append(from, p).append(hit->becomes);
        from = p += len, any = true;
    }
    if (any) out->append(from);
    return any;
}

bool install(HMODULE module) {
    int n = 0;
    void* at = patternFind("48 8B 41 08 C5 F8 57 C0 49 89 40 18 C4 C1 78 11 00 66 41 C7 40 10 00 00 48 83 79 08 00 0F 95 C0 C3", &n);
    return at && n == 1 && hookInstall(module, at, reinterpret_cast<void*>(&onGet), reinterpret_cast<void**>(&g_get), nullptr, 0) > 0;
}
void on(bool yes, bool cast) { g_on = yes, g_cast = cast; }
void hide(int words) { g_hidden = words; }
int wanted(int word) { return g_wanted[word]; }
int asked() { return g_asked; }
int count() {
    std::lock_guard hold(g_lock);
    return static_cast<int>(g_made.size());
}
}  // namespace names
