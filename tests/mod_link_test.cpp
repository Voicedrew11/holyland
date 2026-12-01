// A mod from the mods site (port/include/port/mod_link.hpp) and the link handed from the launcher to the game
// (mod_link_request.hpp): links' ids; a pretend site's signed entries, good and bad, each bad one refused with nothing
// left behind; the request file; the running game's lock.
//
//   mod_link_test SCRATCH_DIR
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "port/mod_link.hpp"
#include "port/mod_link_request.hpp"
#include "port/sha256.hpp"
#include "zip_archive.hpp"

extern "C" {
#include "monocypher-ed25519.h"
}

namespace fs = std::filesystem;

namespace {

int failures = 0;

#define CHECK(cond)                                                                                                    \
    do {                                                                                                               \
        if (!(cond)) {                                                                                                 \
            std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);                                       \
            failures++;                                                                                                \
        }                                                                                                              \
    } while (0)

std::string sha(const std::string &text) {
    port::Sha256Hasher hasher;
    hasher.add(text);
    return port::to_hex(hasher.finish());
}

std::string hex_of(const std::uint8_t *bytes, std::size_t size) {
    static const char digits[] = "0123456789abcdef";
    std::string hex;
    for (std::size_t i = 0; i < size; i++) {
        hex += digits[bytes[i] >> 4];
        hex += digits[bytes[i] & 15];
    }
    return hex;
}

void write(const fs::path &file, const std::string &text) {
    std::ofstream out(file, std::ios::binary | std::ios::trunc);
    out << text;
}

class Quiet final : public port::ModFetchProgress {
public:
    std::vector<std::string> stages;
    void stage(std::string_view what) override { stages.emplace_back(what); }
    bool bytes(std::uint64_t, std::uint64_t) override { return true; }
};

// The player backed out: every download stops at its first progress
class Stopping final : public port::ModFetchProgress {
public:
    std::vector<std::string> stages;
    void stage(std::string_view what) override { stages.emplace_back(what); }
    bool bytes(std::uint64_t, std::uint64_t) override { return false; }
};

void test_ids() {
    CHECK(port::mod_link_id("holyland://install/hello-2") == std::optional<std::string>("hello-2"));
    CHECK(port::mod_link_id("holyland://install/hello/") == std::optional<std::string>("hello"));
    CHECK(!port::mod_link_id("holyland://remove/hello"));
    CHECK(!port::mod_link_id("https://install/hello"));
    CHECK(!port::mod_link_id("holyland://install/Hello"));
    CHECK(!port::mod_link_id("holyland://install/-x"));
    CHECK(!port::mod_link_id("holyland://install/h"));
    CHECK(!port::mod_link_id("holyland://install/a/b"));
    CHECK(!port::mod_link_id("holyland://install/../x"));
    CHECK(!port::mod_link_id("holyland://install/"));
    CHECK(!port::mod_link_id("holyland://install/" + std::string(41, 'a')));
    CHECK(port::mod_link_id("holyland://install/" + std::string(40, 'a')));
}

