// General's Language row and Add Disc... (disc_choice.hpp)
#include "disc_choice.hpp"

#include <SDL3/SDL.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

#include "port/disc_check.hpp"
#include "port/disc_list.hpp"

extern "C" {
#include "port/data_dir.h"
#include "port/disc_release.h"
#include "port/game_restart.h"
#include "port/own_text.h"
#include "port/platform.h"
#include "port/settings.h"
}

namespace ui {

namespace fs = std::filesystem;

namespace {

// ---- The choices: a release's disc in one language ------------------------------------------------------------------
int value_of(int release, DiscLanguage language) {
    return release * DISC_LANGUAGE_COUNT + language;
}
int release_of(int value) {
    return value / DISC_LANGUAGE_COUNT;
}
DiscLanguage language_of(int value) {
    return DiscLanguage(value % DISC_LANGUAGE_COUNT);
}

struct Choices {
    std::vector<Choice> items;
    Choices() {
        for (int r = 0; r < disc_release_count(); r++)
            for (int l = 0; l < DISC_LANGUAGE_COUNT; l++)
                if (disc_release_at(r)->languages >> l & 1u)
                    items.push_back({disc_language_name(DiscLanguage(l)), value_of(r, DiscLanguage(l))});
    }
};

const Choices &choices() {
    static const Choices made;
    return made;
}

// the release played (the table's index), or -1 for one not in it
int playing_release() {
    const char *serial = port_disc_info()->serial;
    for (int r = 0; serial != nullptr && r < disc_release_count(); r++)
        if (std::strcmp(disc_release_at(r)->serial, serial) == 0)
            return r;
    return -1;
}

int playing_value() {
    return value_of(playing_release(), DiscLanguage(port_disc_info()->language));
}

// paths to and from UTF-8 text (C++20's u8string is char8_t's)
fs::path utf8_path(const std::string &text) {
    return fs::path(std::u8string(text.begin(), text.end()));
}
std::string utf8(const fs::path &path) {
    std::u8string text = path.u8string();
    return std::string(text.begin(), text.end());
}

// ---- The discs the player added ---------------------------------------------------------------------------------------
struct Discs {
    port::DiscList list;
    std::vector<bool> there; // by the list's order: the path is there now
    bool read = false;
};
Discs discs;

fs::path data_folder() {
    const char *data = port_data_dir();
    return data != nullptr ? utf8_path(data) : fs::path();
}

void look_at_discs() {
    discs.there.clear();
    for (const port::KnownDisc &disc : discs.list.discs) {
        std::error_code error;
        discs.there.push_back(fs::exists(utf8_path(disc.path), error));
    }
}

void read_discs() {
    if (discs.read)
        return;
    discs.read = true;
    fs::path folder = data_folder();
    if (!folder.empty())
        discs.list = port::disc_list_load(folder);
    look_at_discs();
}

// the disc played, as the list keeps one (its whole path)
port::KnownDisc playing_disc() {
    std::error_code error;
    fs::path path = port::disc_meant(fs::absolute(utf8_path(port_options.disc ? port_options.disc : ""), error));
    const PortDiscInfo *info = port_disc_info();
    return {utf8(path), info->serial ? info->serial : "", info->languages};
}

// the list written with the disc played in it, and `playing` as the one for the next start
void save_discs(const std::string &playing) {
    fs::path folder = data_folder();
    if (folder.empty())
        return;
    port::KnownDisc current = playing_disc();
    if (playing_release() >= 0 && !port::disc_list_release(discs.list, current.serial))
        discs.list = port::disc_list_with(std::move(discs.list), current);
    discs.list.playing = playing;
    port::disc_list_save(folder, discs.list);
    look_at_discs();
}

// the added disc of a release that is there, or nullptr
const port::KnownDisc *disc_there(int release) {
    const DiscRelease *r = disc_release_at(release);
    for (size_t i = 0; r != nullptr && i < discs.list.discs.size(); i++)
        if (discs.list.discs[i].serial == r->serial && discs.there[i])
            return &discs.list.discs[i];
    return nullptr;
}

// ---- The choice for the next start ------------------------------------------------------------------------------------
std::optional<int> chosen; // (none yet: the settings' language on this disc)

// ---- Add Disc... ------------------------------------------------------------------------------------------------------
// The system file chooser's answer, from SDL's callback (which may come on another thread)
struct ChooserAnswer {
    std::mutex mutex;
    bool open = false;
    std::optional<std::string> file;
    bool failed = false;
};
ChooserAnswer answer; // (lives to the program's end: SDL may answer at any time)
std::string added_note;

void SDLCALL chooser_done(void *userdata, const char *const *files, int) {
    auto *given = static_cast<ChooserAnswer *>(userdata);
    std::lock_guard<std::mutex> lock(given->mutex);
    given->open = false;
    if (files == nullptr)
        given->failed = true;
    else if (files[0] != nullptr)
        given->file = files[0];
}

// (in the language played; the words are the tables', which last, as SDL may read them until it answers)
const SDL_DialogFileFilter *disc_filters() {
    static const SDL_DialogFileFilter filters[] = {{port_own_text("Disc images"), "iso;chd;cnf"},
                                                   {port_own_text("All files"), "*"}};
    return filters;
}

// the first line of a check's message: its sentence (the lines under it are details, a path or a code)
std::string first_line(const std::string &message) {
    return message.substr(0, message.find('\n'));
}

void take_disc(const fs::path &path) {
    port::DiscCheck check = port::check_disc(path);
    std::fprintf(stderr, "[discs] %s: %s\n", utf8(path).c_str(),
                 check.verdict == port::DiscVerdict::ok ? check.serial.c_str() : check.message.c_str());
    if (check.verdict != port::DiscVerdict::ok) {
        added_note = port_own_text(first_line(check.message).c_str());
        return;
    }
    std::error_code error;
    port::KnownDisc disc = {utf8(port::disc_meant(fs::absolute(path, error))), check.serial, check.languages};
    discs.list = port::disc_list_with(std::move(discs.list), disc);
    std::string playing = discs.list.playing;
    save_discs(playing.empty() ? playing_disc().path : playing);
    added_note = port_own_text("Disc added: its languages can be chosen above.");
}

} // namespace

std::span<const Choice> language_choices() {
    return choices().items;
}

bool language_available(int value) {
    if (release_of(value) == playing_release())
        return true;
    read_discs();
    return disc_there(release_of(value)) != nullptr;
}

int language_chosen() {
    if (chosen)
        return *chosen;
    DiscLanguage language;
    if (disc_language_from_code(port_settings.language, &language) && (port_disc_info()->languages >> language & 1u))
        return value_of(playing_release(), language);
    return playing_value();
}

void language_choose(int value) {
    if (!language_available(value))
        return;
    chosen = value;
    std::snprintf(port_settings.language, sizeof(port_settings.language), "%s",
                  disc_language_code(language_of(value)));
    port_settings_changed();
    read_discs();
    const port::KnownDisc *disc = release_of(value) == playing_release() ? nullptr : disc_there(release_of(value));
    std::string next = disc != nullptr ? disc->path : playing_disc().path;
    if (next != discs.list.playing)
        save_discs(next); // (the launcher plays it from the next start)
}

const char *language_flag(int value) {
    static const char *const flags[] = {
        nullptr,        // English: the release's
        "flag_fr.rgba", // French
        "flag_de.rgba", // German
        "flag_it.rgba", // Italian
        "flag_es.rgba", // Spanish
        "flag_jp.rgba", // Japanese
    };
    static_assert(sizeof(flags) / sizeof(flags[0]) == DISC_LANGUAGE_COUNT);
    const DiscRelease *release = disc_release_at(release_of(value));
    if (release == nullptr)
        return nullptr;
    if (language_of(value) != DISC_LANGUAGE_ENGLISH)
        return flags[language_of(value)];
    return std::strcmp(release->region, "European") == 0 ? "flag_uk.rgba" : "flag_us.rgba";
}

bool language_waits() {
    return port_options.language_forced == 0 && language_chosen() != playing_value();
}

const char *language_note() {
    if (!language_waits())
        return nullptr;
    // another release: which disc plays next (the two Englishes have one name)
    static const struct {
        const char *serial;
        const char *note;
    } other_discs[] = {
        {"SLUS-20318", OWN_WORD("From the next start, on the North American disc.")},
        {"SLES-50920", OWN_WORD("From the next start, on the European disc.")},
        {"SLPS-25057", OWN_WORD("From the next start, on the Japanese disc.")},
    };
    const DiscRelease *next = disc_release_at(release_of(language_chosen()));
    if (next != nullptr && release_of(language_chosen()) != playing_release()) {
        for (const auto &other : other_discs)
            if (std::strcmp(other.serial, next->serial) == 0)
                return port_own_text(other.note);
    }
    static char note[96];
    std::snprintf(note, sizeof(note), port_own_text("From the next start. Now: %s."),
                  disc_language_name(DiscLanguage(port_disc_info()->language)));
    return note;
}

void language_restart() {
    int value = language_chosen();
    const port::KnownDisc *disc = release_of(value) == playing_release() ? nullptr : disc_there(release_of(value));
    if (disc != nullptr)
        port_game_restart_on_disc(disc->path.c_str()); // (does not return)
    port_game_restart();
}

void add_disc() {
    {
        std::lock_guard<std::mutex> lock(answer.mutex);
        if (answer.open)
            return;
        answer.open = true;
    }
    // (tests: KF4_ADD_DISC_FILE answers in the chooser's place, as if that file was chosen)
    if (const char *given = std::getenv("KF4_ADD_DISC_FILE"); given != nullptr && given[0] != 0) {
        const char *const files[] = {given, nullptr};
        chooser_done(&answer, files, 0);
        return;
    }
    fs::path start = playing_disc().path.empty() ? fs::path() : utf8_path(playing_disc().path).parent_path();
    std::string location = start.empty() ? std::string() : utf8(start);
    // (unlocked: where SDL answers at once, on this thread, the callback takes the lock)
    SDL_ShowOpenFileDialog(&chooser_done, &answer, static_cast<SDL_Window *>(port_video_window()), disc_filters(), 2,
                           location.empty() ? nullptr : location.c_str(), false);
}

const char *add_disc_note() {
    return added_note.empty() ? nullptr : added_note.c_str();
}

void disc_choice_poll() {
    std::optional<std::string> file;
    bool failed;
    {
        std::lock_guard<std::mutex> lock(answer.mutex);
        file = std::move(answer.file);
        answer.file.reset();
        failed = answer.failed;
        answer.failed = false;
    }
    if (failed) {
        std::fprintf(stderr, "[discs] no file chooser: %s\n", SDL_GetError());
        added_note = port_own_text("Your system has no file chooser. Add the disc in the launcher: Change disc.");
    }
    if (file) {
        read_discs();
        take_disc(utf8_path(*file)); // (SDL's names are UTF-8)
    }
}

} // namespace ui
