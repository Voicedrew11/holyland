// The player menu (port/include/port/player_ui.h): RmlUi with the menu's document (port/ui/res/menu.rml) and look
// (kf4.rcss), the settings catalogue's rows (settings_rows.hpp) moved about by MenuModel (menu_model.hpp), drawn
// through ui::Recorder (ui_render.hpp) by the Vulkan presenter.
//
// Each picture the page's parts (the tabs, the rows, the help, the key prompts) are written as RML from the rows
// and the model, and given to RmlUi only when their text changed. The keyboard and the controller go to the model;
// the mouse goes to RmlUi, whose events on the rows (data-row, data-step, data-choice, data-tab) go to the model. All
// on the game's thread.
//
// The first-start setup (setup_model.hpp, setup_view.hpp) shows in the same window, with body.setup: at the start of
// the game when it is due (settings.json's setup_version), and from the Display section's Run setup again. While it
// shows the menu is open (the game sees no input) and the game is held still (port_player_ui_setup_open).
//
// The menu makes the game's own menu sounds (port/include/port/menu_sounds.h): the model's cue for each input
// (menu_model.hpp), confirm when the menu opens and back when it closes.
#include <SDL3/SDL.h>

#include <RmlUi/Core.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <mutex>
#include <filesystem>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <thread>

#include "emulator_saves.hpp"
#include "game_menu_art.hpp"
#include "menu_model.hpp"
#include "key_glyphs.hpp"
#include "pad_glyphs.hpp"
#include "profiler_charts.hpp"
#include "profiler_overlay.hpp"
#include "rows_rml.hpp"
#include "disc_choice.hpp"
#include "settings_rows.hpp"
#include "setup_model.hpp"
#include "setup_view.hpp"
#include "ui_assets.hpp"
#include "ui_frame.hpp"
#include "ui_render.hpp"
#include "ui_ties.hpp"

#include "../overlay/update_badge.h"

#include "port/game_restart.h"
#include "port/own_text.h"
#include "port/mod_api.h" // the mods' pages (modding/include/holyland_mod.h)
#include "port/mod_link_request.hpp"

extern "C" {
#include "port/controls.h"
#include "port/menu_sounds.h"
#include "port/platform.h"
#include "port/player_ui.h"
#include "port/settings.h"
}

