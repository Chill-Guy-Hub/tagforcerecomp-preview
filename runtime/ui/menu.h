#pragma once
#ifdef __linux__
struct SDL_Window;
enum class VideoCommand { resume, fullscreen, quit };
VideoCommand video_menu(SDL_Window* window);
bool video_toggle_fullscreen(SDL_Window* window);
#else
/* Dark Windows theme (menu.cpp). */
#pragma once
#include <windows.h>
void menu_dark_init(void);                 /* before creating windows and dialogs */
void menu_dark_window(HWND h);             /* dark title bar */
#endif
