/* Restarting the game (port/include/port/game_restart.h) */
#include "port/game_restart.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <unistd.h>
#endif

#include "port/exit_codes.h"
#include "port/mod_api.h"
#include "port/platform.h"
#include "port/settings.h"

#ifdef _WIN32

/* this program again, with its own command line, then this one ends: 0 when it could not be started */
static int start_again(void) {
    wchar_t program[32768];
    DWORD length = GetModuleFileNameW(NULL, program, sizeof(program) / sizeof(program[0]));
    if (length == 0 || length >= sizeof(program) / sizeof(program[0])) {
        return 0;
    }
    const wchar_t *line = GetCommandLineW();
    size_t size = wcslen(line) + 1;
    wchar_t *copy = malloc(size * sizeof(wchar_t)); /* (CreateProcessW may write to it) */
    if (copy == NULL) {
        return 0;
    }
    memcpy(copy, line, size * sizeof(wchar_t));
    STARTUPINFOW startup;
    PROCESS_INFORMATION process;
    memset(&startup, 0, sizeof(startup));
    startup.cb = sizeof(startup);
    BOOL started = CreateProcessW(program, copy, NULL, NULL, FALSE, 0, NULL, NULL, &startup, &process);
    free(copy);
    if (!started) {
        fprintf(stderr, "[restart] cannot start the game again (error %lu)\n", (unsigned long)GetLastError());
        return 0;
    }
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    exit(0);
}

#else

/* this process made the program again, with its command line from /proc/self/cmdline: 0 when it could not be */
static int start_again(void) {
    static char line[65536];
    static char *argv[1024];
    FILE *file = fopen("/proc/self/cmdline", "rb");
    if (file == NULL) {
        return 0;
    }
    size_t size = fread(line, 1, sizeof(line) - 1, file);
    fclose(file);
    if (size == 0 || size >= sizeof(line) - 1) {
        return 0; /* (nothing, or longer than kept here) */
    }
    line[size] = 0;
    size_t count = 0;
    for (size_t at = 0; at < size && count + 1 < sizeof(argv) / sizeof(argv[0]); at += strlen(line + at) + 1) {
        argv[count++] = line + at;
    }
    argv[count] = NULL;
    fflush(NULL);
    execv("/proc/self/exe", argv); /* (the lock on game.running is let go: its file is closed on exec) */
    fprintf(stderr, "[restart] cannot start the game again\n");
    return 0;
}

#endif

void port_game_restart_on_disc(const char *path) {
    /* (the launcher reads launcher.json's "disc", which the caller wrote; a start of its own takes this) */
#ifdef _WIN32
    if (!SetEnvironmentVariableA("KF4_DISC_CHOSEN", path)) {
        fprintf(stderr, "[restart] cannot set KF4_DISC_CHOSEN (error %lu)\n", (unsigned long)GetLastError());
    }
#else
    if (setenv("KF4_DISC_CHOSEN", path, 1) != 0) {
        fprintf(stderr, "[restart] cannot set KF4_DISC_CHOSEN\n");
    }
#endif
    fprintf(stderr, "[restart] on the disc %s\n", path);
    port_game_restart();
}

void port_game_restart(void) {
    port_settings_save();
    port_event("restart");
    const char *launcher = getenv("KF4_LAUNCHER");
    if (launcher != NULL && strcmp(launcher, "1") == 0) {
        fprintf(stderr, "[restart] the launcher starts the game again\n");
        fflush(NULL);
        exit(PORT_EXIT_RESTART);
    }
    fprintf(stderr, "[restart] starting the game again\n");
    port_mod_plugins_shutdown(); /* (exec runs no atexit: the plugins save now) */
    start_again();
    exit(0);
}