namespace {

// ---- The menu's state -----------------------------------------------------------------------------------------------
enum class Device { keyboard, pad };

// The hint of the keys that open the menu, each run until the player opens the menu: at the start of play, and again
// for a while when a controller is connected
struct Hint {
    bool found = false;    // the menu was opened this run: no more hint
    bool waiting = false;  // to show once the game's clock reaches HINT_START_VBLANK (the start of play)
    uint64_t from_ms = 0;  // showing from then (fading in) until then (fading out); until 0: not showing
    uint64_t until_ms = 0;
};

// A line over the game while the menu is closed (port_player_ui_notice: a problem report's progress, the keys' save
// states and quick saves, the debugging tools' messages). Set from any thread, under its lock; drawn on the game's
// thread.
struct Notice {
    std::mutex lock;
    std::string text;                      // (under lock)
    const char *(*follow)(void) = nullptr; // (under lock) read again for each picture in place of text; game's thread
    uint64_t until_ms = 0;                 // (under lock) shown until then; 0: not showing
};
Notice notice;

// The notice's text while it shows, else empty
std::string notice_now() {
    std::lock_guard<std::mutex> hold(notice.lock);
    if (SDL_GetTicks() >= notice.until_ms) {
        return {};
    }
    return notice.follow != nullptr ? std::string(notice.follow()) : notice.text;
}

// "Preparing shaders... 40%" while the game waits for the renderer's pipelines made before play, else empty
std::string building_now() {
    int done = 0, total = 0;
    if (!port_gs_shaders_building(&done, &total) || total <= 0) {
        return {};
    }
    char text[64];
    std::snprintf(text, sizeof(text), port_own_text("Preparing shaders... %d%%"), done * 100 / total);
    return text;
}

// The clicks on the Holyland logo: five in a row, each soon after the last, show the Cheats tab (or hide it again).
// Each click lights the logo up for a moment, the fifth for longer.
struct LogoClicks {
    int count = 0;
    uint64_t last_ms = 0;
    uint64_t flash_from_ms = 0; // the logo lit from then, fading over flash_ms; flash_ms 0: not lit
    uint64_t flash_ms = 0;
};

struct Menu;
SDL_Window *menu_window();
class PointerEvents final : public Rml::EventListener {
public:
    void ProcessEvent(Rml::Event &event) override;
};

// The recorder's images: the game's menu art from the disc (game_menu_art.hpp) and the keys' pictures (key_glyphs.hpp)
class MenuImages final : public ui::ImageSource {
public:
    bool has(const std::string &source) const override {
        return ui::is_game_menu_source(source) || ui::is_key_glyph_source(source);
    }
    std::optional<ui::TextureUpload> load(const std::string &source) const override {
        if (ui::is_key_glyph_source(source)) {
            return ui::load_key_glyph(source);
        }
        std::optional<ui::MenuArtImage> image = ui::load_game_menu_art(source);
        if (!image) {
            return std::nullopt;
        }
        ui::TextureUpload upload;
        upload.width = image->width;
        upload.height = image->height;
        upload.rgba = std::move(image->rgba);
        return upload;
    }
};

struct Menu {
    bool ready = false;
    bool undrawable = false; // (port_player_ui_cannot_draw) the presenter cannot draw it: never started
    bool open = false;
    SDL_Window *window = nullptr;
    ui::SystemTies system;
    ui::AssetFiles files;
    MenuImages images;
    ui::Recorder recorder;
    ui::SettingsRows rows;
    ui::MenuModel model{rows};
    std::unique_ptr<ui::SaveImports> emulator_saves = ui::make_emulator_saves(&menu_window);
    ui::SetupFlow setup{ui::find_setting_row, emulator_saves.get()};
    bool in_setup = false;     // the setup shows, in place of the settings
    bool setup_wanted = false; // Run setup again was chosen: the setup opens once the press is done
    bool close_wanted = false; // a row asked the menu to close (Report an Issue): it closes once the press is done
    PointerEvents pointer;
    Rml::Context *context = nullptr;
    Rml::ElementDocument *document = nullptr;
    // what each part of the page was last given, so RmlUi lays out again only what changed
    std::string tabs_rml, heading_rml, version_rml, rows_rml, help_rml, prompts_rml, hint_rml, notice_rml, building_rml;
    bool body_setup = false; // the document's body.setup, as last set
    bool body_no_help = false; // body.no-help (a page with an intro in place of the help column), as last set
    int scrolled_row = -2; // the row last scrolled into view
    bool scroll_wanted = false;
    Device device = Device::keyboard;
    ui::PadFamily pad_family = ui::PadFamily::xbox; // the controller last used: whose pictures the prompts show
    // the controller's held direction, pressed again while held
    int pad_held = -1; // a MenuInput, or -1
    uint64_t pad_next_ms = 0;
    int stick_direction = -1; // the left stick's, as a MenuInput (or -1)
    bool l3 = false, r3 = false;
    bool was_listening = false; // a binding's slot waited for a key last picture
    Hint hint;
    LogoClicks logo_clicks;
    // the profiler (Shift+P): its own document under the menu's, shown while the game plays on
    ui::ProfilerOverlay profiler;
    // the window's pixels for each of SDL's window units (a HiDPI screen: 2)
    float pixels_per_unit = 1.0f;
    bool drawn = false;
    uint64_t next_link_look_ms = 0; // when to look for a mods site's link next (take_mod_link)
    // the menus' thread (HL_THREAD_UI): the one that made the RmlUi context and draws it. Above 60 pictures a second
    // the pictures' thread (kf4-between) asks port_player_ui_visible too, and must not run the mods' poll (issue 352)
    std::thread::id thread;
};
Menu menu;

SDL_Window *menu_window() {
    return menu.window;
}

const uint64_t HINT_START_VBLANK = 120; // the start of play: two seconds of the game's own clock (the pictures start
                                        // before the game does, while the renderer's pipelines are made)
const uint64_t HINT_MS = 8000;          // the hint at the start of play
const uint64_t HINT_AGAIN_MS = 5000;    // the hint when a controller is connected
const uint64_t HINT_FADE_IN_MS = 400;
const uint64_t HINT_FADE_OUT_MS = 1000;
const uint64_t PAD_DELAY_MS = 350;  // a held direction repeats after this
const uint64_t PAD_REPEAT_MS = 85;  // every this
const int LOGO_CLICKS_FOR_CHEATS = 5;
const uint64_t LOGO_CLICK_GAP_MS = 1500; // a click later than this after the last starts the count again
const uint64_t LOGO_FLASH_MS = 250;      // a click's light on the logo
const uint64_t LOGO_FLASH_DONE_MS = 700; // the fifth click's

// The first controller libpad opened (SDL_GetGamepadFromID finds only an open one), or nullptr
SDL_Gamepad *first_pad() {
    SDL_Gamepad *pad = nullptr;
    int count = 0;
    SDL_JoystickID *pads = SDL_GetGamepads(&count);
    for (int i = 0; pads != nullptr && i < count && pad == nullptr; i++) {
        pad = SDL_GetGamepadFromID(pads[i]);
    }
    SDL_free(pads);
    return pad;
}

// A controller was used: the prompts show its buttons
void use_pad(SDL_JoystickID id) {
    menu.device = Device::pad;
    menu.pad_family = ui::pad_family(SDL_GetGamepadTypeForID(id));
}

void set_open(bool open) {
    if (open == menu.open || !menu.ready || (open && port_mod_page_open() != nullptr)) {
        return; // (a mod's page is open: the menu waits for it to close)
    }
    menu.open = open;
    menu.hint = {}; // (the menu was found: the hint has done its job for this run)
    menu.hint.found = true;
    // (the game's input and the mouse follow: port_overlay_holds_input)
    if (port_controls_listening(nullptr, nullptr)) {
        port_controls_listen_cancel(); // (a slot left waiting: only the test pictures can leave one)
    }
    if (open) {
        SDL_Gamepad *pad = menu.device == Device::keyboard ? first_pad() : nullptr;
        if (pad != nullptr) {
            // (the slots' buttons before any is pressed; a pressed one has set its own family: use_pad)
            menu.pad_family = ui::pad_family(SDL_GetGamepadType(pad));
        }
        menu.model.open_at(menu.model.tab());
        menu.scrolled_row = -2;
    } else {
        menu.pad_held = -1;
        ui::mods_tab_closed();
        port_settings_save();
    }
}

// The sound for the inputs since the last one played
void play_cue() {
    switch (menu.in_setup ? menu.setup.take_cue() : menu.model.take_cue()) {
    case ui::MenuCue::move:
        port_menu_sound(PORT_MENU_SOUND_MOVE);
        break;
    case ui::MenuCue::confirm:
        port_menu_sound(PORT_MENU_SOUND_CONFIRM);
        break;
    case ui::MenuCue::back:
        port_menu_sound(PORT_MENU_SOUND_BACK);
        break;
    case ui::MenuCue::refused:
        port_menu_sound(PORT_MENU_SOUND_REFUSED);
        break;
    case ui::MenuCue::none:
        break;
    }
}

// F1, L3 + R3 or Start: the menu opened or closed, with its sound
void follow_mods_tab(); // (below)

// The menu closing with mod changes waiting for a restart, not yet asked about: Restart Holyland? on the Mods tab
// instead (true), the menu left open
bool restart_asked_instead() {
    int mods = menu.rows.tab_of("mods");
    if (menu.in_setup || mods < 0 || !ui::mods_tab_restart_due()) {
        return false;
    }
    menu.model.click_tab(mods);
    ui::mods_tab_ask_restart();
    follow_mods_tab();
    return true;
}

void toggle_open(bool open) {
    if (open == menu.open || !menu.ready) {
        return;
    }
    if (!open && restart_asked_instead()) {
        port_menu_sound(PORT_MENU_SOUND_CONFIRM);
        return;
    }
    set_open(open);
    port_menu_sound(open ? PORT_MENU_SOUND_CONFIRM : PORT_MENU_SOUND_BACK);
}

void apply(ui::MenuResult result) {
    menu.scroll_wanted = true;
    if (result == ui::MenuResult::close && !restart_asked_instead()) {
        set_open(false);
    }
}

bool on_mods_tab() {
    return std::string_view(menu.rows.tab(menu.model.tab()).id) == "mods";
}

// The Mods tab changed view (a mod's page opened, a package installed): the focus on the row it names, else its first
void follow_mods_tab() {
    int action = -1;
    int keys = menu.rows.tab_of("keys");
    if (ui::mods_tab_take_jump(&action) && keys >= 0) { // a mod's key: its row in Key Bindings
        play_cue();
        menu.model.open_at(keys);
        for (int row = 0; row < menu.rows.row_count(keys); row++) {
            if (menu.rows.row(keys, row).action == action) {
                menu.model.point_at_row(row);
            }
        }
        menu.model.take_cue();
        menu.scrolled_row = -2;
        menu.scroll_wanted = true;
    }
    if (!on_mods_tab()) {
        ui::mods_tab_leave(); // (a page left by moving to another tab: the list when it comes back)
        return;
    }
    int focus = -1;
    if (!ui::mods_tab_take_changed(&focus)) {
        return;
    }
    play_cue(); // (the press's own sound, before the refocus makes a move's)
    menu.model.open_at(menu.model.tab());
    if (focus >= 0) {
        menu.model.point_at_row(focus);
    }
    menu.model.take_cue();
    menu.scrolled_row = -2;
    menu.scroll_wanted = true;
}

// Back on a mod's page or a package's: the Mods list, not the menu closed
bool mods_back(ui::MenuInput input) {
    if (input != ui::MenuInput::back || menu.model.list_open() || port_controls_listening(nullptr, nullptr) ||
        !on_mods_tab() || !ui::mods_tab_back()) {
        return false;
    }
    port_menu_sound(PORT_MENU_SOUND_BACK);
    return true;
}

// The setup, from its first page; again: from the menu (Cancel puts back what was there)
void start_setup(ui::SetupStart start) {
    SDL_Gamepad *pad = first_pad();
    menu.setup.open(start, port_settings_found() != 0, pad != nullptr ? ui::SetupDevice::pad : ui::SetupDevice::keyboard);
    std::fprintf(stderr, "[ui] setup opens (%s)\n", start == ui::SetupStart::first ? "the first start" : "from the menu");
    menu.in_setup = true;
    menu.setup_wanted = false;
    menu.scrolled_row = -2;
    menu.scroll_wanted = true;
    menu.model.take_cue(); // (the menu's own, for the row that chose the setup: the setup's sound instead)
    if (start == ui::SetupStart::again) {
        port_menu_sound(PORT_MENU_SOUND_CONFIRM);
    }
    set_open(true);
}

// The setup gone through (or skipped, or cancelled): not shown again until its version is raised
void end_setup() {
    std::fprintf(stderr, "[ui] setup done: settings.json's setup_version %d\n", ui::SETUP_VERSION);
    menu.in_setup = false;
    port_settings.setup_version = ui::SETUP_VERSION;
    port_settings_changed();
    menu.model.open_at(0);
    set_open(false);
    if (ui::language_restart_due()) {
        std::fprintf(stderr, "[ui] setup chose another of the disc's languages: starting again in it\n");
        ui::language_restart(); // (on the chosen language's disc; the settings saved first; does not return)
    }
}

void press(ui::MenuInput input) {
    menu.scroll_wanted = true;
    if (menu.in_setup) {
        if (menu.setup.press(input) == ui::SetupResult::done) {
            end_setup();
        }
        return;
    }
    if (!mods_back(input)) {
        apply(menu.model.press(input));
    }
    follow_mods_tab();
    if (menu.setup_wanted) {
        start_setup(ui::SetupStart::again);
    }
    if (menu.close_wanted) {
        menu.close_wanted = false;
        set_open(false);
    }
}

// Kenney's controller fonts, one family each (pad_glyphs.hpp)
bool load_pad_fonts() {
    for (const ui::PadFont &font : ui::pad_fonts) {
        const UiAsset *file = ui_asset(font.path);
        if (file == nullptr || !Rml::LoadFontFace(Rml::Span<const Rml::byte>(file->data, file->size), font.family,
                                                  Rml::Style::FontStyle::Normal, Rml::Style::FontWeight::Normal)) {
            std::fprintf(stderr, "[ui] the font %s did not load\n", font.path);
            return false;
        }
    }
    return true;
}

// ---- The pointer ----------------------------------------------------------------------------------------------------
// The number in the attribute of the element or its nearest parent that has it
bool find_attribute(Rml::Element *element, const char *name, int &out) {
    for (; element != nullptr; element = element->GetParentNode()) {
        if (Rml::Variant *value = element->GetAttribute(name)) {
            out = value->Get<int>();
            return true;
        }
    }
    return false;
}

// A click on the logo: the fifth in a row shows the Cheats tab, or hides it (kept in settings.json)
void click_logo() {
    uint64_t now = SDL_GetTicks();
    LogoClicks &clicks = menu.logo_clicks;
    clicks.count = now - clicks.last_ms <= LOGO_CLICK_GAP_MS ? clicks.count + 1 : 1;
    clicks.last_ms = now;
    clicks.flash_from_ms = now;
    if (clicks.count < LOGO_CLICKS_FOR_CHEATS) {
        clicks.flash_ms = LOGO_FLASH_MS;
        port_menu_sound(PORT_MENU_SOUND_MOVE);
        return;
    }
    clicks.count = 0;
    clicks.flash_ms = LOGO_FLASH_DONE_MS;
    port_settings.cheats_shown = !port_settings.cheats_shown;
    port_settings_changed();
    port_menu_sound(PORT_MENU_SOUND_CONFIRM);
    menu.model.open_at(menu.model.tab()); // (on the Cheats tab as it hides: back to the first)
}

// A press of the pointer on the setup's page: a step in the sidebar, a list's choice, an arrow, a row
void setup_pointer(Rml::Element *target) {
    int value = 0, row = 0;
    ui::SetupFlow &setup = menu.setup;
    if (find_attribute(target, "data-page", value)) {
        setup.click_page(value);
    } else if (find_attribute(target, "data-choice", value)) {
        setup.click_choice(value);
    } else if (find_attribute(target, "data-step", value) && find_attribute(target, "data-row", row)) {
        setup.click_step(row, value);
    } else if (setup.click_row(find_attribute(target, "data-row", value) ? value : -1) == ui::SetupResult::done) {
        end_setup();
    }
}

void PointerEvents::ProcessEvent(Rml::Event &event) {
    Rml::Element *target = event.GetTargetElement();
    int value = 0;
    menu.device = Device::keyboard; // (the mouse's prompts are the keyboard's)
    if (event.GetId() == Rml::EventId::Mouseover) {
        if (find_attribute(target, "data-row", value)) {
            if (menu.in_setup) {
                menu.setup.point_at_row(value);
            } else {
                menu.model.point_at_row(value);
            }
        }
        return;
    }
    // (on the press, not the click: a page written again between press and release would lose the click)
    if (event.GetId() != Rml::EventId::Mousedown || event.GetParameter<int>("button", 0) != 0) {
        return;
    }
    int row = 0;
    if (menu.in_setup) {
        setup_pointer(target);
    } else if (target != nullptr && target->GetId() == "logo") {
        click_logo();
    } else if (find_attribute(target, "data-tab", value)) {
        menu.model.click_tab(value);
    } else if (find_attribute(target, "data-slot", value) && find_attribute(target, "data-row", row)) {
        menu.model.click_slot(row, value);
    } else if (find_attribute(target, "data-choice", value)) {
        menu.model.click_choice(value);
    } else if (find_attribute(target, "data-step", value) && find_attribute(target, "data-row", row)) {
        menu.model.click_step(row, value);
    } else if (find_attribute(target, "data-row", value)) {
        menu.model.click_row(value);
    } else {
        menu.model.click_row(-1); // outside the rows: closes an open list
    }
    follow_mods_tab();
    if (menu.setup_wanted) {
        start_setup(ui::SetupStart::again);
    }
    if (menu.close_wanted) {
        menu.close_wanted = false;
        set_open(false);
    }
    menu.scroll_wanted = false;
}

// ---- The page, as RML -----------------------------------------------------------------------------------------------
// (the rows and the help: rows_rml.hpp)
void escaped(std::string &out, std::string_view text) {
    ui::rml_escaped(out, text);
}

// A key (SDL's name: "Return", "Q") as its picture
std::string key_rml(const char *name) {
    return ui::key_glyph_rml(name);
}

// The controller's button as its picture when the controller was used last, else the key's name in its box
std::string input_rml(ui::PadButton button, const char *key) {
    return menu.device == Device::pad ? ui::pad_glyph_rml(menu.pad_family, button) : key_rml(key);
}

// The sections down the sidebar, with the keys that move between them above and below
std::string tabs_rml() {
    std::string out = "<tab class=\"end\">" + input_rml(ui::PadButton::left_shoulder, "Q") + "</tab>";
    for (int t = 0; t < menu.rows.tab_count(); t++) {
        out += "<tab data-tab=\"" + std::to_string(t) + "\"";
        out += t == menu.model.tab() ? " class=\"selected\">" : ">";
        escaped(out, menu.rows.tab(t).name);
        out += "</tab>";
    }
    out += "<tab class=\"end\">" + input_rml(ui::PadButton::right_shoulder, "E") + "</tab>";
    return out;
}

// The section's title; on a page whose rows share one help (SettingTab::intro), that help under it, and a line for
// what the help column would have said of the focused row beyond it: its own help (Reset to Defaults) or that it was
// changed. The line is always there, so the rows do not move as the focus does.
std::string heading_rml() {
    const ui::SettingTab &tab = menu.rows.tab(menu.model.tab());
    std::string out;
    escaped(out, tab.title != nullptr ? tab.title() : tab.name);
    if (tab.intro == nullptr) {
        return out;
    }
    std::string_view intro = tab.intro;
    out += "<intro>";
    for (char c : intro) {
        if (c == '\n') {
            out += ' '; // (the help's paragraphs run on as one)
        } else {
            escaped(out, std::string_view(&c, 1));
        }
    }
    out += "</intro><intro class=\"row-help\">";
    int row = menu.model.row();
    if (row >= 0) {
        const ui::SettingRow &r = menu.rows.row(menu.model.tab(), row);
        if (r.help != nullptr && r.help[0] != 0 && std::string_view(r.help) != intro) {
            escaped(out, r.help);
        } else if (menu.rows.changed_from_default(menu.model.tab(), row)) {
            out += "Changed from the default.";
        }
    }
    out += "</intro>";
    return out;
}

std::string version_rml() {
    std::string out;
    if (update_badge_due()) {
        // (the section with the Update rows)
        out += "<update>";
        escaped(out, port_own_text("An update is out: General"));
        out += "</update>";
    }
    escaped(out, update_badge_version_line());
    return out;
}

void prompt(std::string &out, const std::string &keys, const char *what) {
    out += "<prompt>" + keys;
    out += what;
    out += "</prompt>";
}

std::string prompts_rml() {
    using ui::PadButton;
    std::string out;
    std::string up_down = input_rml(PadButton::dpad_vertical, "Up");
    if (menu.device != Device::pad) {
        up_down += key_rml("Down");
    }
    std::string left_right = input_rml(PadButton::dpad_horizontal, "Left");
    if (menu.device != Device::pad) {
        left_right += key_rml("Right");
    }
    std::string confirm = input_rml(PadButton::south, "Return");
    std::string back = input_rml(PadButton::east, "Escape");
    std::string sections = input_rml(PadButton::left_shoulder, "Q") + input_rml(PadButton::right_shoulder, "E");
    if (port_controls_listening(nullptr, nullptr)) {
        prompt(out, "", menu.model.slot() >= BINDING_PAD_SLOT ? "Press a controller button" : "Press a key or mouse button");
        prompt(out, key_rml("Delete"), "Clear");
        prompt(out, key_rml("F1"), "Cancel");
        return out;
    }
    int row = menu.model.row();
    if (row >= 0 && menu.rows.shape(menu.model.tab(), row).kind == ui::RowKind::binding) {
        prompt(out, up_down, "Move");
        prompt(out, left_right, "Slot");
        prompt(out, confirm, "Change");
        prompt(out, input_rml(PadButton::west, "Delete"), "Clear");
        prompt(out, sections, "Sections");
        prompt(out, back, "Close");
        return out;
    }
    if (menu.model.list_open()) {
        prompt(out, up_down, "Choose");
        prompt(out, confirm, "Pick");
        prompt(out, back, "Cancel");
        return out;
    }
    prompt(out, up_down, "Move");
    prompt(out, left_right, "Change");
    prompt(out, confirm, "Confirm");
    prompt(out, sections, "Sections");
    prompt(out, back, on_mods_tab() && ui::mods_tab_in_page() ? "Back" : "Close");
    return out;
}

// The setup's keys: moving, changing, going on and back a page
std::string setup_prompts_rml() {
    using ui::PadButton;
    std::string out;
    std::string up_down = input_rml(PadButton::dpad_vertical, "Up");
    std::string left_right = input_rml(PadButton::dpad_horizontal, "Left");
    if (menu.device != Device::pad) {
        up_down += key_rml("Down");
        left_right += key_rml("Right");
    }
    std::string confirm = input_rml(PadButton::south, "Return");
    std::string back = input_rml(PadButton::east, "Escape");
    if (menu.setup.model().list_open()) {
        prompt(out, up_down, "Choose");
        prompt(out, confirm, "Pick");
        prompt(out, back, "Cancel");
        return out;
    }
    prompt(out, up_down, "Move");
    if (menu.setup.page() == 0) {
        prompt(out, confirm, "Choose");
        if (menu.setup.again()) {
            prompt(out, back, "Cancel");
        }
        return out;
    }
    bool last = menu.setup.page() + 1 == int(ui::setup_pages().size());
    if (!last) {
        prompt(out, left_right, "Change");
    }
    prompt(out, confirm, "Confirm");
    if (!last) {
        prompt(out, input_rml(PadButton::start, "E"), "Next");
    }
    prompt(out, back, "Back");
    return out;
}

void set_part(const char *id, std::string &last, std::string now) {
    if (now == last) {
        return;
    }
    if (Rml::Element *part = menu.document->GetElementById(id)) {
        part->SetInnerRML(now);
    }
    last = std::move(now);
}

// The logo's colour: its own, lit toward white by a click and fading back (port/ui/res/kf4.rcss: #logo)
void light_logo() {
    LogoClicks &clicks = menu.logo_clicks;
    if (clicks.flash_ms == 0) {
        return;
    }
    Rml::Element *logo = menu.document->GetElementById("logo");
    uint64_t since = SDL_GetTicks() - clicks.flash_from_ms;
    if (logo == nullptr || since >= clicks.flash_ms) {
        clicks.flash_ms = 0;
        if (logo != nullptr) {
            logo->RemoveProperty("image-color"); // (back to the style sheet's)
        }
        return;
    }
    float light = 1.0f - float(since) / float(clicks.flash_ms);
    light *= light; // (quick to fade, slow to settle)
    auto channel = [light](int own) { return int(float(own) + float(255 - own) * light + 0.5f); };
    char colour[32];
    std::snprintf(colour, sizeof(colour), "rgb(%d,%d,%d)", channel(0xa8), channel(0xc4), channel(0xe8));
    logo->SetProperty("image-color", colour);
}

void write_page() {
    if (menu.body_setup != menu.in_setup) {
        menu.document->SetClass("setup", menu.in_setup);
        menu.body_setup = menu.in_setup;
    }
    // (kf4.rcss: a page with an intro has no help column, the rows take its width)
    bool no_help = !menu.in_setup && menu.rows.tab(menu.model.tab()).intro != nullptr;
    if (menu.body_no_help != no_help) {
        menu.document->SetClass("no-help", no_help);
        menu.body_no_help = no_help;
    }
    set_part("version", menu.version_rml, version_rml());
    ui::disc_choice_poll(); // (a disc chosen in the file chooser: checked and added)
    if (!menu.in_setup && ui::mods_tab_poll()) {
        follow_mods_tab(); // (a package chosen in the file chooser: its page)
    }
    if (menu.in_setup) {
        menu.emulator_saves->update(); // (a card chosen with the file chooser: its saves join the page)
        set_part("tabs", menu.tabs_rml, ui::setup_steps_rml(menu.setup));
        set_part("heading", menu.heading_rml, ui::setup_heading_rml(menu.setup));
        set_part("rows", menu.rows_rml, ui::setup_rows_rml(menu.setup, menu.pad_family));
        set_part("help", menu.help_rml, ui::setup_help_rml(menu.setup, menu.pad_family));
        set_part("prompts", menu.prompts_rml, setup_prompts_rml());
        return;
    }
    light_logo();
    set_part("tabs", menu.tabs_rml, tabs_rml());
    set_part("heading", menu.heading_rml, heading_rml());
    set_part("rows", menu.rows_rml, ui::rows_rml(menu.rows, menu.model, menu.pad_family));
    set_part("help", menu.help_rml, ui::help_rml(menu.rows, menu.model));
    set_part("prompts", menu.prompts_rml, prompts_rml());
}

// The focused row (and its open list) into view, after a key moved it; not after the pointer did
void scroll_to_focus() {
    const ui::MenuModel &model = menu.in_setup ? menu.setup.model() : menu.model;
    int row = model.row();
    if (!menu.scroll_wanted || row < 0) {
        return;
    }
    menu.scroll_wanted = false;
    std::string id = "row-" + std::to_string(row);
    if (Rml::Element *element = menu.document->GetElementById(id)) {
        Rml::ScrollIntoViewOptions nearest(Rml::ScrollAlignment::Nearest, Rml::ScrollAlignment::Nearest);
        if (model.list_open()) {
            if (Rml::Element *list = element->GetNextSibling()) {
                list->ScrollIntoView(nearest);
            }
        }
        element->ScrollIntoView(nearest);
    }
}

// ---- Keys and the controller ----------------------------------------------------------------------------------------
int key_input(SDL_Scancode key, Uint16 modifiers) {
    switch (key) {
    case SDL_SCANCODE_UP:
    case SDL_SCANCODE_W:
        return int(ui::MenuInput::up);
    case SDL_SCANCODE_DOWN:
    case SDL_SCANCODE_S:
        return int(ui::MenuInput::down);
    case SDL_SCANCODE_LEFT:
    case SDL_SCANCODE_A:
        return int(ui::MenuInput::left);
    case SDL_SCANCODE_RIGHT:
    case SDL_SCANCODE_D:
        return int(ui::MenuInput::right);
    case SDL_SCANCODE_RETURN:
    case SDL_SCANCODE_KP_ENTER:
    case SDL_SCANCODE_SPACE:
        return int(ui::MenuInput::confirm);
    case SDL_SCANCODE_ESCAPE:
    case SDL_SCANCODE_BACKSPACE:
        return int(ui::MenuInput::back);
    case SDL_SCANCODE_DELETE:
        return int(ui::MenuInput::clear);
    case SDL_SCANCODE_E:
    case SDL_SCANCODE_PAGEDOWN:
        return int(ui::MenuInput::next_tab);
    case SDL_SCANCODE_Q:
    case SDL_SCANCODE_PAGEUP:
        return int(ui::MenuInput::previous_tab);
    case SDL_SCANCODE_TAB:
        return int(modifiers & SDL_KMOD_SHIFT ? ui::MenuInput::previous_tab : ui::MenuInput::next_tab);
    default:
        return -1;
    }
}

bool repeats(int input) {
    return input == int(ui::MenuInput::up) || input == int(ui::MenuInput::down) ||
           input == int(ui::MenuInput::left) || input == int(ui::MenuInput::right);
}

int pad_input(Uint8 button) {
    switch (button) {
    case SDL_GAMEPAD_BUTTON_DPAD_UP:
        return int(ui::MenuInput::up);
    case SDL_GAMEPAD_BUTTON_DPAD_DOWN:
        return int(ui::MenuInput::down);
    case SDL_GAMEPAD_BUTTON_DPAD_LEFT:
        return int(ui::MenuInput::left);
    case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:
        return int(ui::MenuInput::right);
    case SDL_GAMEPAD_BUTTON_SOUTH:
        return int(ui::MenuInput::confirm);
    case SDL_GAMEPAD_BUTTON_EAST:
        return int(ui::MenuInput::back);
    case SDL_GAMEPAD_BUTTON_WEST:
        return int(ui::MenuInput::clear);
    case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER:
        return int(ui::MenuInput::previous_tab);
    case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER:
        return int(ui::MenuInput::next_tab);
    default:
        return -1;
    }
}

void pad_hold(int input) {
    menu.pad_held = repeats(input) ? input : -1;
    menu.pad_next_ms = SDL_GetTicks() + PAD_DELAY_MS;
}

// The left stick past half way, as a direction
int stick_direction() {
    SDL_Gamepad *pad = first_pad();
    if (pad == nullptr) {
        return -1;
    }
    int x = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTX);
    int y = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTY);
    const int half = 16384;
    if (y < -half) {
        return int(ui::MenuInput::up);
    }
    if (y > half) {
        return int(ui::MenuInput::down);
    }
    if (x < -half) {
        return int(ui::MenuInput::left);
    }
    if (x > half) {
        return int(ui::MenuInput::right);
    }
    return -1;
}

