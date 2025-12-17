// SPDX-License-Identifier: MIT
#include "game_loader.h"

#include "platform.h"

#include <SDL.h>

// Placeholder: this will become the glue that loads the Android ARMv6 .so,
// resolves symbols, and bridges JNI/Android calls to SDL-backed subsystems.
bool pm_game_load(const char *so_path, SDL_Window *window, PMGLContext *gl) {
    (void)so_path;
    (void)window;
    (void)gl;
    debugPrintf("[portmaster] pm_game_load stub invoked. Game loading not implemented yet.\n");
    return false;
}

