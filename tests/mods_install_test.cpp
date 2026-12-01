// Mod packages (port/include/port/mods_install.h): packages made with the problem report's zip writer
// (port/report/zip_archive.hpp), installed into a scratch mods folder, updated, removed and tidied.
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <string>
#include <vector>

#include "port/mods_install.h"
#include "zip_archive.hpp"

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

fs::path root;

report::ZipEntry entry(const std::string &name, const std::string &text) {
    return {name, std::vector<std::uint8_t>(text.begin(), text.end())};
}

// A package of those entries at root/<file>; its path
std::string package(const std::string &file, const std::vector<report::ZipEntry> &entries) {
    std::optional<std::vector<std::uint8_t>> zip = report::zip_archive(entries, 0);
    fs::path path = root / file;
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    out.write(reinterpret_cast<const char *>(zip->data()), std::streamsize(zip->size()));
    return path.string();
}

std::string read_text(const fs::path &path) {
    std::ifstream in(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

const std::string hello_json = R"({"name": "Hello", "version": "1.0", "author": "Someone", "api": 1,
    "description": "Says hello.", "plugin": {"linux-x64": "bin/hello.so"}})";

void top_layout(const std::string &mods) {
    std::string path = package("Top Mod!.hlmod", {entry("mod.json", hello_json), entry("files/font.txc", "font"),
                                                  entry("__MACOSX/._mod.json", "junk")});
    PortModPackage about;
    CHECK(port_mod_package_read(path.c_str(), mods.c_str(), &about) == PORT_MOD_PACKAGE_OK);
    CHECK(std::strcmp(about.id, "Top-Mod-") == 0);
    CHECK(std::strcmp(about.name, "Hello") == 0);
    CHECK(std::strcmp(about.version, "1.0") == 0);
    CHECK(std::strcmp(about.author, "Someone") == 0);
    CHECK(std::strcmp(about.description, "Says hello.") == 0);
    CHECK(about.api == 1 && about.has_plugin == 1 && about.replaces == 0);
    CHECK(about.bytes == static_cast<long long>(hello_json.size() + 4));
    CHECK(port_mod_package_install(path.c_str(), mods.c_str(), &about) == PORT_MOD_PACKAGE_OK);
    CHECK(read_text(fs::path(mods) / "Top-Mod-" / "files" / "font.txc") == "font");
    CHECK(!fs::exists(fs::path(mods) / "Top-Mod-" / "__MACOSX"));
}

void folder_layout_update_and_remove(const std::string &mods) {
    std::string first = package("hello-1.0.hlmod", {entry("hello/mod.json", hello_json),
                                                    entry("hello/files/a.bin", "one")});
    PortModPackage about;
    CHECK(port_mod_package_install(first.c_str(), mods.c_str(), &about) == PORT_MOD_PACKAGE_OK);
    CHECK(std::strcmp(about.id, "hello") == 0 && about.replaces == 0);
    fs::path hello = fs::path(mods) / "hello";
    CHECK(read_text(hello / "files" / "a.bin") == "one");

    // an update waits beside it until the tidy at the next start
    std::string second = package("hello-1.1.hlmod", {entry("hello/mod.json", hello_json),
                                                     entry("hello/files/a.bin", "two")});
    CHECK(port_mod_package_install(second.c_str(), mods.c_str(), &about) == PORT_MOD_PACKAGE_OK);
    CHECK(about.replaces == 1);
    CHECK(port_mod_update_waiting(mods.c_str(), "hello") == 1);
    CHECK(read_text(hello / "files" / "a.bin") == "one");
    port_mods_tidy(mods.c_str());
    CHECK(port_mod_update_waiting(mods.c_str(), "hello") == 0);
    CHECK(read_text(hello / "files" / "a.bin") == "two");

    // marked, unmarked, marked again: deleted at the tidy
    CHECK(port_mod_mark_removed(hello.string().c_str(), 1) == 1);
    CHECK(port_mod_marked_removed(hello.string().c_str()) == 1);
    CHECK(port_mod_mark_removed(hello.string().c_str(), 0) == 1);
    CHECK(port_mod_marked_removed(hello.string().c_str()) == 0);
    port_mods_tidy(mods.c_str());
    CHECK(fs::exists(hello));
    CHECK(port_mod_mark_removed(hello.string().c_str(), 1) == 1);
    port_mods_tidy(mods.c_str());
    CHECK(!fs::exists(hello));
}

