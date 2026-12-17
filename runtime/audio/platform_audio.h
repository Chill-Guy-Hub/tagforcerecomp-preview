#pragma once
#include <cstdint>
#include <memory>

namespace tf::platform {

// Native stereo float output. The callback runs on the audio thread, receives
// interleaved frames and must fill the entire buffer. stop() waits for it.
class AudioDevice {
public:
    using Render = void (*)(void*, float*, uint32_t frames, uint32_t rate);
    AudioDevice();
    ~AudioDevice();
    AudioDevice(const AudioDevice&) = delete;
    AudioDevice& operator=(const AudioDevice&) = delete;
    bool start(uint32_t rate, uint16_t period_frames, Render render, void* context);
    void stop();
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace tf::platform
