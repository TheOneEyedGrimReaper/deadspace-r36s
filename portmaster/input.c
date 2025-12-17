// SPDX-License-Identifier: MIT
#include "input.h"

#include <stdio.h>

static void log_controller(int index, SDL_GameController *ctl) {
    const char *name = SDL_GameControllerName(ctl);
    printf("[portmaster][input] Controller %d opened: %s\n", index, name ? name : "(unknown)");
}

void pm_input_init(void) {
    int num_joysticks = SDL_NumJoysticks();
    for (int i = 0; i < num_joysticks; ++i) {
        if (!SDL_IsGameController(i)) {
            continue;
        }
        SDL_GameController *ctl = SDL_GameControllerOpen(i);
        if (ctl) {
            log_controller(i, ctl);
        }
    }
}

void pm_input_handle_event(const SDL_Event *event) {
    switch (event->type) {
        case SDL_CONTROLLERDEVICEADDED: {
            SDL_GameController *ctl = SDL_GameControllerOpen(event->cdevice.which);
            if (ctl) log_controller(event->cdevice.which, ctl);
            break;
        }
        case SDL_CONTROLLERDEVICEREMOVED: {
            SDL_GameController *ctl = SDL_GameControllerFromInstanceID(event->cdevice.which);
            if (ctl) {
                printf("[portmaster][input] Controller disconnected: %d\n", event->cdevice.which);
                SDL_GameControllerClose(ctl);
            }
            break;
        }
        default:
            break;
    }
}

