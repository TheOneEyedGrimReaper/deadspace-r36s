// SPDX-License-Identifier: MIT
#pragma once

#include <stdbool.h>

// Minimal platform helpers for the PortMaster Linux scaffold.

// Printf-style logging helpers.
void debugPrintf(const char *fmt, ...);
void fatal_error(const char *fmt, ...);

// Filesystem helpers.
bool file_exists(const char *path);

// Path helpers.
const char *pm_get_data_root(void);

