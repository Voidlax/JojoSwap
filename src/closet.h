// The wardrobe of whoever is played: what is in it, what of it is on.
#pragma once
#include "main.h"

#include <array>
#include <cstdint>
#include <vector>

namespace closet {

struct Owned {
    uint32_t item = 0, slot = 0;
    std::array<uint64_t, 2> id{};
    bool worn = false;
};

bool install();
std::vector<Owned> all(const Ped& player);
bool wear(const Ped& player, const Owned& piece, const std::vector<uint32_t>& keep = {});  // as the game does it at a wardrobe
void mark(const Ped& player, const Owned& piece);  // worn as far as the wardrobe knows, nothing is put on
bool dress(const Ped& player, std::vector<uint32_t> items, bool worn);  // all at once, made anew by the game. worn: what the wardrobe says is on as well

}  // namespace closet
