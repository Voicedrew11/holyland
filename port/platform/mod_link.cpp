// A mod from its page on verdite.org (port/include/port/mod_link.hpp)
#include "port/mod_link.hpp"
#include "port/own_text.h" // OWN_WORD

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <system_error>

#include "port/mod_list_key.h"
#include "port/sha256.hpp"

extern "C" {
#include "cJSON.h"
#include "monocypher-ed25519.h"
}

namespace port {

namespace fs = std::filesystem;

namespace {

constexpr std::uint64_t kEntryMaxBytes = 64 * 1024;
constexpr std::uint64_t kModMaxBytes = 512ull * 1024 * 1024;
constexpr const char *kSite = "https://verdite.org/mods/holyland/";
constexpr const char *kGame = "holyland"; // the entry's "game": the site's name for this port (its mod-games.ts)
constexpr const char *kUserAgent = "holyland-game";

bool id_char(char c, bool first) {
    return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || (!first && c == '-');
}

bool is_sha256(const std::string &text) {
    if (text.size() != 64)
        return false;
    for (char c : text)
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f')))
            return false;
    return true;
}

void remove_quietly(const fs::path &file) {
    std::error_code error;
    fs::remove(file, error);
}

// a small file of the site, through a file beside the download; stopped as the download is
std::optional<std::string> fetch_small(const ModDownload &download, const std::string &url, const fs::path &through,
                                       ModFetchProgress &progress) {
    std::string why = download(url, through, kEntryMaxBytes, [&progress](std::uint64_t, std::uint64_t) {
        return progress.bytes(0, 0); // (its bytes not shown: the stage is what the player sees)
    });
    if (!why.empty())
        return std::nullopt;
    std::string text;
    {
        std::ifstream in(through, std::ios::binary);
        text.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    }
    remove_quietly(through);
    return text;
}

int hex_digit(char c) {
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    return -1;
}

// `text`'s bytes, exactly 2 * size hex digits with spaces or line ends around them; false for anything else
bool hex_bytes(std::string_view text, std::uint8_t *out, std::size_t size) {
    auto space = [](char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; };
    while (!text.empty() && space(text.front()))
        text.remove_prefix(1);
    while (!text.empty() && space(text.back()))
        text.remove_suffix(1);
    if (text.size() != 2 * size)
        return false;
    for (std::size_t i = 0; i < size; i++) {
        int high = hex_digit(text[2 * i]), low = hex_digit(text[2 * i + 1]);
        if (high < 0 || low < 0)
            return false;
        out[i] = std::uint8_t(high << 4 | low);
    }
    return true;
}

// `signature_hex` (the .sig file: 128 hex digits and a line end) is `key`'s Ed25519 signature over exactly `text`
bool signed_by(const std::array<std::uint8_t, 32> &key, const std::string &text, const std::string &signature_hex) {
    std::uint8_t signature[64];
    if (!hex_bytes(signature_hex, signature, sizeof(signature)))
        return false;
    return crypto_ed25519_check(signature, key.data(), reinterpret_cast<const std::uint8_t *>(text.data()),
                                text.size()) == 0;
}

// a string field of `object`, or ""
std::string text_of(const cJSON *object, const char *name) {
    const cJSON *item = cJSON_GetObjectItemCaseSensitive(object, name);
    return cJSON_IsString(item) && item->valuestring != nullptr ? item->valuestring : "";
}

FetchedMod failed(std::string why) {
    FetchedMod fetched;
    fetched.why = std::move(why);
    return fetched;
}

} // namespace

std::optional<std::string> mod_link_id(std::string_view link) {
    constexpr std::string_view prefix = "holyland://install/";
    if (link.substr(0, prefix.size()) != prefix)
        return std::nullopt;
    std::string_view id = link.substr(prefix.size());
    if (!id.empty() && id.back() == '/')
        id.remove_suffix(1);
    if (id.size() < 2 || id.size() > 40)
        return std::nullopt;
    for (std::size_t i = 0; i < id.size(); i++)
        if (!id_char(id[i], i == 0))
            return std::nullopt;
    return std::string(id);
}

ModSource mod_source() {
    // a test's site (docs/port/MODS.md, "Testing an install link"): its entries, their files and its key, together
    const char *test_url = std::getenv("KF4_MODS_URL");
    const char *test_key = std::getenv("KF4_MODS_KEY");
    if (test_url != nullptr && *test_url != 0) {
        ModSource source{test_url, "file://", {}};
        if (source.site.back() != '/')
            source.site += '/';
        if (test_key == nullptr || !hex_bytes(test_key, source.key.data(), source.key.size()))
            source.key = {}; // no key: nothing is signed by all zeros, so nothing is installed
        return source;
    }
    return ModSource{kSite, "https://", kModListKey};
}

std::optional<ModEntry> checked_mod_entry(std::string_view id, const std::string &text, const std::string &signature,
                                          const ModSource &source, std::string &why) {
    if (!signed_by(source.key, text, signature)) {
        why = OWN_WORD("The mod's listing is not signed by verdite.org's mod list, so it was not trusted. Nothing was "
                       "installed.");
        return std::nullopt;
    }
    cJSON *root = cJSON_ParseWithLength(text.data(), text.size());
    if (root == nullptr) {
        why = OWN_WORD("The mod's listing could not be read.");
        return std::nullopt;
    }
    ModEntry entry;
    entry.id = text_of(root, "id");
    entry.name = text_of(root, "name");
    std::string game = text_of(root, "game");
    const cJSON *download = cJSON_GetObjectItemCaseSensitive(root, "download");
    entry.url = text_of(download, "url");
    entry.sha256 = text_of(download, "sha256");
    entry.folder = text_of(download, "folder");
    const cJSON *size = cJSON_GetObjectItemCaseSensitive(download, "size_bytes");
    double bytes = cJSON_IsNumber(size) ? size->valuedouble : 0;
    cJSON_Delete(root);

    if (game != kGame) {
        why = std::string(OWN_WORD("This mod is for another game, not Holyland.")) + (game.empty() ? "" : "\n" + game);
    } else if (entry.id != id) {
        why = std::string(OWN_WORD("The site answered with another mod's listing.")) + "\n" + entry.id;
    } else if (entry.url.compare(0, source.download_prefix.size(), source.download_prefix) != 0) {
        why = std::string(OWN_WORD("The mod's download is not at an address Holyland takes.")) + "\n" + entry.url;
    } else if (!is_sha256(entry.sha256)) {
        why = OWN_WORD("The mod's listing has no checksum for its download.");
    } else if (!(bytes >= 1 && bytes <= double(kModMaxBytes))) {
        why = OWN_WORD("The mod's download is too large, or its size is not given.");
    } else if (entry.folder.empty()) {
        why = OWN_WORD("The mod's listing does not say which folder it installs.");
    } else {
        entry.size_bytes = std::uint64_t(bytes);
        if (entry.name.empty())
            entry.name = entry.id;
        return entry;
    }
    return std::nullopt;
}

FetchedMod fetch_checked_mod(const ModDownload &download, const ModSource &source, std::string_view id,
                             const fs::path &to, const fs::path &mods_folder, ModFetchProgress &progress) {
    progress.stage(OWN_WORD("Reading the mod's listing"));
    std::string base = source.site + std::string(id) + "/";
    fs::path through = to;
    through += ".small";
    auto text = fetch_small(download, base + "entry.json", through, progress);
    if (!text)
        return failed(OWN_WORD("verdite.org could not be reached, or it does not list this mod."));
    auto signature = fetch_small(download, base + "entry.json.sig", through, progress);
    if (!signature)
        return failed(OWN_WORD("The mod's listing is not signed yet. The site signs new and changed mods within "
                               "half an hour; try again then."));
    FetchedMod fetched;
    auto entry = checked_mod_entry(id, *text, *signature, source, fetched.why);
    if (!entry)
        return fetched;
    fetched.entry = *entry;

    progress.stage(OWN_WORD("Downloading")); // (the page's heading names the mod)
    std::string why = download(entry->url, to, entry->size_bytes, [&progress](std::uint64_t done, std::uint64_t total) {
        return progress.bytes(done, total);
    });
    if (!why.empty()) {
        remove_quietly(to);
        return failed(std::string(OWN_WORD("The download stopped.")) + "\n" + why); // (a line each: translated whole)
    }

    progress.stage(OWN_WORD("Checking the download"));
    if (file_sha256(to) != entry->sha256) {
        remove_quietly(to);
        return failed(
            OWN_WORD("The download is not the file the site lists (its checksum differs). Nothing was installed."));
    }
    std::string download_text = to.u8string();
    std::string mods_text = mods_folder.u8string();
    PortModPackageResult read = port_mod_package_read(download_text.c_str(), mods_text.c_str(), &fetched.about);
    if (read != PORT_MOD_PACKAGE_OK) {
        remove_quietly(to);
        return failed(port_mod_package_problem(read));
    }
    if (entry->folder != fetched.about.id) {
        remove_quietly(to);
        return failed(std::string(OWN_WORD("The package's folder is not the one the site lists.")) + "\n" +
                      fetched.about.id + " / " + entry->folder);
    }
    fetched.package = to;
    return fetched;
}

ModLinkFetch::ModLinkFetch(std::string id, fs::path to, fs::path mods_folder) : to_(std::move(to)) {
    // the fetch's thread
    thread_ = std::thread([this, id = std::move(id), mods_folder = std::move(mods_folder)] {
        ModDownload download = [](std::string_view url, const fs::path &file, std::uint64_t max_bytes,
                                  const HttpsProgress &progress) {
            return https_download(url, file, max_bytes, kUserAgent, progress);
        };
        FetchedMod fetched = fetch_checked_mod(download, mod_source(), id, to_, mods_folder, *this);
        std::lock_guard<std::mutex> lock(mutex_);
        view_.state = fetched.package.empty() ? State::failed : State::ready;
        view_.why = fetched.why;
        fetched_ = std::move(fetched);
    });
}

ModLinkFetch::~ModLinkFetch() {
    stopping_ = true;
    if (thread_.joinable())
        thread_.join();
    remove_quietly(to_);
}

ModLinkFetch::View ModLinkFetch::view() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return view_;
}

void ModLinkFetch::stage(std::string_view what) {
    std::lock_guard<std::mutex> lock(mutex_);
    view_.stage = what;
    view_.done_bytes = view_.total_bytes = 0;
}

bool ModLinkFetch::bytes(std::uint64_t done_bytes, std::uint64_t total_bytes) {
    std::lock_guard<std::mutex> lock(mutex_);
    view_.done_bytes = done_bytes;
    view_.total_bytes = total_bytes;
    return !stopping_;
}

} // namespace port