void test_fetch(const fs::path &dir) {
    fs::path mods = dir / "mods", to = dir / "mod-hello.download";
    std::uint8_t seed[32], secret[64], other_secret[64], other[32];
    port::ModSource source{"https://verdite.org/mods/holyland/", "https://", {}};
    for (int i = 0; i < 32; i++)
        seed[i] = std::uint8_t(50 + i);
    crypto_ed25519_key_pair(secret, source.key.data(), seed);
    for (int i = 0; i < 32; i++)
        seed[i] = std::uint8_t(150 + i);
    crypto_ed25519_key_pair(other_secret, other, seed);

    auto bytes_of = [](const std::string &text) { return std::vector<std::uint8_t>(text.begin(), text.end()); };
    auto zip = report::zip_archive({{"hello/mod.json", bytes_of("{\"name\":\"Hello\",\"version\":\"1.0\"}")},
                                    {"hello/text.json", bytes_of("{}")}},
                                   0);
    CHECK(zip.has_value());
    const std::string package(zip->begin(), zip->end());
    const std::string url = "https://github.com/me/hello/releases/download/v1/hello.zip";
    auto entry_text = [&](const std::string &game, const std::string &id, const std::string &sha256, std::size_t size,
                          const std::string &folder) {
        return "{\n  \"id\": \"" + id + "\",\n  \"game\": \"" + game + "\",\n  \"name\": \"Hello\",\n  \"download\": {\n"
               "    \"url\": \"" + url + "\",\n    \"size_bytes\": " + std::to_string(size) + ",\n    \"sha256\": \"" +
               sha256 + "\",\n    \"folder\": \"" + folder + "\"\n  }\n}\n";
    };
    auto sign = [](const std::string &text, const std::uint8_t *key) {
        std::uint8_t signature[64];
        crypto_ed25519_sign(signature, key, reinterpret_cast<const std::uint8_t *>(text.data()), text.size());
        return hex_of(signature, 64) + "\n";
    };

    // a pretend site: what each address answers
    std::map<std::string, std::string> web;
    port::ModDownload download = [&web](std::string_view address, const fs::path &file, std::uint64_t max_bytes,
                                        const port::HttpsProgress &progress) -> std::string {
        auto it = web.find(std::string(address));
        if (it == web.end())
            return "no such file";
        if (it->second.size() > max_bytes)
            return "the file is larger than expected";
        write(file, it->second);
        if (progress && !progress(it->second.size(), it->second.size())) {
            std::error_code ignored;
            fs::remove(file, ignored);
            return "stopped";
        }
        return {};
    };
    const std::string site = source.site + "hello/";
    auto list = [&](const std::string &text, const std::uint8_t *key) {
        web[site + "entry.json"] = text;
        web[site + "entry.json.sig"] = sign(text, key);
    };
    const std::string good = entry_text("holyland", "hello", sha(package), package.size(), "hello");
    web[url] = package;
    list(good, secret);
    std::error_code error;
    Quiet progress;

    port::FetchedMod fetched = port::fetch_checked_mod(download, source, "hello", to, mods, progress);
    CHECK(fetched.why.empty());
    CHECK(fetched.package == to);
    CHECK(std::string(fetched.about.name) == "Hello" && !fetched.about.replaces);
    CHECK(progress.stages.size() == 3);
    std::string text = to.u8string(), folder = mods.u8string();
    CHECK(port_mod_package_install(text.c_str(), folder.c_str(), nullptr) == PORT_MOD_PACKAGE_OK);
    CHECK(fs::exists(mods / "hello" / "mod.json", error));
    fetched = port::fetch_checked_mod(download, source, "hello", to, mods, progress);
    CHECK(fetched.why.empty() && fetched.about.replaces); // once there, it is an update
    fs::remove(to, error);

    auto refused = [&](const char *why_has, int line) {
        port::FetchedMod got = port::fetch_checked_mod(download, source, "hello", to, mods, progress);
        bool ok = got.package.empty() && got.why.find(why_has) != std::string::npos && !fs::exists(to, error) &&
                  !fs::exists(dir / "mod-hello.download.small", error);
        if (!ok) {
            std::fprintf(stderr, "FAIL line %d: refused with \"%s\", wanted \"%s\"\n", line, got.why.c_str(), why_has);
            failures++;
        }
    };
    list(good, other_secret);
    refused("not signed by verdite.org", __LINE__); // another key's
    web[site + "entry.json"] = good + " ";
    refused("not signed by verdite.org", __LINE__); // changed after signing
    web.erase(site + "entry.json.sig");
    web[site + "entry.json"] = good;
    refused("not signed yet", __LINE__);
    list(entry_text("verdite3", "hello", sha(package), package.size(), "hello"), secret);
    refused("another game", __LINE__);
    list(entry_text("holyland", "other", sha(package), package.size(), "hello"), secret);
    refused("another mod's listing", __LINE__);
    list(entry_text("holyland", "hello", sha("x"), package.size(), "hello"), secret);
    refused("checksum differs", __LINE__);
    list(entry_text("holyland", "hello", sha(package), package.size() - 1, "hello"), secret);
    refused("download stopped", __LINE__); // larger than listed
    list(entry_text("holyland", "hello", sha(package), 0, "hello"), secret);
    refused("size is not given", __LINE__);
    list(entry_text("holyland", "hello", "abc", package.size(), "hello"), secret);
    refused("no checksum", __LINE__);
    list(entry_text("holyland", "hello", sha(package), package.size(), "goodbye"), secret);
    refused("not the one the site lists", __LINE__);
    web[url] = "not a zip";
    list(entry_text("holyland", "hello", sha("not a zip"), 9, "hello"), secret);
    refused("Couldn't read", __LINE__); // not a mod's package
    web.erase(site + "entry.json");
    refused("could not be reached", __LINE__);

    // backed out while the listing is read: it stops there (a stalled site would otherwise hold the game's thread
    // when the fetch is let go), with nothing left behind
    web[url] = package;
    list(good, secret);
    Stopping stopping;
    port::FetchedMod stopped = port::fetch_checked_mod(download, source, "hello", to, mods, stopping);
    CHECK(stopped.package.empty() && stopping.stages.size() == 1);
    CHECK(!fs::exists(to, error) && !fs::exists(dir / "mod-hello.download.small", error));

    std::string why;
    std::string insecure = good;
    insecure.replace(insecure.find("https://"), 8, "http://");
    CHECK(!port::checked_mod_entry("hello", insecure, sign(insecure, secret), source, why));
    CHECK(why.find("not at an address") != std::string::npos);
    CHECK(!port::checked_mod_entry("hello", good, "not hex\n", source, why));
    CHECK(!port::checked_mod_entry("hello", good, sign(good, secret) + "00", source, why)); // more than a signature
}

