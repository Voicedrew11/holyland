/* Restarting the game (the Mods tab's Restart Holyland?: port/ui/mods_rows.cpp). Started by the launcher
   (KF4_LAUNCHER=1 in its environment), the game exits with PORT_EXIT_RESTART and the launcher starts it again with the
   same disc and options, its log and crash page as for any start. Started any other way, it starts itself again:
   the same program and command line (on Linux in the same process, by exec). The settings are saved first; play
   since the last save is not. The game's thread. */
#ifndef PORT_GAME_RESTART_H
#define PORT_GAME_RESTART_H

#ifdef __cplusplus
extern "C" {
#endif

/* Does not return; if the game cannot start itself again it exits, as when the window is closed */
void port_game_restart(void) __attribute__((noreturn));

#ifdef __cplusplus
}
#endif

#endif
