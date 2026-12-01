// The player menu's Mods tab (settings_rows.hpp, "The Mods tab"): three views on one table of rows.
//
//   the list      Install a Mod..., Open the Mods Folder, then each mod: its name and how it stands (On, Off,
//                 On after restart, ...). Enter on a mod opens its page.
//   a mod's page  Enabled, its settings (mod.json), its keys (Enter: that key in Key Bindings), Remove, Back. The
//                 heading is the mod's name and version.
//   a package     a .hlmod chosen or dropped on the window (port/include/port/mods_install.h): what it is, Install
//                 (or Update) and Cancel. Installed, the mod joins the list (port_mods_installed).
//   restart       Restart Holyland?, as the menu closes with changes to mods waiting for the next start: Restart Now
//                 or Later, asked once for each set of changes.
//   a link        a mod from verdite.org (port/include/port/mod_link.hpp): Getting it (its progress under Cancel),
//                 then its package's page as above, or why it could not be got, with Try Again and its page.
//
// The rows are remade for each view, into one table of MOD_ROWS rows whose functions are made for their place
// (row_get<N> ...), as the menu's rows hold plain function pointers. A change of view is told to the menu
// (mods_take_changed), which puts the focus on the view's first row or the one named. The game's thread, but for the
// file chooser's answer (SDL's thread, under its lock).
#include <SDL3/SDL.h>

#include <array>
#include <cstdio>
#include <filesystem>
#include <iterator>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <system_error>
#include <utility>

#include "port/mod_link.hpp"
#include "report_text.hpp" // file_link
#include "settings_rows.hpp"

extern "C" {
#include "port/controls.h"
#include "port/game_restart.h"
#include "port/mod_api.h"
#include "port/mods.h"
#include "port/mods_install.h"
#include "port/player_ui.h"
#include "port/settings.h"
}

