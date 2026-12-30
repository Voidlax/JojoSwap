// Every costume as one garment in the game's list of clothes. It hides the whole person under it.
#pragma once
#include <cstdint>
#include "hash.h"

namespace kits {

enum Who { Jason, Lucia, kPeople, Cal = kPeople, Brian, Lori, Donnie, Raul, Boobie, DreQuan, BaeLuxe, Roxy, Mia, Wyman,
           Billy, Karim, Andrea, Nicole, Kordell, Kenton, Randy, Dunk, Andy, Nate, Mattia, kEverybody };  // from Cal on: no wardrobe, only the story
struct Costume {
    const char* id;
    Who who;
    const char* name;
    const char* voice;
    uint64_t model, looks[3];  // colour, normals, shine
    uint32_t dye;                // of its square in the wardrobe
    uint32_t item, root;
};
constexpr Costume kCostumes[] = {
#define X(id, who, name, voice, model, c, n, s, dye) {"" #id, who, name, "" #voice, model, {c, n, s}, dye, joaat("jojo_" #id), joaat("jojo_" #id "_root")},
#include "costumes.inc"
#undef X
};
constexpr int kMany = sizeof(kCostumes) / sizeof(kCostumes[0]);
constexpr int first(Who who) { int i = 0; while (kCostumes[i].who != who) i++; return i; }
constexpr int kHers = first(Cal) - first(Lucia);
constexpr uint32_t kPerson[kPeople] = {0x072B3FF4u, 0xD058819Fu};
struct Part { Who who; uint64_t model; };
constexpr Part kCast[] = {  // cs_ models
    {Cal, 0x78B26FDE46360CD8u},
    {Brian, 0xB6912A80ED6C91A8u},
    {Lori, 0x02DF496E0482EB58u},
    {Donnie, 0x83F67AB793458094u},
    {Raul, 0x0520920FDF951443u},
    {Boobie, 0x1AC332332A7E7C3Fu},
    {DreQuan, 0x7BECE0542858499Bu},
    {BaeLuxe, 0x83B2F7D66155D398u},
    {Roxy, 0x607D06DA3E308A2Cu},
    {Mia, 0xAC322D97811B1901u},
    {Wyman, 0x76596606902DA9B0u},
    {Billy, 0xD6883F2119D3CF93u},
    {Karim, 0xF04E30C86AED4EDBu},
    {Andrea, 0xE9648A99E2870F62u},
    {Nicole, 0x2D01873C887F0976u}, {Nicole, 0x7BCE7B2AAA533B99u}, {Nicole, 0x115A9525C1DFC0F3u}, {Nicole, 0x9C51EED34759DA18u},
    {Kordell, 0x0E60896E7DE02D39u},
    {Kenton, 0xA27C3730945B0C1Cu},
    {Randy, 0x021677E295606662u},
    {Dunk, 0x9778D5251724F0BCu},
    {Andy, 0xF2E14BD4FCEBB54Fu},
    {Nate, 0x51BB15FE764813B4u},
    {Mattia, 0xE344F3E3EDE0DC42u},
};
constexpr uint32_t kJackets = 0x8DCE12C6u;

int of(uint32_t item);          // which one it is, -1 none of ours
int named(const char* id);

bool install();                 // false: not the game it was made for
int add();                      // 1 all of them are in, 0 the list isn't there yet, -1 can't
uint32_t layer(uint32_t item);  // where on the body it goes, 0 not known
bool clothing(uint32_t item);   // something put on, not the person
constexpr uint32_t kCrate = 0x5CA20030;  // what a found hat turns into
bool shows(uint32_t item);      // clothing ours doesn't hide by itself
bool top(uint32_t item);        // shirts, jackets, trousers: the loose ones are not hidden on everybody
uint32_t bald(uint32_t item);   // the way a part of the head looks when nothing of it shows, 0 none
inline bool sheds(uint32_t item) { return bald(item) != 0; }  // hair, teeth, lashes: they only go when the game makes the ped anew
#ifdef JOJO_DEV
uint32_t vary(int which, uint32_t layer, uint32_t like, bool other, uint64_t model);  // another one, made differently
int raw(uint32_t item, uint32_t* out);  // 120 of them
#endif

}  // namespace kits
