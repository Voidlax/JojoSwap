// Every costume as one garment in the game's list of clothes. It hides the whole person under it.
#pragma once
#include <cstdint>
#include "hash.h"

namespace kits {

enum Who { Jason, Lucia, kPeople, Cal = kPeople, Brian, Lori, Donnie, Raul, Boobie, DreQuan, BaeLuxe, Roxy, Mia, Wyman,
           Billy, Karim, Andrea, Nicole, Kordell, Kenton, Randy, Dunk, Andy, Nate, Mattia,
           Kat, BrianBradley, Dad, Audacity, Merle, Pete, Kyle, Felipe, Francisco, Giorgio, Vinny, Tyrone, Yago, Abe, Rackett, Manuel, Noah, Andres,
           Danny, Dook, Freddie, Officer, Zach, Santino, Sparky, Kai, Jalen, Kevin, Cesar, Gustavo, Benicio, Carter, Joey, BrotherInLaw, Chester,
           Lamora, Dwnply, Emilio, Judd, Levi, Ricky, Wade, Maleek, Beefslap, BigMike, Sal, CalsSister, Annabelle, Cecilia, Courtney, Evelyn, Linda,
           Liz, Lorena, Mandy, Marta, Petra, Raina, Rosebud, Scarlet, Selina, Shanese, Shirley, Stefanie, Valentina, Vicki, Yolanda, Yvonne,
           kEverybody };  // from Cal on: no wardrobe, only the story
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
    {Kat, 0xC109B0FCFA934AE2u},
    {BrianBradley, 0x9E6EA7CB5629A1D7u},
    {Dad, 0x62C9FB89039F1429u},
    {Audacity, 0x8F452476FE52D30Eu},
    {Merle, 0xED445A06288453DEu},
    {Pete, 0xB1F37F6DA0F3B21Du},
    {Kyle, 0xF096E6B4AAD30EC3u},
    {Felipe, 0xB530F1D8BEA1BB96u},
    {Francisco, 0xA09A5736ADFBF1CCu},
    {Giorgio, 0xFC9A08357559795Fu},
    {Vinny, 0xD3993191EAB01790u},
    {Tyrone, 0x62052CE2A2E08B1Cu}, {Tyrone, 0x5CFAFD8AF4307F63u},
    {Yago, 0x62F4988DC9E3215Fu},
    {Abe, 0x7D5C1964D94F2D9Du},
    {Rackett, 0xB512E72938A8C9D5u},
    {Manuel, 0x6FBCD3781C5FD4D0u},
    {Noah, 0xDC81117A423193D2u},
    {Andres, 0x8A7A70E96C6F56A8u},
    {Danny, 0x7FC4F554EAF56172u},
    {Dook, 0xC2BDC94330BA6E27u},
    {Freddie, 0x3C19DC56336CA738u},
    {Officer, 0xCE2C08B13D84309Fu},
    {Zach, 0x045AC109D9567A91u},
    {Santino, 0x8F229052DC6956C0u},
    {Sparky, 0xCCC9F72EB8F17FBEu},
    {Kai, 0xD52B14AB471F5EB6u},
    {Jalen, 0xFCF77EDD716046EBu},
    {Kevin, 0xC9AAE11315F59002u},
    {Cesar, 0xE5871D63E02803C6u},
    {Gustavo, 0x89A812A4B73AF802u},
    {Benicio, 0x9A81FC5197334865u},
    {Carter, 0xC1719ACF71254022u},
    {Joey, 0xCEB6A4F38C4B2053u},
    {BrotherInLaw, 0x9C18AC3738B41760u},
    {Chester, 0x0273B6861BEE4F7Bu},
    {Lamora, 0x1210D94BBFEF7B56u},
    {Dwnply, 0xD2BE373AECA72031u},
    {Emilio, 0xD1BDD587D901B9C0u},
    {Judd, 0xF137511DFD7B98EBu},
    {Levi, 0xA7424D94DA17BA53u},
    {Ricky, 0x416789C687BFC390u}, {Ricky, 0xCCFFC6CA24EC3DE3u},
    {Wade, 0xFE7A811A27EA69A5u},
    {Maleek, 0x1624E1A96E07BB8Eu},
    {Beefslap, 0xA1049361F5E5884Cu},
    {BigMike, 0x0FEB4E18559AAB0Eu},
    {Sal, 0x78B204605BA13D15u},
    {CalsSister, 0x6D38AC5FA336CDDAu},
    {Annabelle, 0x0870A89DFBAA8DE1u},
    {Cecilia, 0x2FE64DEA52DC13EBu},
    {Courtney, 0x300908822906A50Cu}, {Courtney, 0xE4E6C1229DE1FF1Fu},
    {Evelyn, 0x0F449C920C32C876u},
    {Linda, 0xDA3D607F0CD55424u},
    {Liz, 0x4CB45E275795D02Au},
    {Lorena, 0xFA190CF18324A6F2u},
    {Mandy, 0x95460BFDB3907738u},
    {Marta, 0x55D97BB83A6A9710u},
    {Petra, 0x068490B0DFF2CD9Cu},
    {Raina, 0x95FDE9269319160Eu},
    {Rosebud, 0x0C84ABA1DA98953Eu},
    {Scarlet, 0x30F602CD4A502DB8u},
    {Selina, 0x138D0FAD85DE3DE1u},
    {Shanese, 0xE4D48E328CA57B92u},
    {Shirley, 0xF46EB42F183DD48Bu},
    {Stefanie, 0x8B25FB11BCA90835u},
    {Valentina, 0x93C2CF3838498DD7u},
    {Vicki, 0x63073D1EE4A0783Au},
    {Yolanda, 0x10998CCAD8ECAA4Cu},
    {Yvonne, 0xC4EA666D0ED24750u},
};
constexpr uint32_t kJackets = 0x8DCE12C6u;

int of(uint32_t item);          // which one it is, -1 none of ours
int named(const char* id);

bool install();                 // false: not the game it was made for
int add();                      // 1 all of them are in, 0 the list isn't there yet, -1 can't
uint32_t layer(uint32_t item);  // where on the body it goes, 0 not known
bool clothing(uint32_t item);   // something put on, not the person
constexpr uint32_t kCrate = 0x5CA20030;  // what a found hat turns into
constexpr uint32_t kBadge = 0x19464397;  // on a string round the neck, counts as a body
bool shows(uint32_t item);      // clothing ours doesn't hide by itself
bool top(uint32_t item);        // shirts, jackets, trousers, overalls: the loose ones are not hidden on everybody
uint32_t bald(uint32_t item);   // the way a part of the head looks when nothing of it shows, 0 none
inline bool sheds(uint32_t item) { return bald(item) != 0; }  // hair, teeth, lashes: they only go when the game makes the ped anew
#ifdef JOJO_DEV
uint32_t vary(int which, uint32_t layer, uint32_t like, bool other, uint64_t model);  // another one, made differently
int raw(uint32_t item, uint32_t* out);  // 120 of them
#endif

}  // namespace kits