// Each picture: a held direction (the d-pad's or the stick's) pressed again
void pad_repeat() {
    int stick = stick_direction();
    if (stick != menu.stick_direction) {
        menu.stick_direction = stick;
        if (stick >= 0) {
            if (SDL_Gamepad *pad = first_pad()) {
                use_pad(SDL_GetGamepadID(pad));
            }
            press(ui::MenuInput(stick));
        }
        pad_hold(stick);
    }
    uint64_t now = SDL_GetTicks();
    if (menu.pad_held >= 0 && now >= menu.pad_next_ms) {
        menu.pad_next_ms = now + PAD_REPEAT_MS;
        press(ui::MenuInput(menu.pad_held));
    }
}

bool is_input(Uint32 type) {
    switch (type) {
    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP:
    case SDL_EVENT_TEXT_INPUT:
    case SDL_EVENT_TEXT_EDITING:
    case SDL_EVENT_MOUSE_MOTION:
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP:
    case SDL_EVENT_MOUSE_WHEEL:
    case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
    case SDL_EVENT_GAMEPAD_BUTTON_UP:
    case SDL_EVENT_GAMEPAD_AXIS_MOTION:
        return true;
    default:
        return false;
    }
}

// L3 + R3 together open and close the menu
bool pad_chord(const SDL_Event &event) {
    if (event.type != SDL_EVENT_GAMEPAD_BUTTON_DOWN && event.type != SDL_EVENT_GAMEPAD_BUTTON_UP) {
        return false;
    }
    bool down = event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN;
    if (event.gbutton.button == SDL_GAMEPAD_BUTTON_LEFT_STICK) {
        menu.l3 = down;
    } else if (event.gbutton.button == SDL_GAMEPAD_BUTTON_RIGHT_STICK) {
        menu.r3 = down;
    } else {
        return false;
    }
    if (down && menu.l3 && menu.r3) {
        use_pad(event.gbutton.which);
        if (!menu.in_setup) {
            toggle_open(!menu.open);
        }
        return true;
    }
    return menu.open;
}

