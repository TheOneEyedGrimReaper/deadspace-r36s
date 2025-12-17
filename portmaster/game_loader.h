// SPDX-License-Identifier: MIT
#pragma once

#include <stdbool.h>

struct SDL_Window;
typedef struct PMGLContext PMGLContext;

// Entry point for bootstrapping the Android .so on Linux handhelds.
// Currently a stub; will be expanded to load/relocate the ARMv6 binary and
// wire JNI/Android shims once the platform layer is ready.
bool pm_game_load(const char *so_path, struct SDL_Window *window, PMGLContext *gl);

