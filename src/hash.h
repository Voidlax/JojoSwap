#pragma once
#include <cstdint>

constexpr uint32_t joaat(const char* s) {
    uint32_t h = 0;
    for (; *s; s++) h += static_cast<uint8_t>(*s >= 'A' && *s <= 'Z' ? *s + 32 : *s), h += h << 10, h ^= h >> 6;
    h += h << 3, h ^= h >> 11;
    return h + (h << 15);
}
// the number GET_PED_BONE_INDEX takes for a bone
constexpr int tagOf(const char* name) {
    uint32_t h = 0;
    for (; *name; name++) {
        h = (h << 4) + static_cast<uint8_t>(*name >= 'a' && *name <= 'z' ? *name - 32 : *name);
        const uint32_t top = h & 0xF0000000u;
        h = (h ^ (top >> 24)) & ~top;
    }
    return static_cast<int>(h % 0xFE8F + 0x170);
}