// The hint: how much of it shows now, 0 to 1
float hint_opacity() {
    uint64_t now = SDL_GetTicks();
    const Hint &hint = menu.hint;
    if (hint.until_ms == 0 || now >= hint.until_ms || now < hint.from_ms) {
        return 0.0f;
    }
    uint64_t shown = now - hint.from_ms, left = hint.until_ms - now;
    float in = shown >= HINT_FADE_IN_MS ? 1.0f : float(shown) / float(HINT_FADE_IN_MS);
    float out = left >= HINT_FADE_OUT_MS ? 1.0f : float(left) / float(HINT_FADE_OUT_MS);
    return std::min(in, out);
}

// The hint shown for this long from now, unless the player has found the menu (or a pad script plays: the test
// runs' pictures stay as they were)
void show_hint(uint64_t ms) {
    if (menu.hint.found || port_options.input != nullptr || menu.open) {
        return;
    }
    uint64_t now = SDL_GetTicks();
    if (hint_opacity() <= 0.0f) {
        menu.hint.from_ms = now; // (fading in; one already showing stays)
    }
    menu.hint.until_ms = now + ms;
}

// The hint's keys, for the input in use: F1, or the controller's L3 + R3 as its family's pictures
std::string hint_rml() {
    std::string out;
    if (menu.device == Device::pad) {
        out += ui::pad_glyph_rml(menu.pad_family, ui::PadButton::left_stick);
        out += "<plus>+</plus>";
        out += ui::pad_glyph_rml(menu.pad_family, ui::PadButton::right_stick);
    } else {
        out += key_rml("F1");
    }
    return out + "<what>Settings</what>";
}

