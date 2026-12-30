// a stand-in for the game: its memory, the odd function in it, and the natives
#pragma once
#include <cstdio>
#include <cstring>
#include <functional>
#include <map>
#include <string>
#include <vector>
#include "main.h"
#include "natives.h"

namespace fake {
inline int bad = 0;
inline void check(bool ok, const std::string& what) { printf("%s %s\n", ok ? "ok  " : "FAIL", what.c_str()), bad += !ok; }
constexpr size_t kSize = 0xAC00000;
inline uint8_t* game = static_cast<uint8_t*>(VirtualAlloc(nullptr, kSize, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE));
inline uint32_t version = 1794606036;
inline std::string log;

struct Args {
    uint64_t a[24] = {};
    int n = 0;
    Entity entity(int i) const { return {a[i], a[i + 1]}; }
    int num(int i) const { return static_cast<int>(a[i]); }
    float real(int i) const { float v; memcpy(&v, &a[i], 4); return v; }
    Vector3 vec(int i) const { Vector3 v; memcpy(&v, &a[i], 16); return v; }
};
struct Ret {
    uint64_t r[4] = {};
    Ret() = default;
    Ret(int v) { r[0] = static_cast<uint32_t>(v); }
    Ret(uint64_t v) { r[0] = v; }
    Ret(float v) { memcpy(r, &v, 4); }
    Ret(const Vector3& v) { memcpy(r, &v, 16); }
    Ret(const Entity& v) { memcpy(r, &v, 16); }
};
inline std::map<uint64_t, std::function<Ret(const Args&)>> natives;
inline std::map<uint64_t, int> calls;
inline uint64_t id;
inline Args args;
inline Ret ret;

// FIRST is what the mod looks for, UNDO puts the stack back before FN runs
inline void function(size_t at, const std::vector<uint8_t>& first, const std::vector<uint8_t>& undo, const void* fn) {
    std::vector<uint8_t> code = first;
    code.insert(code.end(), undo.begin(), undo.end());
    if (fn) {
        code.insert(code.end(), {0x48, 0xB8});
        const auto* p = reinterpret_cast<const uint8_t*>(&fn);
        code.insert(code.end(), p, p + 8);
        code.insert(code.end(), {0xFF, 0xE0});
    }
    memcpy(game + at, code.data(), code.size());
}
}  // namespace fake

extern "C" {
void nativeInit(uint64_t n) { fake::id = n, fake::args = {}; }
void nativePush64(uint64_t c) { if (fake::args.n < 24) fake::args.a[fake::args.n++] = c; }
uint64_t* nativeCall() {
    const fake::Args a = fake::args;
    const uint64_t id = fake::id;
    fake::calls[id]++;
    const auto it = fake::natives.find(id);
    fake::ret = it == fake::natives.end() ? fake::Ret{} : it->second(a);
    return fake::ret.r;
}
uint32_t getGameVersion() { return fake::version; }
void* getGameImage(size_t* size) { *size = fake::kSize; return fake::game; }
void logLine(const char* s) { fake::log += s, fake::log += "\n"; }
}
