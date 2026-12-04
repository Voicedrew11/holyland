// The update notice in the overlay (update_badge.h). The rules are port/platform/update_notice.c, shared with
// the launcher; this file reads the two files and draws.
#include "update_badge.h"

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>

#include <SDL3/SDL.h>
#ifdef _WIN32
#include <windows.h>
#endif

#include "cJSON.h"
#include "imgui.h"

#include "port/own_text.h"

extern "C" {
#include "port/file_replace.h"
#include "port/platform.h"
#include "port/player_ui.h"
#include "port/settings.h"
#include "port/update_offer.h"
#include "port/update_notice.h"
#include "port/version.h"
}

#if __has_include("build_rev.h")
#include "build_rev.h" // KF4_BUILD_REV (tools/build_rev.cmake)
#endif
#ifndef KF4_BUILD_REV
#define KF4_BUILD_REV "unknown"
#endif

namespace {

constexpr const char *kProductName = "Holyland"; // what players see it called (launcher/product.h)
constexpr unsigned kPollEveryMs = 5000;
constexpr unsigned kPollForMs = 60000;

UpdateRelease release;
std::string skipped;
bool due;
bool polled_once;
unsigned next_poll_ms;
unsigned first_poll_ms;

std::string data_path(const char *name) {
    return std::string(port_data_dir()) + "/" + name;
}

// a small text file whole; "" when missing (the files are a few hundred bytes)
std::string read_small(const std::string &path) {
    std::string text;
    FILE *f = std::fopen(path.c_str(), "rb");
    if (f == nullptr)
        return text;
    char buffer[4096];
    size_t got = std::fread(buffer, 1, sizeof(buffer) - 1, f);
    std::fclose(f);
    text.assign(buffer, got);
    return text;
}

void read_skipped() {
    skipped.clear();
    std::string text = read_small(data_path("launcher.json"));
    cJSON *root = cJSON_Parse(text.c_str());
    const cJSON *item = cJSON_GetObjectItemCaseSensitive(root, "skipped");
    if (cJSON_IsString(item))
        skipped = item->valuestring;
    cJSON_Delete(root);
}

// written whole, then put in place, so a crash never leaves half a file (as settings.json)
bool replace_file(const std::string &from, const std::string &to) {
    return port_replace_file(from.c_str(), to.c_str()) != 0;
}

void skip_this_version() {
    std::string path = data_path("launcher.json");
    std::string old = read_small(path);
    char text[4096];
    if (!update_skip_in_launcher_json(old.empty() ? nullptr : old.c_str(), release.tag, text, sizeof(text)))
        return;
    std::string temp = path + ".tmp";
    FILE *f = std::fopen(temp.c_str(), "wb");
    if (f == nullptr)
        return;
    bool written = std::fputs(text, f) >= 0;
    written = std::fclose(f) == 0 && written;
    if (!written || !replace_file(temp, path)) {
        std::remove(temp.c_str());
        return;
    }
    skipped = release.tag;
    due = false;
}

// update-request.json: the launcher installs `release` once the game has quit
bool ask_launcher_to_update() {
    char text[256];
    if (!update_request_format(release.tag, text, sizeof(text)))
        return false;
    std::string path = data_path("update-request.json");
    std::string temp = path + ".tmp";
    FILE *f = std::fopen(temp.c_str(), "wb");
    if (f == nullptr)
        return false;
    bool written = std::fputs(text, f) >= 0;
    written = std::fclose(f) == 0 && written;
    if (!written || !replace_file(temp, path)) {
        std::remove(temp.c_str());
        return false;
    }
    return true;
}

enum OfferAnswer { kOfferWaiting = 0, kOfferUpdate = 1, kOfferSkip = 2, kOfferLater = 3, kOfferNoBox = 4 };

// The pop-up runs on a thread of its own (the offer's thread): the system's dialog (zenity on Linux, the system's
// own on Windows) waits for the player while the game goes on drawing and stays responsive. Its answer is read
// on the game's thread (take_offer_answer).
std::atomic<int> offer_answer{kOfferWaiting};
bool offer_open;

void show_offer(std::string title, std::string message) { // the offer's thread
    const SDL_MessageBoxButtonData buttons[] = {
        {SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, kOfferUpdate, port_own_text("Update")},
        {0, kOfferSkip, port_own_text("Skip this version")},
        {SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, kOfferLater, port_own_text("Later")},
    };
    SDL_MessageBoxData box{};
    box.flags = SDL_MESSAGEBOX_INFORMATION | SDL_MESSAGEBOX_BUTTONS_LEFT_TO_RIGHT;
    box.window = nullptr; // (a parent would tie it to the game's thread)
    box.title = title.c_str();
    box.message = message.c_str();
    box.numbuttons = (int)(sizeof(buttons) / sizeof(buttons[0]));
    box.buttons = buttons;
    int chosen = kOfferLater;
    if (!SDL_ShowMessageBox(&box, &chosen)) {
        std::fprintf(stderr, "[update] no pop-up: %s\n", SDL_GetError());
        chosen = kOfferNoBox;
    }
    offer_answer = chosen;
}

} // namespace

