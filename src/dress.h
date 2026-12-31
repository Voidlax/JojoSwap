// What a ped has on, and getting one of ours onto them.
#pragma once
#include <array>
#include <cstdint>
#include <vector>
#include "main.h"
#include "kits.h"

namespace dress {

struct Piece {
    uint32_t item = 0, category = 0;
    std::array<uint8_t, 12> key{};  // what the game loads it by; zeros: not known
    uint32_t state = 0;             // not the way it was, 0 as it was
    bool operator==(const Piece& o) const { return item == o.item; }
};
using Look = std::vector<Piece>;

bool install();
bool others();  // whether the rest of the story can be dressed too
Look pieces(const Ped& ped);  // empty when the game can't be read
int ours(const Look& look);   // which costume, -1 none
// Over what they have on, it hides the rest. Every frame until true: it is loaded and was put on.
bool put(const Ped& ped, int costume, bool ask);
#ifdef JOJO_DEV
int test(const Ped& ped, uint32_t item, uint8_t* key);
#endif
void off(const Ped& ped, uint32_t item);
Look strip(const Ped& ped, const Look& now, int costume, bool over);  // what would stick out of it, returns what went. OVER: it was put on over them
bool give(const Ped& ped, const Piece& piece);  // something of their own back

}  // namespace dress
