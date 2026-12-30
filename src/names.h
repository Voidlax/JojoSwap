// Jason reads Jotaro, Lucia reads DIO, Cal reads Kakyoin and so on, wherever the game shows its own text.
#pragma once
#include <windows.h>
#include <string>

namespace names {
const char* card(const char* text);  // the rewritten mission card, null when it isnt one
bool swap(const char* text, std::string* out);  // false when neither is in there
bool install(HMODULE module);
void on(bool yes, bool cast);
int asked();  // how often the game looked a text up
int count();  // different texts changed so far
}  // namespace names
