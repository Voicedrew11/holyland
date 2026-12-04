// The discs the player added (port/include/port/disc_list.hpp): launcher.json read and written with its other keys
// kept, one disc a release, broken or partial entries left out, and the file saved and loaded in a folder.
//
//   disc_list_test
#include <cstdio>
#include <filesystem>
#include <string>

#include "port/disc_list.hpp"
#include "port/disc_release.h"

namespace {

int failed, checked;

void check(const char *what, bool ok) {
    checked++;
    if (!ok) {
        failed++;
    }
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
}

constexpr unsigned kEnglish = 1u << DISC_LANGUAGE_ENGLISH;
constexpr unsigned kFrench = 1u << DISC_LANGUAGE_FRENCH;
constexpr unsigned kJapanese = 1u << DISC_LANGUAGE_JAPANESE;

void parsing() {
    using port::disc_list_parse;
    check("nothing: empty", disc_list_parse("").discs.empty() && disc_list_parse("").playing.empty());
    check("not JSON: empty", disc_list_parse("{ broken").discs.empty());
    check("a launcher.json of before: the disc played, no list",
          disc_list_parse(R"({"disc": "/games/kf4.iso", "update_check": true})").playing == "/games/kf4.iso" &&
              disc_list_parse(R"({"disc": "/games/kf4.iso"})").discs.empty());
    port::DiscList list = disc_list_parse(R"({"disc": "/a.iso", "discs": [
        {"path": "/a.iso", "serial": "SLUS-20318", "languages": ["en"]},
        {"path": "/b.chd", "serial": "SLES-50920", "languages": ["en", "fr", "xx"]},
        {"path": "", "serial": "SLPS-25057"},
        {"serial": "SLPS-25057"},
        {"path": "/c.iso"},
        "not an object"]})");
    check("two good discs, the rest left out", list.discs.size() == 2);
    check("the languages as a mask, unknown codes left out",
          list.discs.size() == 2 && list.discs[0].languages == kEnglish &&
              list.discs[1].languages == (kEnglish | kFrench));
    check("found by release", port::disc_list_release(list, "SLES-50920") != nullptr &&
                                  port::disc_list_release(list, "SLES-50920")->path == "/b.chd" &&
                                  port::disc_list_release(list, "SLPS-25057") == nullptr);
    port::DiscList twice = disc_list_parse(R"({"discs": [
        {"path": "/old.iso", "serial": "SLUS-20318", "languages": ["en"]},
        {"path": "/new.iso", "serial": "SLUS-20318", "languages": ["en"]}]})");
    check("one disc a release: the later", twice.discs.size() == 1 && twice.discs[0].path == "/new.iso");
}

void adding() {
    port::DiscList list;
    list = port::disc_list_with(list, {"/us.iso", "SLUS-20318", kEnglish});
    list = port::disc_list_with(list, {"/jp.iso", "SLPS-25057", kJapanese});
    list = port::disc_list_with(list, {"/moved/us.iso", "SLUS-20318", kEnglish});
    check("another copy of a release takes its place", list.discs.size() == 2 && list.discs[0].path == "/moved/us.iso" &&
                                                           list.discs[1].serial == "SLPS-25057");
}

void writing() {
    port::DiscList list;
    list.playing = "/jp.iso";
    list.discs.push_back({"/jp.iso", "SLPS-25057", kJapanese});
    list.discs.push_back({"C:\\Spiele\\König.iso", "SLES-50920", kEnglish | kFrench});
    auto text = port::disc_list_written(R"({"update_check": false, "skipped": "v0.3.0", "disc": "/us.iso"})", list);
    check("written", text.has_value());
    if (!text)
        return;
    check("the launcher's keys kept", text->find("\"update_check\":\tfalse") != std::string::npos &&
                                          text->find("v0.3.0") != std::string::npos);
    port::DiscList back = port::disc_list_parse(*text);
    check("read back the same", back.playing == "/jp.iso" && back.discs.size() == 2 &&
                                    back.discs[1].path == "C:\\Spiele\\König.iso" &&
                                    back.discs[1].languages == (kEnglish | kFrench));
    check("a file that is not JSON is not written over", !port::disc_list_written("[1, 2", list).has_value());
    check("no file: written from nothing", port::disc_list_written("", list).has_value());
}

void saving() {
    namespace fs = std::filesystem;
    fs::path folder = fs::temp_directory_path() / "kf4_disc_list_test";
    std::error_code error;
    fs::remove_all(folder, error);
    check("no file: an empty list", port::disc_list_load(folder).discs.empty());
    port::DiscList list;
    list.playing = "/eu.iso";
    list.discs.push_back({"/eu.iso", "SLES-50920", kEnglish | kFrench});
    check("saved (the folder made)", port::disc_list_save(folder, list));
    port::DiscList back = port::disc_list_load(folder);
    check("loaded", back.playing == "/eu.iso" && back.discs.size() == 1 && back.discs[0].serial == "SLES-50920");
    check("no file left beside it", !fs::exists(folder / "launcher.json.new", error));
    fs::remove_all(folder, error);
}

} // namespace

int main() {
    parsing();
    adding();
    writing();
    saving();
    std::printf("%d of %d checks failed\n", failed, checked);
    return failed != 0 ? 1 : 0;
}
