#include "platform_audio.h"
#include "platform_library.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>

namespace tf::platform {

#if (defined(__linux__) || defined(__APPLE__)) && !defined(__EMSCRIPTEN__)
namespace {
// Minimal SDL2 public C ABI used for optional runtime loading. No SDL headers
// or linker dependency are needed by the Windows build. See SDL_audio.h:
// https://wiki.libsdl.org/SDL2/SDL_AudioSpec
// https://wiki.libsdl.org/SDL2/SDL_OpenAudioDevice
struct AudioSpec {
    int frequency;
    uint16_t format;
    uint8_t channels, silence;
    uint16_t samples, padding;
    uint32_t size;
    void (*callback)(void*, uint8_t*, int);
    void* userdata;
};
constexpr uint32_t audio_subsystem = 0x10;
constexpr uint16_t float32_le = 0x8120, float32_be = 0x9120;
uint16_t native_float_format() {
    const uint16_t one = 1;
    return *reinterpret_cast<const unsigned char*>(&one) ? float32_le : float32_be;
}
static_assert(sizeof(float) == 4 && std::numeric_limits<float>::is_iec559,
              "SDL float32 requires IEEE binary32");
}

struct AudioDevice::Impl {
    Library library;
    int (*init)(uint32_t) = nullptr;
    void (*quit)(uint32_t) = nullptr;
    uint32_t (*open)(const char*, int, const AudioSpec*, AudioSpec*, int) = nullptr;
    void (*pause)(uint32_t, int) = nullptr;
    void (*close)(uint32_t) = nullptr;
    const char* (*error)() = nullptr;
    bool initialized = false;
    uint32_t device = 0, rate = 0;
    Render render = nullptr;
    void* context = nullptr;

    ~Impl() {
        // SDL_CloseAudioDevice waits until the callback has stopped.
        if (device) close(device);
        if (initialized) quit(audio_subsystem);
    }

    bool load() {
        if (const char* path = std::getenv("TF_SDL2_LIBRARY")) {
            if (!library.open(std::filesystem::u8path(path))) return false;
        } else {
#ifdef __APPLE__
            if (!library.open("libSDL2-2.0.0.dylib") &&
                !library.open("libSDL2.dylib")) return false;
#else
            if (!library.open("libSDL2-2.0.so.0") &&
                !library.open("libSDL2.so")) return false;
#endif
        }
#define SDL_SYMBOL(field, name) \
        field = reinterpret_cast<decltype(field)>(library.symbol(name)); \
        if (!field) return false
        SDL_SYMBOL(init, "SDL_InitSubSystem");
        SDL_SYMBOL(quit, "SDL_QuitSubSystem");
        SDL_SYMBOL(open, "SDL_OpenAudioDevice");
        SDL_SYMBOL(pause, "SDL_PauseAudioDevice");
        SDL_SYMBOL(close, "SDL_CloseAudioDevice");
        SDL_SYMBOL(error, "SDL_GetError");
#undef SDL_SYMBOL
        return true;
    }

    static void callback(void* opaque, uint8_t* output, int bytes) noexcept {
        auto& self = *static_cast<Impl*>(opaque);
        if (bytes <= 0) return;
        constexpr int frame_bytes = 2 * sizeof(float);
        if (bytes % frame_bytes) {
            std::memset(output, 0, static_cast<size_t>(bytes));
            return;
        }
        try {
            self.render(self.context, reinterpret_cast<float*>(output),
                        static_cast<uint32_t>(bytes / frame_bytes), self.rate);
        } catch (...) {
            // Never unwind an exception through SDL's C callback.
            std::memset(output, 0, static_cast<size_t>(bytes));
        }
    }
};

AudioDevice::AudioDevice() = default;
AudioDevice::~AudioDevice() = default;

bool AudioDevice::start(uint32_t rate, uint16_t period_frames, Render render, void* context) {
    if (impl_ || !render || !rate || rate > 192000 || !period_frames ||
        (period_frames & (period_frames - 1))) return false;
    auto next = std::make_unique<Impl>();
    if (!next->load()) {
        std::fprintf(stderr, "[audio] SDL2 library unavailable or incompatible\n");
        return false;
    }
    if (next->init(audio_subsystem) != 0) {
        std::fprintf(stderr, "[audio] SDL2 initialization failed: %s\n", next->error());
        return false;
    }
    next->initialized = true;
    next->render = render;
    next->context = context;
    AudioSpec requested{}, obtained{};
    requested.frequency = static_cast<int>(rate);
    requested.format = native_float_format();
    requested.channels = 2;
    requested.samples = period_frames;
    requested.callback = Impl::callback;
    requested.userdata = next.get();
    // Disallow format/frequency/channel changes: SDL handles any conversion
    // required by the actual device, keeping the callback contract stable.
    next->device = next->open(nullptr, 0, &requested, &obtained, 0);
    if (!next->device) {
        std::fprintf(stderr, "[audio] SDL2 device open failed: %s\n", next->error());
        return false;
    }
    if (obtained.frequency != requested.frequency ||
        obtained.format != requested.format || obtained.channels != 2) return false;
    next->rate = static_cast<uint32_t>(obtained.frequency);
    std::fprintf(stderr, "[audio] SDL2: %u Hz stereo float, %u frames per period\n",
                 next->rate, static_cast<unsigned>(obtained.samples));
    impl_ = std::move(next);
    impl_->pause(impl_->device, 0);
    return true;
}

void AudioDevice::stop() { impl_.reset(); }

#else
// The Windows runtime retains WASAPI/waveOut; the browser needs its own
// audio backend. No SDL2 dependency on those targets.
struct AudioDevice::Impl {};
AudioDevice::AudioDevice() = default;
AudioDevice::~AudioDevice() = default;
bool AudioDevice::start(uint32_t, uint16_t, Render, void*) { return false; }
void AudioDevice::stop() {}
#endif

} // namespace tf::platform