// While the hint shows, it follows the input the player uses
void hint_follows(const SDL_Event &event) {
    if (menu.open || hint_opacity() <= 0.0f) {
        return;
    }
    if (event.type == SDL_EVENT_KEY_DOWN) {
        menu.device = Device::keyboard;
    } else if (event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
        use_pad(event.gbutton.which);
    }
}

// The document as the menu is now: closed, only the hint (or nothing); open, the window
void show_state(float hint) {
    Rml::ElementDocument &document = *menu.document;
    document.SetClass("closed", !menu.open);
    if (Rml::Element *element = document.GetElementById("hint")) {
        if (hint > 0.0f) {
            set_part("hint", menu.hint_rml, hint_rml());
        }
        element->SetClass("shown", hint > 0.0f);
        char opacity[16];
        std::snprintf(opacity, sizeof(opacity), "%.3f", double(hint));
        element->SetProperty("opacity", opacity);
    }
    if (Rml::Element *element = document.GetElementById("notice")) {
        const std::string text = notice_now();
        std::string rml;
        escaped(rml, text);
        set_part("notice", menu.notice_rml, rml);
        element->SetClass("shown", !text.empty());
    }
    if (Rml::Element *element = document.GetElementById("building")) {
        const std::string text = building_now();
        set_part("building", menu.building_rml, text);
        element->SetClass("shown", !text.empty());
    }
}

