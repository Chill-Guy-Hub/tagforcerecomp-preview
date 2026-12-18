#include "input_bindings.h"
#include "text_input.h"
#include "linux_overlay.h"
#include <vector>
#include "imgio.h"
#include "modbox.h"
#include <cstdio>
#include <unistd.h>
bool linux_video_open();
bool linux_video_present(const uint32_t*);
void linux_video_close();
bool gfx_scale_rgb(const uint32_t*, int, int, uint32_t*, int, int);
bool font_hd_glyph(uint32_t, int*, int*, int*, std::vector<uint8_t>*);

int main() {
    setenv("SDL_VIDEODRIVER", "dummy", 1);
    setenv("SDL_RENDER_DRIVER", "software", 1);
    setenv("SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS", "1", 1);
    if (!linux_video_open()) { fprintf(stderr, "%s\n", SDL_GetError()); return 1; }
    std::vector<uint32_t> rgb(480 * 272);
    const uint32_t source[4] = {0xff0000, 0x00ff00, 0x0000ff, 0xffffff};
    if (!gfx_scale_rgb(source, 2, 2, rgb.data(), 480, 272) || rgb.front() == rgb.back()) return 2;
    if (!linux_video_present(rgb.data())) return 3;
    int index = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, 2, 8, 1);
    if (index < 0) return 4;
    SDL_Joystick* stick = SDL_JoystickOpen(index);
    if (!stick || SDL_JoystickSetVirtualButton(stick, 0, 1) ||
        SDL_JoystickSetVirtualHat(stick, 0, SDL_HAT_LEFT)) return 5;
    auto state = bindings::poll_generic(nullptr);
    if (!state.connected || !state.buttons[0] || !(state.directions & 4)) return 6;
    bindings::close_generic();
    SDL_JoystickClose(stick);
    SDL_JoystickDetachVirtual(index);
    text_input_begin(L"Test", L"old", 2);
    for (auto c : {L'a', L'b', L'c'}) text_input_key(0x102, c);
    text_input_finish(true);
    std::wstring result;
    if (text_input_poll(&result) != 2 || result != L"ab") return 7;
    linux_overlay::FrameCycle cycle;
    for (int expected : {2, 4, 8, 16, 1, 2, 4, 8, 16, 1}) {
        cycle.set(cycle.next_speed());
        if (cycle.speed != expected) return 13;
        int shown = 0;
        for (int i=0; i<960; ++i) shown += cycle.present(false);
        if (shown != 960 / expected || !cycle.present(true)) return 14;
    }
    text_input_begin(L"Name", L"", 12);
    for (auto c : std::wstring(L"Raffaele+")) text_input_key(0x102, c);
    linux_overlay::Canvas{rgb.data()}.draw(4);
    bool ink = false;
    for (int y=117; y<155; ++y) for (int x=66; x<125; ++x)
        ink |= rgb[y*480+x] != 0x091323;
    text_input_key(0x100, 13);
    if (!ink || text_input_poll(&result) != 2 || result != L"Raffaele+") return 15;
    int baseline = 8 + linux_overlay::atlas_ascent(20, 6);
    for (auto c : std::wstring(L"gjpqy")) {
        const auto& g = linux_overlay::glyph(c, 21);
        if (!g.h || baseline - g.top + g.h > 29) return 16;
    }
    int w, h, top;
    std::vector<uint8_t> glyph;
    if (!font_hd_glyph('A', &w, &h, &top, &glyph) || glyph.size() != size_t(w*h)) return 8;
    modbox_panel(5, 0, L"Panel", {L"Test"});
    if (!modbox_pixels(5) || modbox_pixels(10)) return 10;
    auto image = std::filesystem::temp_directory_path() / ("tf-frame-" + std::to_string(getpid()) + ".png");
    std::vector<uint32_t> decoded;
    if (!img_save_png(image.c_str(), 480, 272, rgb.data())) return 11;
    bool ok = img_load(image.c_str(), &w, &h, decoded);
    std::filesystem::remove(image);
    if (!ok || w != 480 || h != 272 || decoded != rgb) return 12;
    linux_video_close();
    if (!linux_video_open() || !linux_video_present(rgb.data())) return 9;
    linux_video_close();
    puts("Linux SDL video, joystick, text and font checks passed");
}