void refused(const std::string &mods) {
    PortModPackage about;
    std::string unsafe = package("unsafe.hlmod", {entry("mod.json", hello_json), entry("../escape.txt", "x")});
    CHECK(port_mod_package_install(unsafe.c_str(), mods.c_str(), &about) == PORT_MOD_PACKAGE_UNSAFE);
    CHECK(!fs::exists(fs::path(mods) / "unsafe") && !fs::exists(root / "escape.txt"));

    std::string absolute = package("absolute.hlmod", {entry("mod.json", hello_json), entry("/etc/x", "x")});
    CHECK(port_mod_package_read(absolute.c_str(), mods.c_str(), &about) == PORT_MOD_PACKAGE_UNSAFE);
    std::string drive = package("drive.hlmod", {entry("mod.json", hello_json), entry("C:/x", "x")});
    CHECK(port_mod_package_read(drive.c_str(), mods.c_str(), &about) == PORT_MOD_PACKAGE_UNSAFE);
    std::string back = package("back.hlmod", {entry("mod.json", hello_json), entry("files\\..\\x", "x")});
    CHECK(port_mod_package_read(back.c_str(), mods.c_str(), &about) == PORT_MOD_PACKAGE_UNSAFE);

    std::string not_mod = package("photos.hlmod", {entry("a.png", "x"), entry("b.png", "y")});
    CHECK(port_mod_package_read(not_mod.c_str(), mods.c_str(), &about) == PORT_MOD_PACKAGE_NOT_A_MOD);
    std::string two_folders = package("two.hlmod", {entry("a/mod.json", hello_json), entry("b/mod.json", hello_json)});
    CHECK(port_mod_package_read(two_folders.c_str(), mods.c_str(), &about) == PORT_MOD_PACKAGE_NOT_A_MOD);

    std::string newer = package("newer.hlmod", {entry("mod.json", R"({"name": "Later", "api": 99})")});
    CHECK(port_mod_package_install(newer.c_str(), mods.c_str(), &about) == PORT_MOD_PACKAGE_NEWER_API);
    CHECK(!fs::exists(fs::path(mods) / "newer"));

    fs::path junk = root / "junk.hlmod";
    std::ofstream(junk) << "not a zip at all";
    CHECK(port_mod_package_read(junk.string().c_str(), mods.c_str(), &about) == PORT_MOD_PACKAGE_UNREADABLE);
    CHECK(port_mod_package_read((root / "missing.hlmod").string().c_str(), mods.c_str(), &about) ==
          PORT_MOD_PACKAGE_UNREADABLE);

    std::string fine = package("fine.hlmod", {entry("text.json", "{}")});
    CHECK(port_mod_package_install(fine.c_str(), nullptr, &about) == PORT_MOD_PACKAGE_NO_FOLDER);
    CHECK(port_mod_package_install(fine.c_str(), "", &about) == PORT_MOD_PACKAGE_NO_FOLDER);
    CHECK(port_mod_package_problem(PORT_MOD_PACKAGE_UNSAFE)[0] != 0);
    CHECK(port_mod_package_problem(PORT_MOD_PACKAGE_OK)[0] == 0);
}

void data_mod_and_leftovers(const std::string &mods) {
    PortModPackage about;
    std::string text = package("_.retranslation.hlmod", {entry("text.json", R"({"items": {"7": "Herb"}})")});
    CHECK(port_mod_package_install(text.c_str(), mods.c_str(), &about) == PORT_MOD_PACKAGE_OK);
    CHECK(std::strcmp(about.id, "retranslation") == 0); // (a leading '.' or '_' would hide it)
    CHECK(std::strcmp(about.name, "retranslation") == 0 && about.api == 0 && about.has_plugin == 0);
    CHECK(fs::exists(fs::path(mods) / "retranslation" / "text.json"));

    fs::create_directories(fs::path(mods) / ".installing-half" / "files");
    port_mods_tidy(mods.c_str());
    CHECK(!fs::exists(fs::path(mods) / ".installing-half"));
    CHECK(fs::exists(fs::path(mods) / "retranslation"));
}

