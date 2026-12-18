#include "input_bindings.h"
#include "text_input.h"
#include "linux_overlay.h"
#include "hle.h"
#include "gfx.h"
#include "gpu.h"
#include "modbox.h"
#include "ctl.h"
#include "pacing.h"
#include "imgio.h"
#include <SDL_render.h>
#include "menu.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

extern "C" int SDL_InitSubSystem(Uint32);
extern "C" void SDL_QuitSubSystem(Uint32);
extern volatile uint64_t g_diag_frames;
void audio_out_shutdown();
void audio_out_speed(int);
void diag_flush();
void diag_record_buttons(uint64_t, uint32_t);
int plugin_toggle_by_key(int);
namespace {
constexpr Uint32 subsystems = 0x20 | 0x200; // SDL video and joystick
SDL_Window* window;
bool vulkan_active;
SDL_Renderer* renderer;
SDL_Texture* texture;
uint32_t address, stride = 512, format = 3, buttons;
uint64_t frames;
linux_overlay::FrameCycle cycle;
inline bool toggle_key(int key, bool shift) {
    return key == SDLK_PLUS || key == SDLK_KP_PLUS || (shift && key == SDLK_EQUALS);
}


std::string title = "Tag Force Recomp";
std::vector<uint32_t> pixels(480 * 272);
void close_video() {
    bindings::close_generic();
#ifndef TF_LINUX_SOFTWARE
    if (vulkan_active) gpu_release_swapchain();
    vulkan_active = false;
#endif
    if (texture) SDL_DestroyTexture(texture);
    if (renderer) SDL_DestroyRenderer(renderer);
    if (window) SDL_DestroyWindow(window);
    texture = nullptr; renderer = nullptr; window = nullptr;
    SDL_QuitSubSystem(subsystems);
}
}
bool linux_video_open() {
    if (window) return vulkan_active || texture != nullptr;
    if (SDL_InitSubSystem(subsystems) != 0) return false;
#ifndef TF_LINUX_SOFTWARE
    if (g_gfx.renderer == GFX_RENDER_VULKAN) {
        window = SDL_CreateWindow(title.c_str(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                  960, 544, SDL_WINDOW_RESIZABLE | SDL_WINDOW_VULKAN);
        g_gpu_lost = false;
        if (window && gpu_select(GFX_RENDER_VULKAN) && gpu_init(window)) {
            vulkan_active = true;
            return true;
        }
        if (window) SDL_DestroyWindow(window);
        window = nullptr;
        fprintf(stderr, "[display] Vulkan unavailable, falling back to SDL\n");
    }
#endif
    g_gfx.renderer = GFX_RENDER_SOFTWARE;
    window = SDL_CreateWindow(title.c_str(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                              960, 544, SDL_WINDOW_RESIZABLE);
    if (window) renderer = SDL_CreateRenderer(window, -1, 0);
    if (renderer) texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB888,
                                               SDL_TEXTUREACCESS_STREAMING, 480, 272);
    if (!texture) { close_video(); return false; }
    SDL_RenderSetLogicalSize(renderer, 480, 272);
    return true;
}
void linux_video_close() { close_video(); }
bool linux_video_present(const uint32_t* rgb) {
#ifndef TF_LINUX_SOFTWARE
    if (vulkan_active && rgb) {
        gpu_present_pixels(rgb, 480, 272);
        if (!g_gpu_lost) return true;
        close_video();
        g_gfx.renderer = GFX_RENDER_SOFTWARE;
        if (!linux_video_open()) return false;
    }
#endif
    if (!texture || !rgb || SDL_UpdateTexture(texture, nullptr, rgb, 480 * 4)) return false;
    if (SDL_RenderClear(renderer) || SDL_RenderCopy(renderer, texture, nullptr, nullptr)) return false;
    SDL_RenderPresent(renderer);
    return true;
}
#ifndef TF_LINUX_SOFTWARE
uint64_t linux_vulkan_presents();
#endif
int linux_video_probe(bool require_vulkan) {
    g_gfx.renderer = require_vulkan ? GFX_RENDER_VULKAN : GFX_RENDER_SOFTWARE;
    if (!linux_video_open()) { fprintf(stderr, "%s\n", SDL_GetError()); return 1; }
    bool ok = !require_vulkan || vulkan_active;
#ifndef TF_LINUX_SOFTWARE
    const auto initial = linux_vulkan_presents();
#endif
    for (unsigned i = 0; ok && i < 8; ++i) {
        SDL_PumpEvents();
        std::fill(pixels.begin(), pixels.end(), 0x112233u + i * 0x080808u);
        ok = linux_video_present(pixels.data()) && (!require_vulkan || vulkan_active);
    }
#ifndef TF_LINUX_SOFTWARE
    if (require_vulkan) {
        const auto count = linux_vulkan_presents() - initial;
        fprintf(stderr, "[display] Vulkan accepted %llu/8 frames\n", (unsigned long long)count);
        ok = ok && count == 8;
    }
#endif
    fprintf(stderr, "[display] %s probe %s\n", require_vulkan ? "Vulkan" : "SDL", ok ? "passed" : "failed");
    linux_video_close();
    return ok ? 0 : 1;
}
void display_init() {
    gfx_load();
    if (!linux_video_open()) {
        fprintf(stderr, "[display] %s\n", SDL_GetError());
        diag_flush();
        std::exit(1);
    }
}
void display_set_frame(uint32_t addr, uint32_t pitch, uint32_t fmt) {
    address = addr; stride = pitch ? pitch : 512; format = fmt;
}
uint64_t display_frames() { return frames; }
uint32_t display_buttons() { return buttons; }
uint32_t display_analog() { return ctl_active() ? ctl_analog() : 0x8080; }
bool display_mouse_menus() { return false; }
void display_set_speed(int speed) { cycle.set(speed); audio_out_speed(cycle.speed); }
void display_notify(const char* msg) {
    fprintf(stderr, "[display] %s\n", msg);
    if (window) SDL_SetWindowTitle(window, msg);
}
void display_set_iso(const char* path) {
    if (path && *path) title = std::filesystem::path(path).filename().string();
    if (window) SDL_SetWindowTitle(window, title.c_str());
}
void display_set_data(const wchar_t* path) { display_set_iso(to_utf8(path).c_str()); }
void display_quit() {
    audio_out_shutdown();
    close_video();
    diag_flush();
    std::exit(0);
}
bool hotkey_reserved(int vk) { return vk == 122 || vk == 121 || vk == 27; }
void display_request_renderer(int renderer_id) {
    if (renderer_id != GFX_RENDER_VULKAN && renderer_id != GFX_RENDER_SOFTWARE) return;
    if (window && vulkan_active == (renderer_id == GFX_RENDER_VULKAN)) return;
    close_video();
    g_gfx.renderer = renderer_id;
    if (!linux_video_open()) { display_notify(SDL_GetError()); display_quit(); }
}
void display_capture_event(const char* tag) {
    fprintf(stderr, "[display] frame %llu: %s\n", (unsigned long long)frames, tag);
}
void display_seq_present(int fb, int tag) {
    if (getenv("TF_FRAME_TRACE")) fprintf(stderr, "[display] fb=%d tag=%d\n", fb, tag);
}
void display_present() {
    if (ctl_active() && ctl_frame(frames)) display_quit();
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) display_quit();
        if (event.type == SDL_TEXTINPUT && text_input_in_game())
            for (wchar_t ch : to_wide(event.text.text)) text_input_key(0x102, ch);
        if (event.type != SDL_KEYDOWN) continue;
        auto key = event.key.keysym.sym;
        if (text_input_in_game()) {
            if (key == SDLK_BACKSPACE) text_input_key(0x102, 8);
            else if (key == SDLK_RETURN && (event.key.keysym.mod & KMOD_CTRL)) text_input_finish(true);
            else if (key == SDLK_ESCAPE || key == SDLK_RETURN) text_input_key(0x100, key);
            continue;
        }
        if (event.key.repeat) continue;
        if (toggle_key(key, event.key.keysym.mod & KMOD_SHIFT)) {
            display_set_speed(cycle.next_speed());
            continue;
        }
        if (key == SDLK_ESCAPE) display_quit();
        if (key == SDLK_F10) {
            auto command = video_menu(window);
            if (command == VideoCommand::quit) display_quit();
            if (command == VideoCommand::fullscreen) video_toggle_fullscreen(window);
        } else if (key == SDLK_F11) video_toggle_fullscreen(window);
        else if (key >= SDLK_F1 && key <= SDLK_F12) plugin_toggle_by_key(112 + key - SDLK_F1);
    }
    buttons = ctl_active() ? ctl_buttons() : text_input_in_game() ? 0 :
        bindings::keyboard() | bindings::generic_gamepad(bindings::poll_generic(window));
    diag_record_buttons(frames, buttons);
    g_diag_frames = ++frames;
    static const auto interval = pace_ticks(1001.0 / 60.0);
    if (!getenv("NO_PACE")) pace_wait_until(cycle.schedule(pace_now(), interval));
    if (!cycle.present(text_input_in_game(), pace_now(), interval)) return;
    if ((address || text_input_in_game()) && !g_ctl_nodraw) {
        if (!address) std::fill(pixels.begin(), pixels.end(), 0);
        else for (unsigned y = 0; y < 272; ++y) for (unsigned x = 0; x < 480; ++x) {
            unsigned bytes = format == 3 ? 4 : 2;
            uint32_t value = 0;
            memcpy(&value, mem_ptr(address + (y * stride + x) * bytes), bytes);
            pixels[y * 480 + x] = to8888(value, format);
        }
        if (const auto* overlay = modbox_pixels(frames)) {
            for (int y=0; y<272; ++y) for (int x=0; x<480; ++x) {
                const auto p = overlay[(4*y+2)*GPU_OVW + 4*x+2];
                const unsigned a = p >> 24;
                if (!a) continue;
                auto& rgb = pixels[y*480+x];
                auto blend = [&](unsigned src, unsigned dst) {
                    return ((src & 255)*a + (dst & 255)*(255-a) + 127)/255;
                };
                rgb = (blend(p,rgb>>16)<<16) | (blend(p>>8,rgb>>8)<<8) | blend(p>>16,rgb);
            }
        }
        linux_overlay::Canvas{pixels.data()}.draw(cycle.speed);
        if (!linux_video_present(pixels.data())) display_notify(SDL_GetError());
    }
}

