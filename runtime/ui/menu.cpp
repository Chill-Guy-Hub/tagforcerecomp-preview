#ifdef __linux__
#include "menu.h"
#include "dark_ui.h"
#include <SDL_video.h>
bool video_toggle_fullscreen(SDL_Window* window) {
    if (!window) return false;
    auto mode = SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN ? 0u : unsigned(SDL_WINDOW_FULLSCREEN_DESKTOP);
    return SDL_SetWindowFullscreen(window, mode) == 0;
}
VideoCommand video_menu(SDL_Window* window) {
    const bool full = window && (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN);
    const char* buttons[] = {"Resume", full ? "Windowed" : "Fullscreen", "Quit"};
    switch (dark::prompt(window, "Tag Force Recomp", "Display and session", buttons, 3)) {
        case 1: return VideoCommand::fullscreen;
        case 2: return VideoCommand::quit;
        default: return VideoCommand::resume;
    }
}
#else
/* Dark Windows theme for the game window and the launcher (title bar, dialog boxes). The window has no menu bar: everything that was in it
 * (graphics, mods, cheats, controls...) lives in the launcher, and the F-keys / in-game combos stay (hotkeys.h). */
#include <windows.h>
#include "dark_ui.h"
#include "menu.h"

static bool g_dark;
void menu_dark_init(void) {
    HMODULE ux = LoadLibraryW(L"uxtheme.dll"); if (!ux) return;
    typedef int (WINAPI *SetMode)(int); typedef void (WINAPI *Flush)(void);
    SetMode setmode = (SetMode)(void *)GetProcAddress(ux, MAKEINTRESOURCEA(135)); Flush flush = (Flush)(void *)GetProcAddress(ux, MAKEINTRESOURCEA(136));
    if (!setmode) return;
    setmode(2);   /* ForceDark */
    if (flush) flush();
    g_dark = true;
}
void menu_dark_window(HWND h) {
    if (!g_dark) return;
    HMODULE ux = LoadLibraryW(L"uxtheme.dll");
    typedef BOOL (WINAPI *Allow)(HWND, BOOL);
    if (ux) if (Allow a = (Allow)(void *)GetProcAddress(ux, MAKEINTRESOURCEA(133))) a(h, TRUE);
    dark::title_bar(h);
    SetWindowPos(h, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
}
#endif
