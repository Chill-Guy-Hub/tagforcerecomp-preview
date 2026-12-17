#include "platform_audio.h"
#include "util.h"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <thread>
#include <vector>

// The device and mixer are tested with generated tones; no runtime content
// or game data is needed.
void audio_out_init(void);
void audio_out_shutdown(void);
void audio_out_mix(uint64_t*, const int16_t*, uint32_t, bool, int, int);
double audio_out_dump(const wchar_t*);
uint64_t k_now_us(void) { return 0; }
volatile uint64_t g_diag_frames = 0;

namespace {
using namespace std::chrono_literals;
struct Counters {
    std::atomic<unsigned> calls{0};
    std::atomic<bool> bad{false};
};

void render(void* context, float* samples, uint32_t frames, uint32_t rate) {
    auto& c = *static_cast<Counters*>(context);
    if (!frames || rate != 48000) c.bad = true;
    for (uint32_t i = 0; i < frames * 2; ++i) samples[i] = 0.125f;
    ++c.calls;
}

bool check(bool value, const char* message) {
    if (!value) std::fprintf(stderr, "FAIL: %s\n", message);
    return value;
}

bool wait_for_calls(const Counters& c, unsigned at_least) {
    const auto deadline = std::chrono::steady_clock::now() + 3s;
    while (c.calls < at_least && std::chrono::steady_clock::now() < deadline)
        std::this_thread::sleep_for(10ms);
    return c.calls >= at_least && !c.bad;
}
}

int main() {
    setenv("SDL_AUDIODRIVER", "dummy", 1);
    tf::platform::AudioDevice device;
    Counters c;
    const char* configured = std::getenv("TF_SDL2_LIBRARY");
    const bool had_override = configured != nullptr;
    const std::string configured_path = configured ? configured : "";
    setenv("TF_SDL2_LIBRARY", "/__tf_audio_missing__/libSDL2.so", 1);
    const bool missing_rejected = !device.start(48000, 512, render, &c);
    if (had_override) setenv("TF_SDL2_LIBRARY", configured_path.c_str(), 1);
    else unsetenv("TF_SDL2_LIBRARY");
    if (!check(missing_rejected && c.calls == 0, "missing library fails cleanly") ||
        !check(!device.start(0, 512, render, &c), "reject invalid rate") ||
        !check(!device.start(48000, 123, render, &c), "reject invalid period") ||
        !check(!device.start(48000, 512, nullptr, &c), "reject null callback") ||
        !check(device.start(48000, 512, render, &c), "open SDL2 dummy audio") ||
        !check(!device.start(48000, 512, render, &c), "reject second active device") ||
        !check(wait_for_calls(c, 4), "real SDL callbacks running")) return 1;
    device.stop();
    const auto stopped = c.calls.load();
    std::this_thread::sleep_for(60ms);
    if (!check(c.calls == stopped, "no callbacks after stop") ||
        !check(device.start(48000, 512, render, &c), "restart after stop") ||
        !check(wait_for_calls(c, stopped + 4), "callbacks after restart")) return 1;
    device.stop();
    device.stop();

    // Exercise the real common audio path using only a synthetic PCM source.
    audio_out_init();
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto wav = std::filesystem::temp_directory_path() /
        ("tf-audio-test-" + std::to_string(stamp) + ".wav");
    const auto wide = to_wide(wav.string());
    std::vector<int16_t> pcm(4096 * 2, 8192);
    uint64_t cursor = 0;
    audio_out_mix(&cursor, pcm.data(), 4096, true, 32768, 32768);
    bool nonzero = false, header = false;
    const auto deadline = std::chrono::steady_clock::now() + 3s;
    while (!nonzero && std::chrono::steady_clock::now() < deadline) {
        std::this_thread::sleep_for(20ms);
        if (audio_out_dump(wide.c_str()) <= 0) continue;
        std::ifstream in(wav, std::ios::binary);
        const std::string bytes{std::istreambuf_iterator<char>(in), {}};
        header = bytes.size() > 44 && bytes.compare(0, 4, "RIFF") == 0 &&
                 bytes.compare(8, 4, "WAVE") == 0 && bytes.compare(36, 4, "data") == 0;
        if (header) nonzero = bytes.find_first_not_of('\0', 44) != std::string::npos;
    }
    audio_out_shutdown();
    std::error_code ec;
    std::filesystem::remove(wav, ec);
    if (!check(cursor > 4096, "common mixer accepted samples") ||
        !check(header, "common audio history has WAV header") ||
        !check(nonzero, "common mixer delivered non-silent generated samples")) return 1;
    std::puts("SDL2 native audio and common mixer checks passed");
    return 0;
}