void update_badge_update_now() {
    if (!due)
        return;
    if (!ask_launcher_to_update()) {
        std::fprintf(stderr, "[update] could not write update-request.json in %s\n", port_data_dir());
        return;
    }
    std::fprintf(stderr, "[update] the player chose to update to %s: quitting for the launcher\n", release.tag);
    // the game's own way out (port/sdk/libpad.c): the same as closing the window
    SDL_Event quit{};
    quit.type = SDL_EVENT_QUIT;
    SDL_PushEvent(&quit);
}

// what the player chose in the pop-up, once it is closed; the game's thread
static void take_offer_answer() {
    if (!offer_open)
        return;
    int answer = offer_answer.exchange(kOfferWaiting);
    if (answer == kOfferWaiting)
        return;
    offer_open = false;
    switch (answer) {
    case kOfferUpdate:
        update_badge_update_now();
        break;
    case kOfferSkip:
        std::fprintf(stderr, "[update] the player skipped %s\n", release.tag);
        skip_this_version();
        break;
    case kOfferNoBox:
        // no pop-up on this desktop: the F1 menu's General tab has the same choices
        port_player_ui_show("general");
        break;
    default:
        std::fprintf(stderr, "[update] the player chose later\n");
        break;
    }
}

void port_update_title() {
    static bool offered;
    if (offered || !due)
        return;
    offered = true;
    offer_open = true;
    std::string message = port_own_format("%s %s is available. You have %s.", kProductName, release.tag, port_version);
    std::thread(show_offer, std::string(port_own_text("Update available")), std::move(message)).detach();
}

bool update_badge_poll(unsigned now_ms) {
    take_offer_answer();
    if (!polled_once) {
        polled_once = true;
        first_poll_ms = now_ms;
    } else if ((int)(now_ms - next_poll_ms) < 0 || now_ms - first_poll_ms > kPollForMs || due) {
        return false;
    }
    next_poll_ms = now_ms + kPollEveryMs;
    std::string text = read_small(data_path("update.json"));
    update_cache_parse(text.empty() ? nullptr : text.c_str(), &release);
    read_skipped();
    due = update_notice_due(&release, port_version, skipped.c_str()) != 0 &&
          !update_left_to_recomplauncher(std::getenv("RECOMPLAUNCHER"));
    if (due)
        std::fprintf(stderr, "[update] %s %s is out (this is %s): %s\n", kProductName, release.tag, port_version, release.url);
    return due;
}

const char *update_badge_version_line() {
    static char line[128];
    if (port_version[0] != 0)
        std::snprintf(line, sizeof(line), "%s %s", kProductName, port_version);
    else
        std::snprintf(line, sizeof(line), port_own_text("%s (developer's build %s)"), kProductName, KF4_BUILD_REV);
    return line;
}

bool update_badge_due() {
    return due;
}

const char *update_badge_summary() {
    static char summary[256];
    std::snprintf(summary, sizeof(summary), port_own_text("%s %s is out. You have %s. Your settings and saves are kept."),
                  kProductName, release.tag, port_version[0] != 0 ? port_version : port_own_text("a developer's build"));
    return summary;
}

void update_badge_open_page() {
    if (due && !SDL_OpenURL(release.url)) {
        std::fprintf(stderr, "[update] could not open %s: %s\n", release.url, SDL_GetError());
    }
}

void update_badge_skip() {
    if (due) {
        skip_this_version();
    }
}