// The right button: on a binding's slot, clears it; anywhere else, Back
void right_click() {
    int slot = 0, row = 0;
    Rml::Element *over = menu.context->GetHoverElement();
    if (find_attribute(over, "data-slot", slot) && find_attribute(over, "data-row", row)) {
        menu.model.point_at_row(row);
        if (menu.model.row() == row) {
            while (menu.model.slot() < slot) {
                menu.model.press(ui::MenuInput::right);
            }
            while (menu.model.slot() > slot) {
                menu.model.press(ui::MenuInput::left);
            }
            menu.model.press(ui::MenuInput::clear);
        }
        return;
    }
    press(ui::MenuInput::back);
}

// A binding made or cleared while a slot waited (by port/sdk/controls.c, which took the key): saved
void watch_listening() {
    bool listening = port_controls_listening(nullptr, nullptr) != 0;
    if (menu.was_listening && !listening) {
        port_settings_changed();
        port_menu_sound(PORT_MENU_SOUND_CONFIRM);
    }
    menu.was_listening = listening;
}

// a mouse position in SDL's window units to the menu's pixels
int mouse_x(float x) {
    return int(x * menu.pixels_per_unit);
}

// The setup's page of that id, or -1
int setup_page_of(std::string_view id) {
    std::span<const ui::SetupPage> pages = ui::setup_pages();
    for (size_t page = 0; page < pages.size(); page++) {
        if (id == pages[page].id) {
            return int(page);
        }
    }
    return -1;
}

// The setup shows at this start: not gone through yet (or KF4_SETUP=1), and no pad script plays (test runs' pictures
// stay as they were) nor do test pictures
bool setup_due_now() {
    const char *forced = std::getenv("KF4_SETUP");
    if (port_options.input != nullptr || std::getenv("KF4_OVERLAY_SHOT") != nullptr) {
        return false;
    }
    return ui::setup_due(port_settings.setup_version, forced != nullptr && std::strcmp(forced, "1") == 0);
}

// A file dropped on the window: a mod package's install page on the Mods tab, the menu opened for it
void offer_dropped(const char *path) {
    std::fprintf(stderr, "[ui] a file dropped on the window: %s\n", path);
    int mods = menu.rows.tab_of("mods");
    if (mods < 0) {
        return;
    }
    if (!menu.open) {
        toggle_open(true);
    }
    menu.model.click_tab(mods);
    ui::mods_tab_offer(path);
    follow_mods_tab();
}

// A link from the mods site: the Mods tab gets the mod, the menu opened for it
void offer_link(const std::string &link) {
    int mods = menu.rows.tab_of("mods");
    if (mods < 0) {
        return;
    }
    if (!menu.open) {
        toggle_open(true);
    }
    menu.model.click_tab(mods);
    ui::mods_tab_offer_link(link.c_str());
    follow_mods_tab();
}

std::filesystem::path data_folder() {
    const char *data = port_data_dir();
    return std::filesystem::path(reinterpret_cast<const char8_t *>(data != nullptr ? data : ""));
}

// A link the launcher handed over (port/include/port/mod_link_request.hpp), looked for once a second once play has
// begun, while the setup does not show
void take_mod_link() {
    if (!menu.ready || menu.in_setup || menu.hint.waiting || port_mod_page_open() != nullptr) {
        return;
    }
    uint64_t now = SDL_GetTicks();
    if (now < menu.next_link_look_ms) {
        return;
    }
    menu.next_link_look_ms = now + 1000;
    // (claimed again until it is had: after a restart on Windows the game before may hold it for a moment)
    port::game_running_claim(data_folder());
    if (std::optional<std::string> link = port::mod_link_request_take(data_folder())) {
        offer_link(*link);
    }
}

void quit() {
    if (!menu.ready) {
        return;
    }
    menu.ready = false;
    Rml::Shutdown();
}

} // namespace

