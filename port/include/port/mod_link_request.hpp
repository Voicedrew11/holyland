// A link from the mods site handed from the launcher to the game (docs/port/MODS.md, "Installing from the mods site").
// The system gives holyland://install/<id> to the launcher (launcher/platform.h, register_mod_links). The launcher
// puts it in <data folder>/mod-link.txt and, unless a game is running, starts the game as it always does. The game's
// menu takes the link, at its start or within a second while it runs, and opens the Mods tab on that mod
// (port/include/port/mod_link.hpp). C++17. Any thread.
#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

namespace port {

// The link put where the game takes it (replacing one waiting); false when it could not be written
bool mod_link_request_put(const std::filesystem::path &data_folder, std::string_view link);

// The link waiting, read and removed; nullopt when there is none, or it is older than ten minutes (the game it was for
// never started: removed too)
std::optional<std::string> mod_link_request_take(const std::filesystem::path &data_folder);

// The game says it runs, for as long as its process does: a lock on <data folder>/game.running, which the system lets
// go of when the process ends, however it ends. Kept once had (asking again is then free); false when another process
// holds it or it could not be taken, and it may be asked for again later.
bool game_running_claim(const std::filesystem::path &data_folder);

// Another process holds that claim (asked by the launcher)
bool game_running(const std::filesystem::path &data_folder);

} // namespace port
