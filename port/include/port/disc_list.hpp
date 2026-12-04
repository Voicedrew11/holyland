// The discs the player added (docs/port/DISCS.md, "Several discs"), kept in the data folder's launcher.json: "discs",
// each a path with its release and languages, beside "disc", the one played. A disc is remembered where it is, never
// copied: it must still be there when it is played. One disc a release: adding another copy of a release replaces it.
//
// The launcher adds the disc it is given or shown and plays "disc"; the game's Language row (General) offers every
// language of every disc in the list and adds one (Add Disc...), and choosing another release's language writes
// "disc" for the next start. launcher.json's other keys are the launcher's and are kept. Any thread; no state.
#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace port {

struct KnownDisc {
    std::string path;       // as added (UTF-8): an image (.iso, .chd) or an extracted disc's folder
    std::string serial;     // its release's: "SLES-50920"
    unsigned languages = 0; // the languages its archives hold: 1u << DiscLanguage each
};

struct DiscList {
    std::vector<KnownDisc> discs;
    std::string playing; // "disc": the one to play ("" none chosen)
};

// launcher.json's text read; missing parts, or text that is not JSON: an empty list. Entries without a path or serial
// are left out.
DiscList disc_list_parse(std::string_view launcher_json);

// launcher.json's text (old: "" for none) with "discs" and "disc" set from the list, its other keys kept; nullopt when
// the old text is not JSON (the file is left as it is)
std::optional<std::string> disc_list_written(std::string_view old_json, const DiscList &list);

// The list with `disc` in it: last, or in the place of the disc of the same release
DiscList disc_list_with(DiscList list, const KnownDisc &disc);

// The list's disc of a release, or nullptr
const KnownDisc *disc_list_release(const DiscList &list, std::string_view serial);

// launcher.json in the data folder read (missing: an empty list), and written whole then put in place (false: not
// written, said in the log)
DiscList disc_list_load(const std::filesystem::path &data_folder);
bool disc_list_save(const std::filesystem::path &data_folder, const DiscList &list);

} // namespace port
