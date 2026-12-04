// General's Language row and Add Disc... (docs/port/DISCS.md, "Several discs"). The row offers every language of
// every release Holyland knows, each a release's disc in one language: English twice, the North American disc's and
// the European one's (their flags tell them apart). A language is dimmed unless its disc is the one played or one the
// player added that is still where it was (port/disc_list.hpp). Choosing one takes effect at the next start: the
// settings' language, and for another release's language, launcher.json's "disc"; Restart Now starts again on it.
//
// Add Disc... opens the system's file chooser; the disc chosen is checked as the launcher checks one
// (port/disc_check.hpp) and joins the list, its languages offered at once. The game's thread; the chooser answers on
// SDL's, and its answer is taken each picture (disc_choice_poll).
#pragma once

#include <span>

#include "settings_rows.hpp"

namespace ui {

// The row's choices, one a release's language; their values are only for the functions below
std::span<const Choice> language_choices();
// The choice's disc is the one played or an added one that is there
bool language_available(int value);
// The choice for the next start: at first the language played on this disc
int language_chosen();
void language_choose(int value);
// The choice's flag (a menu file: "flag_uk.rgba"), or nullptr
const char *language_flag(int value);
// The choice is not what plays now (and the command line did not fix the language): Restart Now shows
bool language_waits();
// "From the next start. Now: ..." while it waits; nullptr otherwise
const char *language_note();
// Starts again in the choice, on its disc. Does not return.
void language_restart();

// Add Disc...: opens the system's file chooser over the game's window (nothing when one is open)
void add_disc();
// What the last disc chosen did ("Disc added: ..." or why not), for the row's note; nullptr before any
const char *add_disc_note();
// Takes the chooser's answer when it came: the disc checked and added. Each picture, while the menu shows.
void disc_choice_poll();

} // namespace ui
