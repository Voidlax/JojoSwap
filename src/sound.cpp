#include "sound.h"

#include <xaudio2.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iterator>
#include <vector>

namespace sound {
namespace {

struct Playing {
    IXAudio2SourceVoice* voice = nullptr;
    std::vector<char> data;
    V3 at;
    float gain = 1;
    double from = 0, long_ = 0, fades = 0, over = 0.25;
    int id = -1;
};

constexpr int kMost = 8;
constexpr float kNearby = 6;
constexpr double kRetry = 5, kStill = 0.4;
constexpr WAVEFORMATEX kFormat{WAVE_FORMAT_PCM, 1, 48000, 96000, 2, 16, 0};

double clock() { return GetTickCount64() / 1000.0; }

struct Lost : IXAudio2EngineCallback {
    std::atomic<bool> is = false, still = false;
    std::atomic<double> seen = 0;
    IXAudio2MasteringVoice* out = nullptr;
    void STDMETHODCALLTYPE OnCriticalError(HRESULT) override { is = true; }
    void STDMETHODCALLTYPE OnProcessingPassStart() override {
        if (!still && clock() - seen > kStill) still = true, out->SetVolume(0);  // paused
    }
    void STDMETHODCALLTYPE OnProcessingPassEnd() override {}
} g_lost;  // headphones gone and nothing else to play on

IXAudio2* g_audio = nullptr;
IXAudio2MasteringVoice* g_out = nullptr;
Playing g_playing[kMost];
Ears g_ears;
int g_next = 0;
float g_volume = 1;
double g_tried = 0;

bool busy(const Playing& p) {
    XAUDIO2_VOICE_STATE s{};
    if (!p.voice) return false;
    p.voice->GetState(&s, XAUDIO2_VOICE_NOSAMPLESPLAYED);
    return s.BuffersQueued > 0;
}
void stop(Playing& p) {
    if (p.voice) p.voice->DestroyVoice();  // waits until nothing reads the data any more
    p.voice = nullptr, p.id = -1;
}
void place(Playing& p) {
    const Mix m = heard(g_ears, p.at, kNearby);
    const float g = p.gain * (p.fades > 0 ? std::max(0.0f, 1 - static_cast<float>((clock() - p.fades) / p.over)) : 1);
    const float both[2] = {m.left * g, m.right * g};
    p.voice->SetOutputMatrix(g_out, 1, 2, both);
}
Playing* find(int which) {
    for (Playing& p : g_playing) if (which >= 0 && p.id == which) return &p;
    return nullptr;
}

}  // namespace

Mix heard(const Ears& ears, V3 at, float nearby) {
    const V3 way = at - ears.at;
    const float d = len(way);
    if (d > nearby * 16) return {0, 0};
    const float loud = (d <= nearby ? 1 : nearby / d) * (1 - smooth((d / nearby - 10) / 6));
    const float side = d > 0.3f ? dot(way, ears.right) / d * std::min(1.0f, d / 2) : 0;
    const float a = (side * 0.6f + 1) * kPi / 4;  // never all in one ear
    return {loud * std::cos(a), loud * std::sin(a)};
}

bool install() {
    if (g_audio) return true;
    g_tried = clock(), g_lost.is = false;
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (FAILED(XAudio2Create(&g_audio))) return g_audio = nullptr, false;
    if (FAILED(g_audio->CreateMasteringVoice(&g_out, 2, 48000))) return uninstall(), false;
    g_lost.seen = clock(), g_lost.still = false, g_lost.out = g_out;
    g_out->SetVolume(g_volume);
    g_audio->RegisterForCallbacks(&g_lost);
    return true;
}
void uninstall() {
    quiet();
    if (g_audio) g_audio->UnregisterForCallbacks(&g_lost);
    if (g_out) g_out->DestroyVoice(), g_out = nullptr;
    if (g_audio) g_audio->Release(), g_audio = nullptr;
}
void quiet() { for (Playing& p : g_playing) stop(p); }
void volume(float all) {
    g_volume = std::clamp(all, 0.0f, 1.0f);
    if (g_out && !g_lost.still) g_out->SetVolume(g_volume);
}

void listen(const Ears& ears) {
    g_ears = ears, g_lost.seen = clock();
    if (g_lost.still.exchange(false) && g_out) g_out->SetVolume(g_volume);
    if (g_lost.is) uninstall(), g_lost.is = false, g_tried = clock();
    if (!g_audio && clock() - g_tried > kRetry) install();
    for (Playing& p : g_playing) {
        if (!p.voice) continue;
        if (!busy(p) || clock() - p.from > p.long_ + 1 || (p.fades > 0 && clock() - p.fades > p.over)) stop(p);
        else place(p);
    }
}

int play(const std::wstring& file, V3 at, float gain) {
    Playing* p = nullptr;
    for (Playing& x : g_playing) if (!x.voice) p = &x;
    if (!g_audio || !p) return -1;
    std::ifstream in(file, std::ios::binary);
    p->data.assign(std::istreambuf_iterator<char>(in), {});
    if (p->data.size() < 48 || memcmp(p->data.data(), "RIFF", 4)) return -1;
    size_t from = 0;
    uint32_t size = 0;
    for (size_t i = 12; i + 8 <= p->data.size();) {
        uint32_t n;
        memcpy(&n, &p->data[i + 4], 4);
        if (!memcmp(&p->data[i], "data", 4)) { from = i + 8, size = static_cast<uint32_t>(std::min<size_t>(n, p->data.size() - from)) & ~1u; break; }
        i += 8 + size_t(n) + (n & 1);
    }
    if (!size || FAILED(g_audio->CreateSourceVoice(&p->voice, &kFormat))) return p->voice = nullptr, -1;
    p->at = at, p->gain = gain, p->from = clock(), p->long_ = size / 96000.0, p->fades = 0, p->id = g_next++;
    place(*p);
    XAUDIO2_BUFFER b{};
    b.Flags = XAUDIO2_END_OF_STREAM, b.AudioBytes = size, b.pAudioData = reinterpret_cast<const BYTE*>(&p->data[from]);
    if (FAILED(p->voice->SubmitSourceBuffer(&b)) || FAILED(p->voice->Start())) return stop(*p), -1;
    return p->id;
}
void move(int which, V3 at) { if (Playing* p = find(which)) p->at = at; }
float left(int which) {
    const Playing* p = find(which);
    return p && p->fades <= 0 ? static_cast<float>(std::max(0.0, p->from + p->long_ - clock())) : 0;
}
void fade(int which, double over) { if (Playing* p = find(which); p && p->fades <= 0) p->fades = clock(), p->over = over; }

}  // namespace sound
