#include "fake.h"
#include "names.h"
#include <fstream>
using fake::check;
extern "C" void* patternFind(const char*, int* n) { *n = 1; return n; }
struct Words { char head[24]; const char* text; };
using Get = bool (*)(void*, void*, Words*, void*);
static Get g_hook;
static const char* g_text;
static bool theirs(void*, void*, Words* o, void*) { o->text = g_text; return g_text != nullptr; }
extern "C" int hookInstall(HMODULE, void*, void* to, void** was, const void*, int) { g_hook = reinterpret_cast<Get>(to), *was = reinterpret_cast<void*>(&theirs); return 1; }
static std::string shows(const char* s) { Words w{}; g_text = s; return g_hook(nullptr, nullptr, &w, nullptr) ? w.text : "nothing"; }
static std::string to(const char* s) { std::string o = "same"; return names::swap(s, &o) ? o : "same"; }
int main(int n, char** a) {
    if (n > 1) {
        std::ifstream in(a[1], std::ios::binary);
        for (std::string s, o; std::getline(in, s);) if (names::swap(s.c_str(), &o)) printf("%s\t%s\n", s.c_str(), o.c_str());
        return 0;
    }
    check(to("Jason and Lucia") == "Jotaro and DIO", "both");
    check(to("~b~Jason~s~'s, LUCIA.") == "~b~Jotaro~s~'s, DIO.", "with colours around");
    check(to("~BLIP_PICKER_JASON~ Jason") == "~BLIP_PICKER_JASON~ Jotaro", "leaves the icons");
    check(to("~BLIP_PICKER_LUCIA~") == "same" && to("") == "same" && to("Jaso") == "same" && to("Luci") == "same", "nothing to change");
    check(to("@LuciaCaminos @JasonDuval(_ph)") == "@DIOBrando @JotaroKujo(_ph)", "handles");
    check(to("@Jason_TheHellHound @JasonErudo849 @JayOctopus Jay Norris St. Lucia Lighthouse, Blue Jay, Luckett, jaywalker") == "same", "somebody else");
    check(to("Jay, Lu's here") == "JoJo, DIO's here" && to("Lu") == "DIO" && to("Hey J, Sweaty J") == "Hey JoJo, Sweaty J", "short ones");
    check(to("Miss Caminos \xE2\x80\x93 Mr. Duval") == "Mr. Brando \xE2\x80\x93 Mr. Kujo" && to("Lorena Caminos") == "C-Moon", "surnames");
    check(to("Lucia\xE2\x80\x94wait") == "DIO\xE2\x80\x94wait" && to("\xE2\x80\x9CLu\xE2\x80\x9D") == "\xE2\x80\x9C" "DIO\xE2\x80\x9D", "next to dashes and quotes");
    check(to("Luciano, Jasons") == "Luciano, Jotaros", "other people keep theirs");
    check(to("Cal, Cal's boat, CAL") == "Kakyoin, Kakyoin's boat, KAKYOIN" && to("Cal Hampton") == "Noriaki Kakyoin", "Cal");
    check(to(".50 Cal Pistol, @Cal_zone, Calvary, California, 50 cal, .45 Cal") == "same", "guns and other people");
    names::on(true, false);
    check(to("Cal and Jason") == "Cal and Jotaro", "Cal as himself");
    check(to("Mia Caminos, Brian, Randy, Lorena Caminos, Kat, Diego") == "same", "all of them");
    names::on(true, true);
    check(to("Brian Heder's boat, the Heders, BRIAN?") == "Joseph Joestar's boat, the Joestars, JOSEPH?" && to("Dre'Quan Priest") == "Bruno Bucciarati" && to("Dre'Quan's") == "Bucciarati's", "the rest of the story");
    check(to("Mia Caminos @MiaCaminos Mia's") == "Lisa Lisa @LisaLisa Lisa Lisa's" && to("Randy Kozlov") == "Funny Valentine" && to("Bae-Luxe") == "Jolyne", "more of them");
    check(to("Lori Scott, During Roxy recovery, Donnie Carter, Queen Andrea, Black Dragon Billy, Andy Lisher, Slam Dunk, MIA, Brianna, @Randy_Baseball61, SAN ANDREAS, NATE DOGG, Kozlov KZ-59, Billy_x, @MammaMiaTauro, @donniepickles56, HANSEL Y RAUL") == "same", "not them");
    check(to("Donnie's, ~o~Raul~s~, Mattia Tauro~n~IT, did mattia say") == "Ghiaccio's, ~o~Polnareff~s~, Hol Horse~n~IT, did hol horse say", "who moved");
    check(to("Kat and Mattia, Billy and Diego") == "Mariah and Hol Horse, Diego and The World" && to("Andr\xC3\xA9s' jet, C\xC3\xA9sar") == "N'Doul's jet, Pesci" && to("Benicio \"BB\" Banda") == "Vinegar Doppio", "the rest of them");
    check(to("Kyle Lewicki, Noah Marcus, Damarion Carter, Pete Moretti, Scarlet Macaw, Annabelle Hotel, El Gallo, @Pill_Pete623, Swampy Sal, @Sal.t.n.sweet, \xC2\xA1Sal\xC3\xBA!") == "same", "not them either");
    check(to("Pick up ~o~Tom\xC3\xA1s~s~") == "Pick up ~o~Giorno~s~" && to("Baby Tom\xC3\xA1s") == "Baby Giorno" && to("Tommy's all about him, ur boy Tommy.") == "Giorno's all about him, ur boy Giorno.", "the kid");
    check(to("Tommy Richman @TracksuitTommy Tommy two-legs Tommy \"Two Thumbs\" @FMLTommy @tommy.gun Tomasa Tommy Malone, 'Tracksuit Tommy'") == "same", "other Tommys");
    const char* stores = names::card("Rob 3 stores in a day without dying or being arrested.");
    check(stores && std::string(stores).find("Rob 3 stores in a day") != std::string::npos, "a card");
    check(!names::card("Jason and Lucia") && !names::card(""), "not a card");
    check(names::install(nullptr) && shows("Jason") == "Jotaro" && shows(nullptr) == "nothing", "in the game");
    check(shows("Wasted") == "Wasted" && names::wanted(0) == 1 && names::wanted(1) == 0, "counts the word");
    names::hide(5), names::on(false, false);
    check(shows("Wasted") == " " && shows("Busted") == "Busted" && shows("Failed") == " " && shows("Wasted Years") == "Wasted Years" && shows("Jason") == "Jason", "hides it, with the names off too");
    names::hide(0), names::on(true, true), check(shows("Failed") == "Failed" && names::wanted(2) == 2, "and shows it again");
    printf("%d failed\n", fake::bad);
    return fake::bad != 0;
}
