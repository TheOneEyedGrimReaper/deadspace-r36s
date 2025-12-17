// SPDX-License-Identifier: MIT
#pragma once

#include <SDL.h>

typedef struct {
    SDL_GLContext ctx;
    int width;
    int height;
} PMGLContext;

// Creates an SDL window + GL context targeting GLES2-style defaults.
// Returns NULL on failure.
PMGLContext *pm_gl_create(SDL_Window *window);

// Destroys the GL context.
void pm_gl_destroy(SDL_Window *window, PMGLContext *gl);

// Swaps the buffers after rendering.
void pm_gl_swap(SDL_Window *window);

