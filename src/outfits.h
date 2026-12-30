// Ours in the wardrobes, every one next to the jackets.
#pragma once
#include "main.h"
#include "closet.h"
#include "kits.h"

namespace outfits {

int who(const Ped& ped);                  // kits::Who, -1 somebody else
void install(HMODULE module);
void tick(const Ped& player, int who, double t);
bool ready(int who);                      // all in there
const closet::Owned* worn(const std::vector<closet::Owned>& all);  // the one the wardrobe says is on
int kept(int who);                        // the costume they were left in, -1 their own clothes, -2 never chosen
void keep(int who, int costume);
const char* trouble();

}  // namespace outfits
