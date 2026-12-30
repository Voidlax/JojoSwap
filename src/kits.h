// Every costume as one garment in the game's list of clothes. It hides the whole person under it.
#pragma once
#include <cstdint>
#include "hash.h"

namespace kits {

enum Who { Jason, Lucia, kPeople };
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
constexpr int kHers = kMany - first(Lucia);
constexpr uint32_t kPerson[kPeople] = {0x072B3FF4u, 0xD058819Fu};
constexpr uint32_t kJackets = 0x8DCE12C6u;

int of(uint32_t item);          // which one it is, -1 none of ours
int named(const char* id);

bool install();                 // false: not the game it was made for
int add();                      // 1 all of them are in, 0 the list isn't there yet, -1 can't
uint32_t layer(uint32_t item);  // where on the body it goes, 0 not known
bool clothing(uint32_t item);   // something put on, not the person
constexpr uint32_t kCrate = 0x5CA20030;  // what a found hat turns into
bool shows(uint32_t item);      // clothing ours doesn't hide by itself
uint32_t bald(uint32_t item);   // the way a part of the head looks when nothing of it shows, 0 none
inline bool sheds(uint32_t item) { return bald(item) != 0; }  // hair, teeth, lashes: they only go when the game makes the ped anew
#ifdef JOJO_DEV
uint32_t vary(int which, uint32_t layer, uint32_t like, bool other, uint64_t model);  // another one, made differently
int raw(uint32_t item, uint32_t* out);  // 120 of them
#endif

}  // namespace kits