// Names Windows would read as others, a package's own .remove mark, and a mod removed while its update waits
void windows_names_and_marks(const std::string &mods) {
    PortModPackage about;
    std::string dots = package("dots.hlmod", {entry("mod.json", hello_json), entry("files/x.../y", "x")});
    CHECK(port_mod_package_read(dots.c_str(), mods.c_str(), &about) == PORT_MOD_PACKAGE_UNSAFE);
    std::string space = package("space.hlmod", {entry("mod.json", hello_json), entry(".. /y", "x")});
    CHECK(port_mod_package_read(space.c_str(), mods.c_str(), &about) == PORT_MOD_PACKAGE_UNSAFE);

    std::string device = package("device.hlmod", {entry("CON/text.json", "{}")}); // (a file named CON: not on Windows)
    CHECK(port_mod_package_read(device.c_str(), mods.c_str(), &about) == PORT_MOD_PACKAGE_OK);
    CHECK(std::strcmp(about.id, "CON-mod") == 0);
    std::string trailing = package("seen.hlmod", {entry("seen./text.json", "{}")});
    CHECK(port_mod_package_read(trailing.c_str(), mods.c_str(), &about) == PORT_MOD_PACKAGE_UNSAFE); // (a part)
    std::string trailing_name = package("seen..hlmod", {entry("text.json", "{}")});
    CHECK(port_mod_package_read(trailing_name.c_str(), mods.c_str(), &about) == PORT_MOD_PACKAGE_OK);
    CHECK(std::strcmp(about.id, "seen") == 0);

    std::string huge_api = package("api.hlmod", {entry("mod.json", R"({"api": 1e30})")});
    CHECK(port_mod_package_read(huge_api.c_str(), mods.c_str(), &about) == PORT_MOD_PACKAGE_NEWER_API);

    // a package's .remove is not unpacked: the mod stays at the next start
    std::string marked = package("marked.hlmod", {entry("text.json", "{}"), entry(".remove", "")});
    CHECK(port_mod_package_install(marked.c_str(), mods.c_str(), &about) == PORT_MOD_PACKAGE_OK);
    fs::path folder = fs::path(mods) / "marked";
    CHECK(!fs::exists(folder / ".remove"));
    port_mods_tidy(mods.c_str());
    CHECK(fs::exists(folder / "text.json"));

    // updated, then removed before the next start: removed, the update with it
    std::string update = package("marked.hlmod", {entry("text.json", R"({"items": {}})")});
    CHECK(port_mod_package_install(update.c_str(), mods.c_str(), &about) == PORT_MOD_PACKAGE_OK && about.replaces);
    CHECK(port_mod_mark_removed(folder.string().c_str(), 1) == 1);
    port_mods_tidy(mods.c_str());
    CHECK(!fs::exists(folder) && port_mod_update_waiting(mods.c_str(), "marked") == 0);

    // an update folder Holyland never makes is left alone, not put over the mods folder
    fs::create_directories(fs::path(mods) / ".update-" / "files");
    fs::create_directories(fs::path(mods) / "retranslation");
    port_mods_tidy(mods.c_str());
    CHECK(fs::exists(fs::path(mods) / "retranslation"));
    fs::remove_all(fs::path(mods) / ".update-");
}

} // namespace

int main(int argc, char **argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: mods_install_test <scratch folder>\n");
        return 2;
    }
    root = fs::path(argv[1]);
    fs::remove_all(root);
    fs::create_directories(root);
    std::string mods = (root / "mods").string();

    top_layout(mods);
    folder_layout_update_and_remove(mods);
    refused(mods);
    data_mod_and_leftovers(mods);
    windows_names_and_marks(mods);

    fs::remove_all(root);
    if (failures != 0) {
        std::fprintf(stderr, "mods_install_test: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("mods_install_test: ok\n");
    return 0;
}
