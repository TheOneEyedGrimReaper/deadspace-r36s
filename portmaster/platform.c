// SPDX-License-Identifier: MIT
#include "platform.h"

#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static const char *kEnvDataPath = "DEADSPACE_DATA_PATH";
static const char *kDefaultDataRoot = "./assets";

void debugPrintf(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vfprintf(stdout, fmt, args);
    va_end(args);
}

void fatal_error(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vfprintf(stderr, fmt, args);
    va_end(args);
    fputc('\n', stderr);
    exit(EXIT_FAILURE);
}

bool file_exists(const char *path) {
    struct stat st;
    return stat(path, &st) == 0;
}

const char *pm_get_data_root(void) {
    const char *env = getenv(kEnvDataPath);
    if (env && env[0] != '\0') {
        return env;
    }
    return kDefaultDataRoot;
}

