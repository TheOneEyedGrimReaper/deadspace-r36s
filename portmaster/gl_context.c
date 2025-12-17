// SPDX-License-Identifier: MIT
#include "gl_context.h"

#include <SDL_opengl.h>
#include <stdio.h>
#include <stdlib.h>

PMGLContext *pm_gl_create(SDL_Window *window) {
    // Prefer GLES2-compatible context attributes.
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);

    SDL_GLContext ctx = SDL_GL_CreateContext(window);
    if (!ctx) {
        fprintf(stderr, "[portmaster] SDL_GL_CreateContext failed: %s\n", SDL_GetError());
        return NULL;
    }

    if (SDL_GL_MakeCurrent(window, ctx) != 0) {
        fprintf(stderr, "[portmaster] SDL_GL_MakeCurrent failed: %s\n", SDL_GetError());
        SDL_GL_DeleteContext(ctx);
        return NULL;
    }

    SDL_GL_SetSwapInterval(1);

    PMGLContext *gl = calloc(1, sizeof(PMGLContext));
    gl->ctx = ctx;
    SDL_GetWindowSize(window, &gl->width, &gl->height);
    glViewport(0, 0, gl->width, gl->height);
    return gl;
}

void pm_gl_destroy(SDL_Window *window, PMGLContext *gl) {
    if (!gl) return;
    SDL_GL_MakeCurrent(window, NULL);
    SDL_GL_DeleteContext(gl->ctx);
    free(gl);
}

void pm_gl_swap(SDL_Window *window) {
    SDL_GL_SwapWindow(window);
}

