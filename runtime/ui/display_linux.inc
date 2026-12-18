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
#include <SDL_messagebox.h>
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
/* Unattended replay hooks, matching the Windows runtime's test variables:
 * AUTO_PRESS_FILE=<session .inputs> or AUTO_PRESS="frame:hexmask,..." script the buttons,
 * EXIT_FRAME=n quits at frame n and SNAP_FRAME="n,..." writes $SNAP_DIR/snap_<n>.bmp (default gen/)
 * from the emulated framebuffer, without the overlay, regardless of fast-forward presentation skips. */
struct ReplayHooks {
    std::vector<std::pair<uint64_t, uint32_t>> script;
    std::vector<uint64_t> snapshots;
    size_t next = 0;
    uint32_t mask = 0;
    uint64_t exit_frame = 0;
    bool scripted = false;
    ReplayHooks() {
        std::string text;
        if (const char* file = getenv("AUTO_PRESS_FILE")) {
            if (FILE* in = fopen(file, "rb")) {
                int ch;
                while ((ch = fgetc(in)) != EOF) text += (char)ch;
                fclose(in);
            }
            scripted = true;
        } else if (const char* inline_script = getenv("AUTO_PRESS")) { text = inline_script; scripted = true; }
        const char* cursor = text.c_str();
        while (*cursor) {
            char* end;
            const unsigned long long frame = strtoull(cursor, &end, 10);
            if (*end != ':') break;
            const unsigned long bits = strtoul(end + 1, &end, 16);
            script.push_back({frame, (uint32_t)bits});
            while (*end == ',' || *end == ' ' || *end == '\n' || *end == '\r') ++end;
            cursor = end;
        }
        if (const char* limit = getenv("EXIT_FRAME")) exit_frame = strtoull(limit, nullptr, 10);
        if (const char* list = getenv("SNAP_FRAME")) {
            const char* p = list;
            while (*p) {
                char* end;
                snapshots.push_back(strtoull(p, &end, 10));
                if (end == p) { snapshots.pop_back(); break; }
                p = *end == ',' ? end + 1 : end;
            }
        }
    }
    uint32_t buttons_at(uint64_t frame) {
        while (next < script.size() && script[next].first <= frame) mask = script[next++].second;
        return mask;
    }
    bool wants_snapshot(uint64_t frame) const {
        for (uint64_t wanted : snapshots) if (wanted == frame) return true;
        return false;
    }
};
ReplayHooks& replay_hooks() { static ReplayHooks hooks; return hooks; }
void write_snapshot(uint64_t frame, uint32_t base, uint32_t row_pixels, uint32_t pixel_format) {
    const char* dir = getenv("SNAP_DIR");
    char name[600];
    snprintf(name, sizeof name, "%s/snap_%llu.bmp", dir ? dir : "gen", (unsigned long long)frame);
    FILE* out = fopen(name, "wb");
    if (!out) { fprintf(stderr, "[display] cannot write %s\n", name); return; }
    const uint32_t w = 480, h = 272, data = w * h * 3;
    unsigned char head[54] = {'B', 'M'};
    auto put32 = [&](int at, uint32_t v) { for (int i = 0; i < 4; ++i) head[at + i] = (v >> (8 * i)) & 255; };
    put32(2, 54 + data); put32(10, 54); put32(14, 40); put32(18, w); put32(22, h);
    head[26] = 1; head[28] = 24; put32(34, data);
    fwrite(head, 1, 54, out);
    const unsigned bytes = pixel_format == 3 ? 4 : 2;
    std::vector<unsigned char> line(w * 3);
    for (int y = (int)h - 1; y >= 0; --y) {
        for (unsigned x = 0; x < w; ++x) {
            uint32_t value = 0;
            if (base) memcpy(&value, mem_ptr(base + (y * row_pixels + x) * bytes), bytes);
            const uint32_t rgb = base ? to8888(value, pixel_format) : 0;
            line[x * 3] = rgb & 255; line[x * 3 + 1] = (rgb >> 8) & 255; line[x * 3 + 2] = (rgb >> 16) & 255;
        }
        fwrite(line.data(), 1, line.size(), out);
    }
    fclose(out);
    fprintf(stderr, "[snap] frame %llu -> %s\n", (unsigned long long)frame, name);
}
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
/* Yes/No question from other modules (e.g. the title menu's quit prompt). TF_CONFIRM_AUTO=0|1 answers
 * without a dialog for unattended replays; otherwise ask through SDL, and answer No if no dialog is possible. */
bool display_confirm(const wchar_t* text) {
    if (const char* automatic = getenv("TF_CONFIRM_AUTO")) return atoi(automatic) != 0;
    if (getenv("TF_NO_DIALOG")) return false;
    static const SDL_MessageBoxButtonData buttons_yes_no[] = {
        {SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 0, "No"}, {SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 1, "Yes"}};
    std::string message = to_utf8(text);
    SDL_MessageBoxData box = {SDL_MESSAGEBOX_INFORMATION, window, "Tag Force Recomp", message.c_str(), 2, buttons_yes_no, nullptr};
    int chosen = 0;
    return SDL_ShowMessageBox(&box, &chosen) == 0 && chosen == 1;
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
    auto& hooks = replay_hooks();
    buttons = ctl_active() ? ctl_buttons() : hooks.scripted ? hooks.buttons_at(frames) : text_input_in_game() ? 0 :
        bindings::keyboard() | bindings::generic_gamepad(bindings::poll_generic(window));
    diag_record_buttons(frames, buttons);
    g_diag_frames = ++frames;
    if (hooks.wants_snapshot(frames)) write_snapshot(frames, address, stride, format);
    if (hooks.exit_frame && frames >= hooks.exit_frame) display_quit();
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