// ---- The port's side ------------------------------------------------------------------------------------------------
const ui::Frame *player_ui_frame() {
    return menu.drawn ? &menu.recorder.frame() : nullptr;
}

extern "C" void port_player_ui_init(void *sdl_window) {
    if (menu.ready || menu.undrawable || !port_settings_active()) {
        return;
    }
    menu.window = static_cast<SDL_Window *>(sdl_window);
    menu.thread = std::this_thread::get_id();
    menu.system.set_language(port_own_language()); // (the disc is open)
    Rml::SetSystemInterface(&menu.system);
    Rml::SetFileInterface(&menu.files);
    menu.recorder.set_images(&menu.images);
    Rml::SetRenderInterface(&menu.recorder);
    if (!Rml::Initialise()) {
        std::fprintf(stderr, "[ui] RmlUi did not start: no player menu\n");
        return;
    }
    ui::register_profiler_charts();
    menu.context = Rml::CreateContext("menu", Rml::Vector2i(1280, 720));
    if (menu.context == nullptr || !ui::load_fonts() || !load_pad_fonts() ||
        (menu.document = menu.context->LoadDocument("menu.rml")) == nullptr) {
        std::fprintf(stderr, "[ui] the menu's document did not load: no player menu\n");
        Rml::Shutdown();
        return;
    }
    // the window in the game's own panel and frame when the disc has them (kf4.rcss: body.game-art)
    menu.document->SetClass("game-art", ui::game_menu_art_on_disc());
    menu.document->AddEventListener(Rml::EventId::Mouseover, &menu.pointer);
    menu.document->AddEventListener(Rml::EventId::Mousedown, &menu.pointer);
    menu.document->Show();
    menu.profiler.load(*menu.context); // (without it, no profiler; the menu all the same)
    menu.model.open_at(0);
    ui::mods_tab_start(); // the Mods tab from the mod list (port/ui/mods_rows.cpp)
    menu.ready = true;
    // the launcher hands a mods site's link to this game, not a new one (port/include/port/mod_link_request.hpp)
    if (!port::game_running_claim(data_folder())) {
        std::fprintf(stderr, "[ui] another Holyland is running: mods site links go to it\n");
    }
    // the setup's tables against the menu's rows (setup_pages.hpp)
    std::string problems = ui::setup_problems(ui::find_setting_row);
    if (!problems.empty()) {
        std::fprintf(stderr, "[ui] setup: %s\n", problems.c_str());
    }
    // the hint from the start of play (show_hint: not under a pad script)
    menu.hint.waiting = port_options.input == nullptr;
    std::atexit(quit);
    std::fprintf(stderr, "[ui] F1 (or L3 + R3) opens the menu\n");
}

extern "C" int port_player_ui_event(const void *sdl_event) {
    const SDL_Event &event = *static_cast<const SDL_Event *>(sdl_event);
    if (!menu.ready) {
        return 0;
    }
    if (event.type == SDL_EVENT_GAMEPAD_ADDED) {
        // a controller connected: its own keys for the menu (L3 + R3), for a while (from the start of play, if
        // play has not started: the controllers connected at the start come as these too)
        use_pad(event.gdevice.which);
        if (!menu.hint.waiting) {
            show_hint(HINT_AGAIN_MS);
        }
    }
    hint_follows(event);
    if (menu.profiler.event(event)) {
        menu.document->PullToFront(); // (the menu stays over the profiler)
        return 1;
    }
    if (port_mod_page_open() != nullptr) { // a mod's page has the keys while it is open (the menu stays closed)
        if (event.type == SDL_EVENT_KEY_DOWN && event.key.scancode == SDL_SCANCODE_F1) {
            return 1;
        }
        SDL_Event copy = event;
        return port_mod_event(HL_EVENT_UI_INPUT, &copy) || is_input(event.type);
    }
    if (event.type == SDL_EVENT_KEY_DOWN && event.key.scancode == SDL_SCANCODE_F1) {
        if (!event.key.repeat && !menu.in_setup) { // (the setup closes from its own pages only)
            menu.device = Device::keyboard;
            toggle_open(!menu.open);
        }
        return 1;
    }
    if (pad_chord(event)) {
        return 1;
    }
    if (event.type == SDL_EVENT_DROP_FILE && event.drop.data != nullptr && !menu.in_setup) {
        offer_dropped(event.drop.data);
        return 1;
    }
    if (!menu.open) {
        return 0;
    }
    switch (event.type) {
    case SDL_EVENT_KEY_DOWN: {
        if (event.key.scancode == SDL_SCANCODE_F11) {
            return 0; // (full screen: port/overlay/overlay.cpp's key, the menu open or not)
        }
        int input = key_input(event.key.scancode, event.key.mod);
        if (input >= 0 && (!event.key.repeat || repeats(input))) {
            menu.device = Device::keyboard;
            press(ui::MenuInput(input));
        }
        break;
    }
    case SDL_EVENT_GAMEPAD_BUTTON_DOWN: {
        use_pad(event.gbutton.which);
        if (event.gbutton.button == SDL_GAMEPAD_BUTTON_START) {
            if (menu.in_setup) {
                press(ui::MenuInput::next_tab); // (the setup's next page)
            } else {
                toggle_open(false);
            }
            break;
        }
        int input = pad_input(event.gbutton.button);
        if (input >= 0) {
            press(ui::MenuInput(input));
            pad_hold(input);
        }
        break;
    }
    case SDL_EVENT_GAMEPAD_BUTTON_UP:
        if (pad_input(event.gbutton.button) == menu.pad_held) {
            menu.pad_held = -1;
        }
        break;
    case SDL_EVENT_MOUSE_MOTION:
        menu.context->ProcessMouseMove(mouse_x(event.motion.x), mouse_x(event.motion.y), 0);
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        menu.context->ProcessMouseMove(mouse_x(event.button.x), mouse_x(event.button.y), 0);
        if (event.button.button == SDL_BUTTON_RIGHT) {
            right_click();
        } else if (event.button.button == SDL_BUTTON_LEFT) {
            menu.context->ProcessMouseButtonDown(0, 0);
        }
        break;
    case SDL_EVENT_MOUSE_BUTTON_UP:
        if (event.button.button == SDL_BUTTON_LEFT) {
            menu.context->ProcessMouseButtonUp(0, 0);
        }
        break;
    case SDL_EVENT_MOUSE_WHEEL:
        menu.context->ProcessMouseWheel(Rml::Vector2f(0.0f, float(-event.wheel.y)), 0);
        break;
    default:
        break;
    }
    play_cue();
    return is_input(event.type);
}

extern "C" int port_player_ui_ready(void) {
    return menu.ready;
}

extern "C" int port_player_ui_open(void) {
    return menu.ready && (menu.open || port_mod_page_open() != nullptr);
}

extern "C" int port_player_ui_pauses(void) {
    return menu.ready && menu.open; // (a mod's page keeps the game running: the mod holds the world if it wants)
}

