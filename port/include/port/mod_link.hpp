// A mod from its page on verdite.org, for the Mods tab to install (docs/port/MODS.md, "Installing from the mods site").
// The page's Install button is a link, holyland://install/<id>, which reaches the game through the launcher
// (port/include/port/mod_link_request.hpp). The game fetches the site's entry for that mod (<site><id>/entry.json)
// and its signature (entry.json.sig: Ed25519 over the entry's exact bytes by the mod list key, mod_list_key.h, as 128
// hex digits and a line end), checks the entry is a Holyland mod's, downloads its package and checks its size and
// SHA-256, and looks inside it (port/include/port/mods_install.h). The Mods tab then shows the package's install page,
// as for a .hlmod dropped on the window. The entry's fields are the site's (verdite.org: src/data/mod-entry.ts).
// C++17.
#pragma once

#include <array>
#include <atomic>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <thread>

#include "port/https.hpp"
#include "port/mods_install.h"

namespace port {

// The mod's id in an install link ("holyland://install/hello" -> "hello"; a '/' after it is allowed), by the site's
// rule for ids: a lowercase letter or digit, then 1 to 39 of them or '-'. nullopt for anything else.
std::optional<std::string> mod_link_id(std::string_view link);

// Where install links' entries come from: verdite.org, or a test's site (KF4_MODS_URL with KF4_MODS_KEY)
struct ModSource {
    std::string site;                 // ends in '/': <site><id>/entry.json; also each mod's page, <site><id>/
    std::string download_prefix;      // what a download's address must start with ("https://"; a test's "file://")
    std::array<std::uint8_t, 32> key; // the Ed25519 key the entries must be signed with
};
ModSource mod_source();

// A mod's entry, as checked
struct ModEntry {
    std::string id;
    std::string name;
    std::string url;    // its package
    std::string sha256; // the package's, 64 lowercase hex digits
    std::string folder; // the one folder in the package: the mod's id in the mods folder
    std::uint64_t size_bytes = 0;
};

// The entry `text` for the mod `id`, if `signature` (the .sig file's text) is the source's key's over exactly those
// bytes and the entry is a Holyland mod's with a download this program takes; nullopt, with why for the player,
// otherwise
std::optional<ModEntry> checked_mod_entry(std::string_view id, const std::string &text, const std::string &signature,
                                          const ModSource &source, std::string &why);

// How a fetch downloads a file: port::https_download's work (a test's pretend site). "" when it is all at `to`.
using ModDownload = std::function<std::string(std::string_view url, const std::filesystem::path &to,
                                              std::uint64_t max_bytes, const HttpsProgress &progress)>;

// What a fetch is doing, told from its thread
class ModFetchProgress {
public:
    virtual ~ModFetchProgress() = default;
    virtual void stage(std::string_view what) = 0;
    virtual bool bytes(std::uint64_t done_bytes, std::uint64_t total_bytes) = 0; // false stops it
};

// A mod fetched and checked, not yet installed
struct FetchedMod {
    std::filesystem::path package; // the download; empty when it failed (why)
    ModEntry entry;
    PortModPackage about{};        // what the package holds (its replaces: as against the mods folder)
    std::string why;
};

// The mod `id`'s entry fetched and checked, its package downloaded to `to` and checked, and looked inside. On a
// failure nothing is left at `to`. Any thread.
FetchedMod fetch_checked_mod(const ModDownload &download, const ModSource &source, std::string_view id,
                             const std::filesystem::path &to, const std::filesystem::path &mods_folder,
                             ModFetchProgress &progress);

// One link's fetch from verdite.org (mod_source), on a thread of its own; the rest on the game's thread
class ModLinkFetch final : private ModFetchProgress {
public:
    enum class State { working, ready, failed };
    struct View {
        State state;
        std::string stage;
        std::uint64_t done_bytes, total_bytes;
        std::string why; // failed: why
    };

    // the package downloaded to `to`
    ModLinkFetch(std::string id, std::filesystem::path to, std::filesystem::path mods_folder);
    ModLinkFetch(const ModLinkFetch &) = delete;
    ModLinkFetch &operator=(const ModLinkFetch &) = delete;
    ~ModLinkFetch(); // stops the download, waits for it, and removes what it downloaded

    View view() const;
    // ready: what was fetched (the install page shows it, and installs its package)
    const FetchedMod &fetched() const { return fetched_; }

private:
    void stage(std::string_view what) override;
    bool bytes(std::uint64_t done_bytes, std::uint64_t total_bytes) override;

    std::filesystem::path to_;
    mutable std::mutex mutex_;
    View view_{State::working, "Starting", 0, 0, {}};
    FetchedMod fetched_; // written by the thread before ready, read only after
    std::atomic<bool> stopping_{false};
    std::thread thread_;
};

} // namespace port
