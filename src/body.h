// Keeps the right costume on both of them, whatever the game dresses them in.
#pragma once
#include "main.h"
#include "settings.h"

namespace body {

struct Scene {
    Ped me{};
    int who = -1;       // who is played
    bool story = false; // a cutscene, a fade, a switch
};

void step(const Scene& scene, const Settings& set, double t);
void forget();                          // lets go of everybody, as they are
void undress();                         // and gives them their own clothes back
Ped other();                            // the one of them who isn't played, if near
int on(int slot);                       // the costume, slot 0 the player, 1 the other one, -1 none
bool menu();                            // at a wardrobe
void pretend(const Ped& ped, int who);  // for the dev build

}  // namespace body
