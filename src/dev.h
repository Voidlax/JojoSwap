// Commands from JojoSwap-dev.txt, only in the dev build.
#pragma once
#include "main.h"
namespace dev {
#ifdef JOJO_DEV
void step(HMODULE module, const Ped& me, double t);
#else
inline void step(HMODULE, const Ped&, double) {}
#endif
}  // namespace dev
