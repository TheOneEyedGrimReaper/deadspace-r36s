// SPDX-License-Identifier: MIT
// Minimal SDL2 launcher scaffold for the PortMaster Linux handheld port.
// This does not run the game yet; it validates data presence, checks the
// Xperia Play .so hash, and opens an SDL window + GL context so further work
// can hook in.
//
// Next milestones (not implemented here):
//  - Replace Vita platform calls with SDL2/POSIX abstractions
//  - Supply GL/EGL context + entry points to the Android .so
//  - Bridge input/audio to the game’s expected JNI/Android interfaces

#include <SDL.h>
#include <SDL_opengl.h>

#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sha1.h"
#include "platform.h"
#include "gl_context.h"
#include "input.h"
#include "game_loader.h"

static const char *kExpectedSha1 = "0ED42B611415015807F759EC9B5457857143CE39";

static int sha1_file_hex(const char *path, char *out_hex, size_t out_size) {
    if (out_size < SHA1_BLOCK_SIZE * 2 + 1) {
        return -1;
    }

    FILE *fp = fopen(path, "rb");
    if (!fp) {
        fprintf(stderr, "[portmaster] Failed to open %s: %s\n", path, strerror(errno));
        return -1;
    }

    SHA1_CTX ctx;
    sha1_init(&ctx);

    unsigned char buffer[4096];
    size_t read_bytes;
    while ((read_bytes = fread(buffer, 1, sizeof(buffer), fp)) > 0) {
        sha1_update(&ctx, buffer, read_bytes);
    }

    fclose(fp);

    unsigned char hash[SHA1_BLOCK_SIZE];
    sha1_final(&ctx, hash);

    for (int i = 0; i < SHA1_BLOCK_SIZE; ++i) {
        sprintf(out_hex + (i * 2), "%02X", hash[i]);
    }
    out_hex[SHA1_BLOCK_SIZE * 2] = '\0';

    return 0;
}

static const char *get_data_root(void) {
    return pm_get_data_root();
}

static bool ensure_data_valid(char *resolved_so_path, size_t resolved_so_path_size) {
    const char *data_root = get_data_root();
    snprintf(resolved_so_path, resolved_so_path_size, "%s/lib/armeabi/libEAMGameDeadSpace.so", data_root);

    char sha1_hex[SHA1_BLOCK_SIZE * 2 + 1];
    if (sha1_file_hex(resolved_so_path, sha1_hex, sizeof(sha1_hex)) != 0) {
        fatal_error("[portmaster] Missing or unreadable game binary at %s. Set DEADSPACE_DATA_PATH to your assets folder.",
                    resolved_so_path);
        return false;
    }

    if (strcmp(sha1_hex, kExpectedSha1) != 0) {
        fatal_error("[portmaster] Invalid libEAMGameDeadSpace.so hash. Expected %s, got %s.",
                    kExpectedSha1, sha1_hex);
        return false;
    }

    debugPrintf("[portmaster] Found valid game binary at %s\n", resolved_so_path);
    return true;
}

static bool sdl_bootstrap(void) {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER) != 0) {
        fprintf(stderr, "[portmaster] SDL_Init failed: %s\n", SDL_GetError());
        return false;
    }

    SDL_SetHint(SDL_HINT_VIDEO_ALLOW_SCREENSAVER, "1");
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    return true;
}

int main(int argc, char **argv) {
    (void)argc;
    (void)argv;

    char so_path[1024];
    if (!ensure_data_valid(so_path, sizeof(so_path))) {
        return EXIT_FAILURE;
    }

    if (!sdl_bootstrap()) {
        return EXIT_FAILURE;
    }

    SDL_Window *window = SDL_CreateWindow(
            "Dead Space (PortMaster scaffold)",
            SDL_WINDOWPOS_CENTERED,
            SDL_WINDOWPOS_CENTERED,
            1280,
            720,
            SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    if (!window) {
        fprintf(stderr, "[portmaster] Failed to create SDL window: %s\n", SDL_GetError());
        SDL_Quit();
        return EXIT_FAILURE;
    }

    PMGLContext *gl = pm_gl_create(window);
    if (!gl) {
        SDL_DestroyWindow(window);
        SDL_Quit();
        return EXIT_FAILURE;
    }

    pm_input_init();

    bool quit = false;
    bool attempted_load = false;
    while (!quit) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                quit = true;
            }
            pm_input_handle_event(&event);
        }

        if (!attempted_load) {
            attempted_load = true;
            (void)pm_game_load(so_path, window, gl);
        }

        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        pm_gl_swap(window);
        SDL_Delay(16);
    }

    pm_gl_destroy(window, gl);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return EXIT_SUCCESS;
}