namespace ui {

constexpr size_t MOD_ROWS = 160;
extern std::array<SettingRow, MOD_ROWS> mod_rows_table; // (the Mods tab's rows: settings_rows.cpp's tabs)

namespace {

enum class View { list, mod, package, link, link_failed, restart };

enum class Part {
    unused,
    heading,       // a title (the list's, a mod's keys')
    open_library,  // the list: the mods site in the system's browser
    install,       // the list: choose a package
    open_folder,   // the list: the mods folder in the system's file manager
    mod_entry,     // the list: a mod, Enter opens its page
    mod_on,        // a mod's page: on or off
    setting,       // a mod's page: one of its mod.json settings
    key,           // a mod's page: one of its keys, as bound now; Enter shows it in Key Bindings
    remove,        // a mod's page: remove it at the next start, or keep it
    back,          // a mod's page: to the list
    package_go,    // a package: install it
    package_cancel, // a package, or a link that failed: to the list
    link_cancel,   // a link being got: stop, to the list (its progress is its note)
    link_again,    // a link that failed: try again
    link_page,     // a link that failed: the mod's page on the site
    restart_now,   // Restart Holyland?: restart
    restart_later  // Restart Holyland?: the menu closes
};

struct Slot {
    Part part = Part::unused;
    int mod = -1;
    int setting = -1;
    std::string label, help;
    std::array<Choice, PORT_MOD_CHOICES> choices{};
};

// What the tab shows, and what it last told the menu
struct State {
    View view = View::list;
    int mod = -1;                // the mod whose page shows
    PortModPackage package{};    // the package offered
    std::string package_path;
    std::string title = "Mods";
    std::string message;         // the last install's outcome, under Install a Mod...
    int installed_mod = -1;      // ... and under that mod's row in the list
    int jump_action = -1;        // a key's action to show in Key Bindings (mods_tab_take_jump)
    bool changed = false;        // the view changed: the menu refocuses
    int focus_mod = -1;          // ... on this mod's row (the list), else the first row
    SDL_Window *window = nullptr;
    std::string link_id;                     // the mods site's mod being got, or whose package is offered
    std::unique_ptr<port::ModLinkFetch> link; // its fetch; its download goes when it does
    std::string link_note;                   // its progress, under Cancel
    std::string link_why;                    // link_failed: why
    std::string restart_asked;               // the changes Restart Holyland? last asked about (waiting_changes)
};
State state;

// The file chooser's answer (SDL calls back on its own thread)
struct Chooser {
    std::mutex lock;
    bool open = false;           // (under lock)
    std::optional<std::string> chosen; // (under lock) a file chosen, not yet offered
};
Chooser chooser;

std::array<Slot, MOD_ROWS> slots;

PortMod *mod_of(size_t n) {
    return port_mods_get(slots[n].mod);
}

// ---- Texts ------------------------------------------------------------------------------------------------------
// The game functions this mod changes that other mods change too (port_mod_hooks_shared), as the page says it
std::string shared_hooks(const PortMod *mod) {
    PortModHookShare shares[8];
    int count = mod->applied ? port_mod_hooks_shared(mod->id, shares, 8) : 0;
    std::string text;

    for (int i = 0; i < count; i++) {
        std::string names, others = shares[i].others;
        size_t at = 0;

        while (at < others.size()) {
            size_t end = others.find('\n', at);
            std::string id = others.substr(at, end == std::string::npos ? std::string::npos : end - at);
            const PortMod *other = port_mods_by_id(id.c_str());

            names += (names.empty() ? "" : ", ") + std::string(other != nullptr ? other->name : id.c_str());
            at = end == std::string::npos ? others.size() : end + 1;
        }
        text += "\nChanges the same part of the game as " + names + " (" + shares[i].function +
                "). They usually work together, but if one stops working, try turning the other off.";
    }
    return text;
}

// A mod's name as the page shows it, from its id
std::string name_of(const char *id) {
    const PortMod *mod = port_mods_by_id(id);
    return mod != nullptr ? mod->name : id;
}

// "3 files (msg/m0034.tm2 and 2 more)", "12 messages or names", or both joined with "and"
std::string overlap_parts(const PortModOverlap &o) {
    std::string files, texts;
    if (o.files == 1) {
        files = std::string("1 file (") + o.example + ")";
    } else if (o.files > 1) {
        files = std::to_string(o.files) + " files (" + o.example + " and " + std::to_string(o.files - 1) + " more)";
    }
    if (o.texts > 0) {
        texts = std::to_string(o.texts) + (o.texts == 1 ? " message or name" : " messages or names");
    }
    return files.empty() ? texts : texts.empty() ? files : files + " and " + texts;
}

// The game files and text this mod changes that other mods change too (port_mods_overlaps), and whose are used
std::string overlapping(const PortMod *mod) {
    PortModOverlap overlaps[8];
    int count = mod->applied ? port_mods_overlaps(mod->id, overlaps, 8) : 0;
    std::string text;
    for (int i = 0; i < count; i++) {
        const PortModOverlap &o = overlaps[i];
        std::string other = name_of(o.other);
        text += "\n" + other + " changes the same " + overlap_parts(o) + ". ";
        text += o.wins ? "This mod's are used, not " + other + "'s."
                       : other + "'s are used, not this mod's. Turn " + other + " off to use them.";
    }
    return text;
}

// 1 when this mod changes something another mod changes too: game files, text or game functions
bool overlaps_another(const PortMod *mod) {
    PortModOverlap overlap;
    PortModHookShare share;
    return mod->applied && (port_mods_overlaps(mod->id, &overlap, 1) > 0 || port_mod_hooks_shared(mod->id, &share, 1) > 0);
}

void add_line(std::string &text, const std::string &line) {
    if (!line.empty()) {
        text += (text.empty() ? "" : "\n") + line;
    }
}

const char code_warning[] = "This mod runs its own code. Only use mods from people you trust.";

// "Version 1.0 by Someone.", "Version 1.0.", "By Someone.", or ""
std::string version_by(const char *version, const char *author) {
    std::string text = version[0] ? std::string("Version ") + version : std::string();
    if (author[0]) {
        text += (text.empty() ? "By " : " by ") + std::string(author);
    }
    return text.empty() ? text : text + ".";
}

// What a mod is: its description, author, version, code, keys and shared parts of the game
std::string about(const PortMod *mod) {
    std::string text = mod->description;
    add_line(text, version_by(mod->version, mod->author));
    if (mod->has_plugin) {
        add_line(text, code_warning);
        if (!mod->plugin[0]) {
            add_line(text, "Its code isn't available for this system, so only its files and text are used.");
        }
    }
    std::string keys;
    for (int k = 0; k < mod->key_count; k++) {
        keys += (keys.empty() ? "Keys: " : ", ") + std::string(mod->keys[k].label);
    }
    add_line(text, keys.empty() ? keys : keys + ".");
    text += overlapping(mod);
    text += shared_hooks(mod);
    return text;
}

// How a mod stands, as the list shows it
const char *standing(const PortMod *mod) {
    if (mod->removed) {
        return "Removed on restart";
    }
    if (mod->update_waiting) {
        return "Updates on restart";
    }
    if (mod->on != mod->applied) {
        return mod->on ? "On after restart" : "Off after restart";
    }
    if (mod->on && overlaps_another(mod)) {
        return "On, overlaps"; // (its page says with which mods)
    }
    return mod->on ? "On" : "Off";
}

std::string size_text(long long bytes) {
    char text[32];
    if (bytes >= 1024LL * 1024) {
        std::snprintf(text, sizeof(text), "%.1f MB", double(bytes) / (1024.0 * 1024.0));
    } else {
        std::snprintf(text, sizeof(text), "%lld KB", (bytes + 1023) / 1024);
    }
    return text;
}

// What the package is, for its Install row
std::string package_about(const PortModPackage &p) {
    std::string text = p.description;
    add_line(text, version_by(p.version, p.author));
    if (p.has_plugin) {
        add_line(text, code_warning);
    }
    add_line(text, "Size: " + size_text(p.bytes) + ".");
    add_line(text, p.replaces ? "Replaces the version you have when Holyland restarts."
                              : "Takes effect when Holyland restarts.");
    return text;
}

// ---- The rows' functions, by place ------------------------------------------------------------------------------
int get_at(size_t n) {
    PortMod *mod = mod_of(n);
    if (mod == nullptr) {
        return 0;
    }
    return slots[n].part == Part::mod_on ? mod->on : mod->settings[slots[n].setting].value;
}

void set_at(size_t n, int value) {
    PortMod *mod = mod_of(n);
    if (mod == nullptr) {
        return;
    }
    if (slots[n].part == Part::mod_on) {
        mod->on = value != 0;
    } else {
        PortModSetting &set = mod->settings[slots[n].setting];
        set.value = value < set.min ? set.min : value > set.max ? set.max : value;
    }
    port_settings_changed();
}

bool shown_at(size_t n) {
    PortMod *mod = mod_of(n);
    switch (slots[n].part) {
    case Part::unused:
        return false;
    case Part::setting:
        return mod != nullptr && mod->on; // (shown once on; they take effect when it is applied)
    case Part::heading:
        // (a mod's keys' title: only while its key rows show, which is while it is applied)
        return slots[n].mod < 0 || (mod != nullptr && mod->applied);
    default:
        return true;
    }
}

const char *note_at(size_t n) {
    PortMod *mod = mod_of(n);
    switch (slots[n].part) {
    case Part::install:
        return state.message.c_str();
    case Part::mod_entry:
        return slots[n].mod == state.installed_mod ? state.message.c_str() : "";
    case Part::mod_on:
        if (mod != nullptr && mod->on != mod->applied) {
            return mod->on ? "Restart Holyland to turn it on." : "Restart Holyland to turn it off.";
        }
        return "";
    case Part::setting:
        return mod != nullptr && !mod->applied ? "Takes effect when Holyland restarts." : "";
    case Part::remove:
        return mod != nullptr && mod->removed ? "It will be removed when Holyland restarts." : "";
    case Part::link_cancel:
        return state.link_note.c_str();
    default:
        return "";
    }
}

// A key's bindings as the row shows them ("J / Pad A"), "None" for none
std::string bound_text(int action) {
    std::string text;
    for (int slot = 0; slot < BINDING_SLOTS; slot++) {
        int binding = port_controls_binding(action, slot);
        if (binding != BINDING_NONE) {
            char label[64] = "";
            port_controls_binding_label(binding, label, sizeof(label));
            text += (text.empty() ? "" : " / ") + std::string(label);
        }
    }
    return text.empty() ? "None" : text;
}

void describe_at(size_t n, char *out, size_t size) {
    PortMod *mod = mod_of(n);
    std::string text;
    if (mod != nullptr && slots[n].part == Part::mod_entry) {
        text = standing(mod);
    } else if (mod != nullptr && slots[n].part == Part::key) {
        text = bound_text(mod->keys[slots[n].setting].action);
    }
    std::snprintf(out, size, "%s", text.c_str());
}

void fill(); // (the view's rows, below)

// The view shown next; the menu refocuses (on focus_mod's row in the list). Back on the list, a link's fetch and its
// download are done with.
void show(View view, int mod = -1, int focus_mod = -1) {
    if (view == View::list) {
        state.link.reset();
    }
    state.view = view;
    state.mod = mod;
    state.focus_mod = focus_mod;
    state.changed = true;
    fill();
}

void chosen_file(void *, const char *const *files, int) {
    std::lock_guard<std::mutex> hold(chooser.lock);
    chooser.open = false;
    if (files != nullptr && files[0] != nullptr) {
        chooser.chosen = files[0];
    }
}

void choose_package() {
    {
        std::lock_guard<std::mutex> hold(chooser.lock);
        if (chooser.open) {
            return;
        }
        chooser.open = true;
    }
    static const SDL_DialogFileFilter filters[] = {{"Holyland mods", "hlmod;zip"}};
    // (unlocked: where SDL answers at once, on this thread, the callback takes the lock)
    SDL_ShowOpenFileDialog(&chosen_file, nullptr, state.window, filters, int(std::size(filters)), nullptr, false);
}

void open_folder() {
    std::string folder = port_mods_folder();
    if (folder.empty()) {
        state.message = port_mod_package_problem(PORT_MOD_PACKAGE_NO_FOLDER);
        return;
    }
    std::filesystem::path path(reinterpret_cast<const char8_t *>(folder.c_str()));
    std::error_code error;
    std::filesystem::create_directories(path, error);
    std::u8string generic = path.generic_u8string();
    if (!SDL_OpenURL(report::file_link(std::string(generic.begin(), generic.end())).c_str())) {
        std::fprintf(stderr, "[ui] the mods folder did not open: %s\n", SDL_GetError());
    }
}

std::string data_folder() {
    const char *data = port_data_dir();
    return data != nullptr ? data : "";
}

// The fetch of the mods site's mod `id` begun (the one before stopped), its download beside the settings
void start_link(const std::string &id) {
    state.link.reset();
    state.link_id = id;
    state.link_note.clear();
    std::filesystem::path data(reinterpret_cast<const char8_t *>(data_folder().c_str()));
    std::filesystem::path mods(reinterpret_cast<const char8_t *>(port_mods_folder()));
    state.link = std::make_unique<port::ModLinkFetch>(id, data / ("mod-" + id + ".download"), mods);
    std::fprintf(stderr, "[ui] getting %s from the mods site\n", id.c_str());
    show(View::link);
}

// The page of the mod being got, on the mods site
void open_link_page() {
    std::string page = port::mod_source().site + state.link_id + "/";
    if (!SDL_OpenURL(page.c_str())) {
        std::fprintf(stderr, "[ui] %s did not open: %s\n", page.c_str(), SDL_GetError());
    }
}

// The mods site's list of mods, in the system's browser
void open_library() {
    std::string site = port::mod_source().site;
    if (!SDL_OpenURL(site.c_str())) {
        std::fprintf(stderr, "[ui] %s did not open: %s\n", site.c_str(), SDL_GetError());
    }
}

// The fetch's progress for its page; true when it is done (its package's page, or why not, shows)
bool follow_link() {
    if (state.view != View::link || !state.link) {
        return false;
    }
    port::ModLinkFetch::View view = state.link->view();
    if (view.state == port::ModLinkFetch::State::failed) {
        std::fprintf(stderr, "[ui] %s not got: %s\n", state.link_id.c_str(), view.why.c_str());
        state.link_why = view.why;
        show(View::link_failed);
        return true;
    }
    if (view.state == port::ModLinkFetch::State::ready) {
        const port::FetchedMod &fetched = state.link->fetched();
        std::u8string path = fetched.package.u8string();
        state.package = fetched.about;
        state.package_path.assign(path.begin(), path.end());
        show(View::package);
        return true;
    }
    state.link_note = view.stage;
    if (view.total_bytes > 0) {
        state.link_note += ": " + size_text((long long)view.done_bytes) + " of " + size_text((long long)view.total_bytes);
    } else if (view.done_bytes > 0) {
        state.link_note += ": " + size_text((long long)view.done_bytes);
    }
    return false;
}

void install_package() {
    PortModPackage installed{};
    PortModPackageResult result =
        port_mod_package_install(state.package_path.c_str(), port_mods_folder(), &installed);
    if (result != PORT_MOD_PACKAGE_OK) {
        state.message = port_mod_package_problem(result);
        state.installed_mod = -1;
        show(View::list);
        return;
    }
    PortMod *mod = port_mods_installed(installed.id);
    port_settings_changed(); // (a new mod is on: settings.json's mod_list)
    state.message = std::string(installed.name) + (installed.version[0] ? std::string(" ") + installed.version : "") +
                    (installed.replaces ? " installed. Restart Holyland to use the new version."
                                        : " installed. Restart Holyland to use it.");
    int index = -1;
    for (int m = 0; mod != nullptr && m < port_mods_count(); m++) {
        index = port_mods_get(m) == mod ? m : index;
    }
    state.installed_mod = index;
    show(View::list, -1, index);
}

void act_at(size_t n) {
    Slot &slot = slots[n];
    PortMod *mod = mod_of(n);
    switch (slot.part) {
    case Part::open_library:
        open_library();
        break;
    case Part::install:
        choose_package();
        break;
    case Part::open_folder:
        open_folder();
        break;
    case Part::mod_entry:
        show(View::mod, slot.mod);
        break;
    case Part::remove:
        if (mod != nullptr && port_mods_set_removed(mod, !mod->removed)) {
            fill(); // (its label: Remove or Keep)
        }
        break;
    case Part::key:
        state.jump_action = mod != nullptr ? mod->keys[slot.setting].action : -1;
        break;
    case Part::back:
        show(View::list, -1, slot.mod);
        break;
    case Part::package_go:
        install_package();
        break;
    case Part::package_cancel:
    case Part::link_cancel:
        show(View::list);
        break;
    case Part::link_again:
        start_link(state.link_id);
        break;
    case Part::link_page:
        open_link_page();
        break;
    case Part::restart_now:
        port_game_restart(); // (does not return)
        break;
    case Part::restart_later:
        port_player_ui_close();
        break;
    default:
        break;
    }
}

template <size_t N> int row_get() {
    return get_at(N);
}
template <size_t N> void row_set(int value) {
    set_at(N, value);
}
template <size_t N> void row_act() {
    act_at(N);
}
template <size_t N> bool row_shown() {
    return shown_at(N);
}
template <size_t N> const char *row_note() {
    return note_at(N);
}
template <size_t N> void row_describe(int, char *out, size_t size) {
    describe_at(N, out, size);
}

template <size_t... N> std::array<SettingRow, MOD_ROWS> blank_rows(std::index_sequence<N...>) {
    return {SettingRow{"", "", RowKind::heading, {}, {}, row_get<N>, row_set<N>, row_act<N>, nullptr, row_shown<N>,
                       nullptr, nullptr, row_note<N>}...};
}

template <size_t... N>
std::array<void (*)(int, char *, size_t), MOD_ROWS> describers(std::index_sequence<N...>) {
    return {row_describe<N>...};
}
const auto row_describers = describers(std::make_index_sequence<MOD_ROWS>());

const Choice off_on[] = {{"Off", 0}, {"On", 1}};

// ---- The views' rows --------------------------------------------------------------------------------------------
class Filler {
public:
    Slot *add(Part part, std::string label, std::string help = {}, int mod = -1, int setting = -1) {
        if (at_ >= MOD_ROWS) {
            return nullptr;
        }
        Slot &slot = slots[at_++];
        slot = Slot();
        slot.part = part, slot.mod = mod, slot.setting = setting;
        slot.label = std::move(label);
        slot.help = std::move(help);
        return &slot;
    }
    size_t count() const {
        return at_;
    }

private:
    size_t at_ = 0;
};

void fill_list(Filler &rows) {
    std::string folder = port_mods_folder();
    rows.add(Part::open_library, "Open Mod Library",
             "The mods for Holyland on verdite.org, in your browser. A mod's Install button there installs it here.");
    rows.add(Part::install, "Install a Mod...",
             "Choose a .hlmod file to install. You can also drag one onto this window.");
    rows.add(Part::open_folder, "Open the Mods Folder",
             (folder.empty() ? std::string(port_mod_package_problem(PORT_MOD_PACKAGE_NO_FOLDER)) : folder) +
                 "\nTo add a mod by hand, put its folder here and restart Holyland.");
    if (port_mods_count() == 0) {
        rows.add(Part::heading, "No mods installed");
        return;
    }
    rows.add(Part::heading, "Installed");
    for (int m = 0; m < port_mods_count(); m++) {
        PortMod *mod = port_mods_get(m);
        std::string help = about(mod);
        add_line(help, "Press Enter for its settings and keys, or to remove it.");
        rows.add(Part::mod_entry, mod->name, help, m);
    }
}

void fill_mod(Filler &rows, int m) {
    PortMod *mod = port_mods_get(m);
    if (mod == nullptr) {
        fill_list(rows);
        return;
    }
    rows.add(Part::mod_on, "Enabled", about(mod), m);
    for (int k = 0; k < mod->setting_count; k++) {
        const PortModSetting &set = mod->settings[k];
        if (Slot *slot = rows.add(Part::setting, set.label, set.help, m, k)) {
            for (int c = 0; c < set.choice_count; c++) {
                slot->choices[size_t(c)] = {set.choices[c], c};
            }
        }
    }
    if (mod->key_count > 0) {
        rows.add(Part::heading, "Keys", "", m);
        for (int k = 0; k < mod->key_count; k++) {
            if (Slot *slot = rows.add(Part::key, mod->keys[k].label,
                                      "Press Enter to change it in Key Bindings.",
                                      m)) {
                slot->setting = k;
            }
        }
    }
    rows.add(Part::remove, mod->removed ? "Undo Remove" : "Remove",
             mod->removed ? "Keeps this mod installed."
                          : "Removes this mod when Holyland restarts. Your settings for it are kept in case you "
                            "install it again.",
             m);
    rows.add(Part::back, "Back", "", m);
}

void fill_package(Filler &rows) {
    const PortModPackage &p = state.package;
    std::string about = package_about(p);
    if (state.link) {
        add_line(about, "From verdite.org, checked against its list of mods.");
    }
    rows.add(Part::package_go, p.replaces ? "Update" : "Install", about);
    rows.add(Part::package_cancel, "Cancel", "Don't install it.");
}

void fill_restart(Filler &rows) {
    rows.add(Part::restart_now, "Restart Now",
             "Holyland closes and starts again with your mod changes. Anything since your last save is lost.");
    rows.add(Part::restart_later, "Later", "Your mod changes take effect the next time you start Holyland.");
}

void fill_link(Filler &rows) {
    rows.add(Part::link_cancel, "Cancel", "Stops getting it. Nothing is installed.");
}

void fill_link_failed(Filler &rows) {
    rows.add(Part::link_again, "Try Again", state.link_why);
    rows.add(Part::link_page, "Open the Mod's Page",
             state.link_why + "\nIts page on verdite.org has its download, to install by hand.");
    rows.add(Part::package_cancel, "Back", state.link_why);
}

// The rows from the slots (their strings and choices stay in the slots, which stay put)
void make_rows() {
    for (size_t n = 0; n < MOD_ROWS; n++) {
        SettingRow &row = mod_rows_table[n];
        Slot &slot = slots[n];
        row.label = slot.label.c_str();
        row.help = slot.help.c_str();
        row.choices = {};
        row.range = {};
        row.describe = nullptr;
        row.action = -1;
        switch (slot.part) {
        case Part::mod_on:
            row.kind = RowKind::toggle;
            row.choices = off_on;
            break;
        case Part::setting: {
            const PortModSetting &set = mod_of(n)->settings[slot.setting];
            if (set.type == PORT_MOD_TOGGLE) {
                row.kind = RowKind::toggle;
                row.choices = off_on;
            } else if (set.type == PORT_MOD_CHOICE) {
                row.kind = RowKind::choice;
                row.choices = std::span<const Choice>(slot.choices.data(), size_t(set.choice_count));
            } else {
                row.kind = RowKind::number;
                row.range = {set.min, set.max, set.step};
            }
            break;
        }
        case Part::key:
            row.kind = RowKind::action;
            row.describe = row_describers[n];
            row.action = mod_of(n)->keys[slot.setting].action; // (shown while the mod is applied, as in Key Bindings)
            break;
        case Part::mod_entry:
            row.kind = RowKind::action;
            row.describe = row_describers[n];
            break;
        case Part::open_library:
        case Part::install:
        case Part::open_folder:
        case Part::remove:
        case Part::back:
        case Part::package_go:
        case Part::package_cancel:
        case Part::link_cancel:
        case Part::link_again:
        case Part::link_page:
        case Part::restart_now:
        case Part::restart_later:
            row.kind = RowKind::action;
            break;
        default:
            row.kind = RowKind::heading;
            break;
        }
    }
}

void fill() {
    Filler rows;
    switch (state.view) {
    case View::list:
        fill_list(rows);
        state.title = "Mods";
        break;
    case View::mod: {
        const PortMod *mod = port_mods_get(state.mod);
        fill_mod(rows, state.mod);
        state.title = mod != nullptr ? std::string(mod->name) + (mod->version[0] ? std::string("  ") + mod->version : "")
                                     : "Mods";
        break;
    }
    case View::package:
        fill_package(rows);
        state.title = std::string(state.package.replaces ? "Update " : "Install ") + state.package.name +
                      (state.package.version[0] ? std::string(" ") + state.package.version : "") + "?";
        break;
    case View::link:
        fill_link(rows);
        state.title = "Getting " + state.link_id + " from verdite.org";
        break;
    case View::link_failed:
        fill_link_failed(rows);
        state.title = state.link_id + " was not installed";
        break;
    case View::restart:
        fill_restart(rows);
        state.title = "Restart Holyland?";
        break;
    }
    for (size_t n = rows.count(); n < MOD_ROWS; n++) {
        slots[n] = Slot();
    }
    make_rows();
}

// The place among the shown rows of the slot of the list's row for mod m, or -1
int shown_row_of_mod(int m) {
    int shown = 0;
    for (size_t n = 0; n < MOD_ROWS; n++) {
        const SettingRow &row = mod_rows_table[n];
        bool is_shown = shown_at(n) && (row.action < 0 || port_controls_action_used(row.action));
        if (slots[n].part == Part::mod_entry && slots[n].mod == m) {
            return shown;
        }
        shown += is_shown;
    }
    return -1;
}

} // namespace

std::array<SettingRow, MOD_ROWS> mod_rows_table = blank_rows(std::make_index_sequence<MOD_ROWS>());

void mods_tab_start(SDL_Window *window) {
    state.window = window;
    state.view = View::list;
    fill();
}

const char *mods_tab_title() {
    return state.title.c_str();
}

bool mods_tab_in_page() {
    return state.view != View::list;
}

bool mods_tab_back() {
    if (state.view == View::list) {
        return false;
    }
    if (state.view == View::restart) { // (as Later: the menu closes)
        state.view = View::list;
        fill();
        return false;
    }
    show(View::list, -1, state.view == View::mod ? state.mod : -1);
    return true;
}

void mods_tab_leave() {
    if (state.view != View::list) {
        state.view = View::list;
        state.link.reset();
        fill();
    }
}

namespace {
// a path's last part, for the player's messages
std::string path_name(const char *path) {
    std::string text = path;
    size_t slash = text.find_last_of("/\\");
    return slash == std::string::npos ? text : text.substr(slash + 1);
}
} // namespace

void mods_tab_offer(const char *path) {
    PortModPackage package{};
    PortModPackageResult result = port_mod_package_read(path, port_mods_folder(), &package);
    std::fprintf(stderr, "[ui] mod package %s: %s\n", path, result == PORT_MOD_PACKAGE_OK ? package.id
                                                                                           : port_mod_package_problem(result));
    if (result == PORT_MOD_PACKAGE_OK && port_mods_folder()[0] == 0) {
        result = PORT_MOD_PACKAGE_NO_FOLDER;
    }
    if (result != PORT_MOD_PACKAGE_OK) {
        state.message = std::string(path_name(path)) + ": " + port_mod_package_problem(result);
        state.installed_mod = -1;
        show(View::list);
        return;
    }
    state.package = package;
    state.package_path = path;
    show(View::package);
}

namespace {
// The mods whose changes wait for the next start (turned on or off, installed, updated, removed), one line each; ""
// for none
std::string waiting_changes() {
    std::string changes;
    for (int m = 0; m < port_mods_count(); m++) {
        const PortMod *mod = port_mods_get(m);
        if (mod->on != mod->applied || mod->removed || mod->update_waiting) {
            changes += std::string(mod->id) + " " + standing(mod) + "\n";
        }
    }
    return changes;
}
} // namespace

void mods_tab_closed() {
    if (state.view == View::restart) {
        state.view = View::list;
        fill();
    }
}

bool mods_tab_restart_due() {
    std::string changes = waiting_changes();
    return !changes.empty() && changes != state.restart_asked;
}

void mods_tab_ask_restart() {
    state.restart_asked = waiting_changes();
    show(View::restart);
}

void mods_tab_offer_link(const char *link) {
    std::optional<std::string> id = port::mod_link_id(link);
    std::fprintf(stderr, "[ui] a link from the mods site: %s\n", link);
    if (!id) {
        state.message = std::string("That link does not name a Holyland mod (") + link + ").";
        state.installed_mod = -1;
        show(View::list);
        return;
    }
    start_link(*id);
}

bool mods_tab_poll() {
    if (follow_link()) {
        return true;
    }
    std::optional<std::string> chosen;
    {
        std::lock_guard<std::mutex> hold(chooser.lock);
        chosen.swap(chooser.chosen);
    }
    if (!chosen) {
        return false;
    }
    mods_tab_offer(chosen->c_str());
    return true;
}

bool mods_tab_take_jump(int *action) {
    if (state.jump_action < 0) {
        return false;
    }
    *action = state.jump_action;
    state.jump_action = -1;
    return true;
}

bool mods_tab_take_changed(int *focus_row) {
    if (!state.changed) {
        return false;
    }
    state.changed = false;
    *focus_row = state.view == View::list && state.focus_mod >= 0 ? shown_row_of_mod(state.focus_mod) : -1;
    return true;
}

} // namespace ui
