// Is this the player's King's Field IV disc (docs/port/LAUNCHER.md, "The disc")? The same files the game requires
// (port/platform/disc.c: SYSTEM.CNF and a data archive), read from an .iso or .chd with the game's own readers
// (port/platform/disc_image.c, iso9660.c) or from an extracted disc's folder, plus the release SYSTEM.CNF boots: one
// of port/disc_release.h's (the North American, European and Japanese ones). The launcher checks the disc it is given;
// the game checks one the player adds (General, Add Disc...). Any thread; no state.
#pragma once

#include <filesystem>
#include <string>
#include <string_view>

namespace port {

enum class DiscVerdict {
    ok,
    missing,       // no such file or folder
    unreadable,    // not an ISO 9660 image, or a broken one
    not_kf4,       // no SYSTEM.CNF or data archive
    other_release, // King's Field IV, but a release Holyland does not know (port/disc_release.h)
};

struct DiscCheck {
    DiscVerdict verdict = DiscVerdict::missing;
    std::string message;    // for the player, a sentence a line (translated where shown); "" when ok
    std::string boot;       // what SYSTEM.CNF boots ("SLUS_203.18"), when read
    std::string serial;     // the release's ("SLUS-20318"), when ok
    unsigned languages = 0; // the languages its archives hold (1u << DiscLanguage each), when ok
};

// An .iso or .chd (port/disc_image.h), or a folder (or a file in it, such as its SYSTEM.CNF: the folder is meant)
DiscCheck check_disc(const std::filesystem::path &path);

// The verdict from what was found on the disc: SYSTEM.CNF's text ("" when missing) and the languages of its data
// archives (0: none; DATA\KF4.DAT, or the European release's DATA\KF4_ENG.DAT and the others: port/disc_release.h).
// Separate from the reading, for the tests.
DiscCheck judge_disc(std::string_view system_cnf, unsigned archive_languages);

// the folder check_disc means by `path` (a file in an extracted disc means its folder)
std::filesystem::path disc_meant(const std::filesystem::path &path);

} // namespace port