// The mods are asked each picture whether their pages open (HL_EVENT_UI_POLL), once a vblank, and only on the menus'
// thread: a mod loads and shows its RmlUi pages there, and RmlUi and its fonts are that thread's alone
void poll_mods() {
    static uint64_t polled = UINT64_MAX;
    if (!menu.ready || std::this_thread::get_id() != menu.thread || polled == port_vblank_count()) {
        return;
    }
    polled = port_vblank_count();
    HlUiPoll poll = {menu.open ? 1 : 0};
    port_mod_event(HL_EVENT_UI_POLL, &poll);
}

extern "C" int port_player_ui_visible(void) {
    poll_mods();
    // (a hint waiting for the start of play: port_player_ui_draw watches for it)
    return menu.ready && (menu.open || menu.hint.waiting || hint_opacity() > 0.0f || !notice_now().empty() ||
                          !building_now().empty() || menu.profiler.shown() || port_mod_page_open() != nullptr);
}

extern "C" void *port_player_ui_context(void) {
    return menu.ready ? menu.context : nullptr;
}

extern "C" int port_player_ui_menu_open(void) {
    return menu.ready && menu.open;
}

extern "C" float port_player_ui_scale(void) {
    return menu.pixels_per_unit;
}

extern "C" int port_player_ui_show(const char *tab_id) {
    if (!menu.ready) {
        return 0;
    }
    if (tab_id == nullptr) {
        menu.in_setup = false;
        set_open(false);
        return 1;
    }
    // "graphics:down.down.confirm": the tab, then those presses; "setup-hands:right": the setup's page
    std::string_view spec = tab_id;
    size_t colon = spec.find(':');
    std::string target(spec.substr(0, colon));
    if (target.rfind("setup-", 0) == 0) {
        int page = setup_page_of(target.substr(6));
        if (page < 0) {
            return 0;
        }
        start_setup(ui::SetupStart::first);
        menu.setup.show_page(page);
    } else {
        int tab = menu.rows.tab_of(target.c_str());
        if (tab < 0) {
            return 0;
        }
        menu.in_setup = false;
        set_open(true);
        if (port_controls_listening(nullptr, nullptr)) {
            port_controls_listen_cancel();
        }
        ui::mods_tab_leave(); // (each picture from the Mods list)
        menu.model.open_at(tab);
    }
    static const char *const names[] = {"up", "down", "left", "right", "confirm", "back", "next", "previous", "clear"};
    for (spec = colon == std::string_view::npos ? std::string_view() : spec.substr(colon + 1); !spec.empty();) {
        size_t end = spec.find('.');
        std::string_view name = spec.substr(0, end);
        // as if that controller (or the keyboard) were used last: whose buttons the prompts show
        static const struct {
            const char *name;
            ui::PadFamily family;
        } pads[] = {{"xbox", ui::PadFamily::xbox},
                    {"playstation", ui::PadFamily::playstation},
                    {"nintendo", ui::PadFamily::nintendo}};
        for (const auto &pad : pads) {
            if (name == pad.name) {
                menu.device = Device::pad;
                menu.pad_family = pad.family;
            }
        }
        if (name == "keyboard") {
            menu.device = Device::keyboard;
        }
        for (size_t i = 0; i < std::size(names); i++) {
            if (name == names[i]) {
                press(ui::MenuInput(i));
            }
        }
        spec = end == std::string_view::npos ? std::string_view() : spec.substr(end + 1);
    }
    menu.model.take_cue(); // (the test pictures' presses make no sound)
    menu.setup.take_cue();
    return 1;
}

extern "C" void port_player_ui_run_setup(void) {
    menu.setup_wanted = menu.ready; // (once the press that chose it is done: press, PointerEvents)
}

extern "C" void port_player_ui_close(void) {
    menu.close_wanted = menu.ready && menu.open; // (once the press that chose it is done, as Run setup again)
}

extern "C" void port_player_ui_notice(const char *text, unsigned ms) {
    std::lock_guard<std::mutex> hold(notice.lock);
    notice.text = text != nullptr ? text : "";
    notice.follow = nullptr;
    notice.until_ms = SDL_GetTicks() + ms;
}

extern "C" void port_player_ui_notice_follow(const char *(*text)(void), unsigned ms) {
    std::lock_guard<std::mutex> hold(notice.lock);
    notice.text.clear();
    notice.follow = text;
    notice.until_ms = SDL_GetTicks() + ms;
}

extern "C" void port_player_ui_profiler_show(int shown) {
    if (menu.ready && shown != int(menu.profiler.shown())) {
        menu.profiler.show(shown != 0);
        menu.document->PullToFront();
    }
}

extern "C" void port_player_ui_cannot_draw(void) {
    menu.undrawable = true;
    if (menu.ready) {
        std::fprintf(stderr, "[ui] the menu cannot be drawn: it is stopped (no F1 menu, no first-start setup)\n");
    }
    menu.open = false;
    menu.in_setup = false;
    quit();
}

extern "C" int port_player_ui_setup_open(void) {
    return menu.ready && menu.open && menu.in_setup;
}

extern "C" void port_player_ui_vblank(void) {
    poll_mods(); // (each vblank on the menus' thread, before its picture is drawn, whichever thread shows pictures)
    take_mod_link();
}

extern "C" void port_player_ui_draw(int width, int height) {
    menu.drawn = false;
    if (!port_player_ui_visible() || width <= 0 || height <= 0) {
        return;
    }
    if (menu.hint.waiting && port_vblank_count() < HINT_START_VBLANK && !menu.profiler.shown()) {
        return;
    }
    if (menu.hint.waiting && port_vblank_count() >= HINT_START_VBLANK) {
        menu.hint.waiting = false;
        // play has started: the hint for the controller already connected, if one is (L3 + R3 is the harder to guess)
        if (SDL_Gamepad *pad = first_pad()) {
            use_pad(SDL_GetGamepadID(pad));
        }
        if (setup_due_now()) {
            start_setup(ui::SetupStart::first); // (in place of the hint: the setup's last page names the keys)
        } else {
            show_hint(HINT_MS);
        }
    }
    int units_w = 0, units_h = 0;
    SDL_GetWindowSize(menu.window, &units_w, &units_h);
    menu.pixels_per_unit = units_w > 0 ? float(width) / float(units_w) : 1.0f;
    // the menu's 1200 x 740 dp window fitted to the game's window, with a margin
    float dp = std::max(std::min(float(width) / 1260.0f, float(height) / 780.0f), 0.4f);

    menu.recorder.begin_frame(width, height);
    menu.context->SetDimensions(Rml::Vector2i(width, height));
    menu.context->SetDensityIndependentPixelRatio(dp);
    menu.profiler.update();
    HlUiSize size = {width, height};
    bool page = port_mod_page_open() != nullptr;
    if (page) { // a mod's page, the menu hidden under it
        menu.document->Hide();
        port_mod_event(HL_EVENT_UI_BEFORE, &size);
    } else {
        menu.document->Show();
        show_state(hint_opacity());
        if (menu.open) {
            pad_repeat();
            play_cue();
            watch_listening();
            write_page();
        }
    }
    menu.context->Update();
    if (page) {
        port_mod_event(HL_EVENT_UI_AFTER, &size);
    } else if (menu.open) {
        scroll_to_focus();
    }
    menu.context->Render();
    menu.recorder.end_frame();
    menu.drawn = true;
}