void test_request(const fs::path &dir) {
    fs::path data = dir / "data";
    CHECK(!port::mod_link_request_take(data));
    CHECK(port::mod_link_request_put(data, "holyland://install/a"));
    CHECK(port::mod_link_request_put(data, "holyland://install/hello")); // the newest wins
    CHECK(port::mod_link_request_take(data) == std::optional<std::string>("holyland://install/hello"));
    CHECK(!port::mod_link_request_take(data)); // taken once
    CHECK(port::mod_link_request_put(data, "holyland://install/old"));
    std::error_code error;
    fs::last_write_time(data / "mod-link.txt", fs::file_time_type::clock::now() - std::chrono::minutes(11), error);
    CHECK(!error);
    CHECK(!port::mod_link_request_take(data)); // a game that never started: dropped
    CHECK(!fs::exists(data / "mod-link.txt", error));
    CHECK(port::mod_link_request_put(data, "holyland://install/" + std::string(5000, 'a')));
    CHECK(!port::mod_link_request_take(data)); // longer than any link: dropped, and not read whole
    CHECK(!fs::exists(data / "mod-link.txt", error));

    CHECK(!port::game_running(data));
    CHECK(port::game_running_claim(data));
    CHECK(port::game_running_claim(data)); // (once had: again is the same claim)
    CHECK(port::game_running(data)); // (another open of the file: refused its lock, as another process's would be)
}

} // namespace

int main(int argc, char **argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: mod_link_test SCRATCH_DIR\n");
        return 2;
    }
    fs::path dir = argv[1];
    std::error_code error;
    fs::remove_all(dir, error);
    fs::create_directories(dir, error);
    test_ids();
    test_fetch(dir);
    test_request(dir);
    std::printf("mod_link_test: %s\n", failures == 0 ? "ok" : "FAILED");
    return failures == 0 ? 0 : 1;
}
