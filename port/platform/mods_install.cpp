// Mod packages and the mods folder's waiting changes (port/include/port/mods_install.h). The zip is read with
// libchdr's miniz (cmake/libchdr.cmake builds its zip reader), straight from the file.
#include "port/mods_install.h"
#include "port/own_text.h" // OWN_WORD

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

#include "cJSON.h"
#include "holyland_mod.h" // HL_API_MAJOR

// libchdr's miniz, declared as it is built (cmake/libchdr.cmake)
#define MINIZ_NO_STDIO
#define MINIZ_NO_TIME
#define MINIZ_NO_ARCHIVE_WRITING_APIS
#include "deps/miniz-3.1.2/miniz.h"

namespace fs = std::filesystem;

namespace {

constexpr std::string_view kUpdatePrefix = ".update-";
constexpr std::string_view kInstallingPrefix = ".installing-";
constexpr const char *kRemoveMark = ".remove";
constexpr std::uint64_t kManifestMax = 1 << 20; // a mod.json past 1 MB is not read
// a package bigger than this unpacked, or with more entries, is not one (a zip bomb): KF4.DAT itself is under 1 GB
constexpr std::uint64_t kUnpackedMax = 4ull << 30;
constexpr unsigned kEntriesMax = 100000;

fs::path path_of(const char *utf8) {
    return fs::u8path(utf8);
}

std::string utf8_of(const fs::path &path) {
    return path.u8string();
}

// ---- The zip ------------------------------------------------------------------------------------------------------
// A package open for reading; ok() false when it is not a zip miniz can read
class Package {
public:
    explicit Package(const char *path) : file_(path_of(path), std::ios::binary) {
        std::error_code error;
        std::uintmax_t size = fs::file_size(path_of(path), error);
        if (!file_ || error) {
            return;
        }
        zip_.m_pRead = &Package::read_at;
        zip_.m_pIO_opaque = this;
        open_ = mz_zip_reader_init(&zip_, size, 0) != 0;
    }
    ~Package() {
        if (open_) {
            mz_zip_reader_end(&zip_);
        }
    }
    Package(const Package &) = delete;
    Package &operator=(const Package &) = delete;

    bool ok() const {
        return open_;
    }
    unsigned count() {
        return mz_zip_reader_get_num_files(&zip_);
    }
    std::optional<mz_zip_archive_file_stat> stat(unsigned index) {
        mz_zip_archive_file_stat stat{};
        if (!mz_zip_reader_file_stat(&zip_, index, &stat)) {
            return std::nullopt;
        }
        return stat;
    }
    // the entry's bytes to `write` (false: damaged, encrypted, or packed in a way miniz cannot read)
    bool extract(unsigned index, mz_file_write_func write, void *to) {
        return mz_zip_reader_is_file_supported(&zip_, index) &&
               mz_zip_reader_extract_to_callback(&zip_, index, write, to, 0);
    }

private:
    static size_t read_at(void *opaque, mz_uint64 offset, void *buffer, size_t size) {
        auto *self = static_cast<Package *>(opaque);
        self->file_.clear();
        self->file_.seekg(std::streamoff(offset));
        self->file_.read(static_cast<char *>(buffer), std::streamsize(size));
        return size_t(self->file_.gcount());
    }

    std::ifstream file_;
    mz_zip_archive zip_{};
    bool open_ = false;
};

// ---- The package's layout -----------------------------------------------------------------------------------------
// A part of a path that Windows reads as another name: one ending in '.' or ' ' ("..." and ".. " are "..")
bool windows_alias(std::string_view part) {
    return !part.empty() && (part.back() == '.' || part.back() == ' ');
}

// A name in the zip as a mod's relative path: no "..", ".", empty parts (but a folder's last '/'), parts ending in '.'
// or ' ', '\', ':' or leading '/'. A folder name ends in '/'.
bool safe_name(std::string_view name) {
    if (name.empty() || name.front() == '/' || name.find('\\') != std::string_view::npos ||
        name.find(':') != std::string_view::npos) {
        return false;
    }
    if (name.back() == '/') {
        name.remove_suffix(1);
    }
    while (!name.empty()) {
        size_t end = name.find('/');
        std::string_view part = name.substr(0, end);
        if (part.empty() || windows_alias(part)) {
            return false;
        }
        name = end == std::string_view::npos ? std::string_view() : name.substr(end + 1);
    }
    return true;
}

// Entries macOS adds to a zip it makes, never the mod's
bool ignored_name(std::string_view name) {
    return name.substr(0, 9) == "__MACOSX/" || name == ".DS_Store" ||
           (name.size() > 10 && name.substr(name.size() - 10) == "/.DS_Store");
}

// A mod's top: what only a mod's folder has
bool mod_top_entry(std::string_view rest) {
    return rest == "mod.json" || rest == "text.json" || rest.substr(0, 6) == "files/";
}

struct Layout {
    std::string prefix;  // "" (the mod at the top) or "<folder>/"
    std::string folder;  // that folder's name, or ""
    int manifest = -1;   // mod.json's entry, or -1
    std::uint64_t bytes = 0;
};

// The package's layout; nullopt with *result when it is not a mod or not safe
std::optional<Layout> find_layout(Package &package, PortModPackageResult *result) {
    std::vector<std::string> names;
    Layout layout;
    if (package.count() > kEntriesMax) {
        std::fprintf(stderr, "[mods] package: %u entries, more than a mod has\n", package.count());
        *result = PORT_MOD_PACKAGE_UNREADABLE;
        return std::nullopt;
    }
    for (unsigned i = 0; i < package.count(); i++) {
        std::optional<mz_zip_archive_file_stat> stat = package.stat(i);
        if (!stat) {
            *result = PORT_MOD_PACKAGE_UNREADABLE;
            return std::nullopt;
        }
        std::string name = stat->m_filename;
        if (ignored_name(name)) {
            names.emplace_back();
            continue;
        }
        if (!safe_name(name)) {
            std::fprintf(stderr, "[mods] package: \"%s\" would leave the mod's folder\n", name.c_str());
            *result = PORT_MOD_PACKAGE_UNSAFE;
            return std::nullopt;
        }
        layout.bytes += stat->m_uncomp_size;
        if (layout.bytes > kUnpackedMax) {
            // (miniz checks each entry unpacks to the size it says, so the sum is a true bound)
            std::fprintf(stderr, "[mods] package: over %llu bytes unpacked\n", (unsigned long long)kUnpackedMax);
            *result = PORT_MOD_PACKAGE_UNREADABLE;
            return std::nullopt;
        }
        names.push_back(std::move(name));
    }
    // the mod at the top, else in one folder
    bool top = false;
    std::string first;
    bool one_folder = true;
    for (const std::string &name : names) {
        if (name.empty()) {
            continue;
        }
        top = top || mod_top_entry(name);
        size_t slash = name.find('/');
        std::string folder = slash == std::string::npos ? std::string() : name.substr(0, slash);
        if (first.empty()) {
            first = folder;
        }
        one_folder = one_folder && !folder.empty() && folder == first;
    }
    if (!top && one_folder && !first.empty()) {
        layout.prefix = first + "/";
        layout.folder = first;
        for (const std::string &name : names) {
            top = top || (!name.empty() && mod_top_entry(std::string_view(name).substr(layout.prefix.size())));
        }
    }
    if (!top) {
        *result = PORT_MOD_PACKAGE_NOT_A_MOD;
        return std::nullopt;
    }
    for (size_t i = 0; i < names.size(); i++) {
        if (!names[i].empty() && names[i] == layout.prefix + "mod.json") {
            layout.manifest = int(i);
        }
    }
    return layout;
}

// A name Windows keeps for a device, with or without an extension ("CON", "nul.txt", "COM1")
bool windows_device(std::string_view name) {
    std::string stem(name.substr(0, name.find('.')));
    for (char &c : stem) {
        c = char(c >= 'a' && c <= 'z' ? c - 'a' + 'A' : c);
    }
    if (stem == "CON" || stem == "PRN" || stem == "AUX" || stem == "NUL") {
        return true;
    }
    return stem.size() == 4 && (stem.compare(0, 3, "COM") == 0 || stem.compare(0, 3, "LPT") == 0) && stem[3] >= '1' &&
           stem[3] <= '9';
}

// A name as a mod's id (its folder in the mods folder)
std::string id_of(std::string_view name) {
    std::string id;
    for (char c : name) {
        bool kept = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' ||
                    c == '_' || c == '.';
        id += kept ? c : '-';
    }
    if (id.size() > 63) {
        id.resize(63);
    }
    while (!id.empty() && (id.front() == '.' || id.front() == '_')) {
        id.erase(0, 1); // (a folder so named is skipped: port/include/port/mods.h)
    }
    while (!id.empty() && id.back() == '.') {
        id.pop_back(); // (Windows drops it: "hello." would be "hello")
    }
    if (id.empty()) {
        return "mod";
    }
    return windows_device(id) ? id + "-mod" : id;
}

void copy_text(char *out, size_t size, const cJSON *object, const char *key) {
    const char *text = cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(object, key));
    if (text != nullptr) {
        std::snprintf(out, size, "%s", text);
    }
}

size_t append_bytes(void *to, mz_uint64, const void *bytes, size_t size) {
    auto *text = static_cast<std::string *>(to);
    if (text->size() + size > kManifestMax) {
        return 0;
    }
    text->append(static_cast<const char *>(bytes), size);
    return size;
}

// *out from the package's mod.json (as port/platform/mods.c reads one); false: not readable
bool read_manifest(Package &package, const Layout &layout, PortModPackage *out) {
    if (layout.manifest < 0) {
        return true; // (a data mod)
    }
    std::string text;
    if (!package.extract(unsigned(layout.manifest), &append_bytes, &text)) {
        return false;
    }
    cJSON *root = cJSON_ParseWithLength(text.data(), text.size());
    if (root == nullptr) {
        std::fprintf(stderr, "[mods] package: mod.json is not JSON, read as a data mod\n");
        return true;
    }
    copy_text(out->name, sizeof(out->name), root, "name");
    copy_text(out->version, sizeof(out->version), root, "version");
    copy_text(out->author, sizeof(out->author), root, "author");
    copy_text(out->description, sizeof(out->description), root, "description");
    const cJSON *api = cJSON_GetObjectItemCaseSensitive(root, "api");
    out->api = cJSON_IsNumber(api) ? api->valueint : 0; // (cJSON's int: held to int's range)
    const cJSON *plugin = cJSON_GetObjectItemCaseSensitive(root, "plugin");
    out->has_plugin = cJSON_IsObject(plugin) && plugin->child != nullptr;
    cJSON_Delete(root);
    return true;
}

std::string stem_of(const char *path) {
    fs::path file = path_of(path);
    return utf8_of(file.extension() == ".hlmod" || file.extension() == ".zip" ? file.stem() : file.filename());
}

// The package's layout and *out; nullopt with *result when it cannot be installed
std::optional<Layout> look_inside(Package &package, const char *path, const char *mods_folder, PortModPackage *out,
                                  PortModPackageResult *result) {
    *out = PortModPackage{};
    if (!package.ok()) {
        *result = PORT_MOD_PACKAGE_UNREADABLE;
        return std::nullopt;
    }
    std::optional<Layout> layout = find_layout(package, result);
    if (!layout) {
        return std::nullopt;
    }
    std::string id = id_of(layout->folder.empty() ? stem_of(path) : layout->folder);
    std::snprintf(out->id, sizeof(out->id), "%s", id.c_str());
    std::snprintf(out->name, sizeof(out->name), "%s", id.c_str());
    out->bytes = (long long)layout->bytes;
    if (!read_manifest(package, *layout, out)) {
        *result = PORT_MOD_PACKAGE_UNREADABLE;
        return std::nullopt;
    }
    if (out->api > HL_API_MAJOR) {
        *result = PORT_MOD_PACKAGE_NEWER_API;
        return std::nullopt;
    }
    std::error_code error;
    out->replaces = mods_folder != nullptr && mods_folder[0] != 0 &&
                    fs::is_directory(path_of(mods_folder) / fs::u8path(id), error);
    *result = PORT_MOD_PACKAGE_OK;
    return layout;
}

// ---- Unpacking ----------------------------------------------------------------------------------------------------
size_t write_bytes(void *to, mz_uint64, const void *bytes, size_t size) {
    auto *file = static_cast<std::ofstream *>(to);
    file->write(static_cast<const char *>(bytes), std::streamsize(size));
    return *file ? size : 0;
}

// The package's mod into folder (made new); false when an entry could not be read or written
bool unpack(Package &package, const Layout &layout, const fs::path &folder) {
    std::error_code error;
    fs::remove_all(folder, error);
    if (!fs::create_directories(folder, error)) {
        return false;
    }
    for (unsigned i = 0; i < package.count(); i++) {
        std::optional<mz_zip_archive_file_stat> stat = package.stat(i);
        std::string_view name = stat ? std::string_view(stat->m_filename) : std::string_view();
        if (!stat || ignored_name(name) || name.size() <= layout.prefix.size()) {
            continue; // (the mod's own folder entry)
        }
        fs::path to = folder / fs::u8path(name.substr(layout.prefix.size()));
        if (stat->m_is_directory || name.back() == '/') {
            fs::create_directories(to, error);
            if (error) {
                return false;
            }
            continue;
        }
        if (name.substr(layout.prefix.size()) == kRemoveMark) {
            continue; // (the mark is the player's, never a package's: it would delete the mod at the next start)
        }
        fs::create_directories(to.parent_path(), error);
        std::ofstream file(to, std::ios::binary | std::ios::trunc);
        bool written = !error && file && package.extract(i, &write_bytes, &file);
        file.close(); // (a full disk may only show when the last bytes are written)
        if (!written || file.fail()) {
            std::fprintf(stderr, "[mods] package: %.*s not unpacked\n", int(name.size()), name.data());
            return false;
        }
    }
    return true;
}

bool starts_with(std::string_view text, std::string_view start) {
    return text.substr(0, start.size()) == start;
}

} // namespace

extern "C" PortModPackageResult port_mod_package_read(const char *path, const char *mods_folder, PortModPackage *out) {
    Package package(path);
    PortModPackageResult result;
    look_inside(package, path, mods_folder, out, &result);
    return result;
}

extern "C" PortModPackageResult port_mod_package_install(const char *path, const char *mods_folder,
                                                         PortModPackage *out) {
    PortModPackage own;
    PortModPackage *about = out != nullptr ? out : &own;
    if (mods_folder == nullptr || mods_folder[0] == 0) {
        return PORT_MOD_PACKAGE_NO_FOLDER;
    }
    Package package(path);
    PortModPackageResult result;
    std::optional<Layout> layout = look_inside(package, path, mods_folder, about, &result);
    if (!layout) {
        return result;
    }
    fs::path mods = path_of(mods_folder);
    std::string id = about->id;
    fs::path staging = mods / fs::u8path(std::string(kInstallingPrefix) + id);
    std::error_code error;
    fs::create_directories(mods, error);
    if (!unpack(package, *layout, staging)) {
        fs::remove_all(staging, error);
        return PORT_MOD_PACKAGE_WRITE_FAILED;
    }
    // a new mod in its place now; an update beside the one in use, until the next start
    fs::path place = about->replaces ? mods / fs::u8path(std::string(kUpdatePrefix) + id) : mods / fs::u8path(id);
    fs::remove_all(place, error);
    fs::rename(staging, place, error);
    if (error) {
        std::fprintf(stderr, "[mods] package: %s not put in place: %s\n", utf8_of(place).c_str(),
                     error.message().c_str());
        fs::remove_all(staging, error);
        return PORT_MOD_PACKAGE_WRITE_FAILED;
    }
    std::fprintf(stderr, "[mods] %s%s%s installed%s\n", id.c_str(), about->version[0] ? " " : "", about->version,
                 about->replaces ? ": it replaces the one there at the next start" : "");
    return PORT_MOD_PACKAGE_OK;
}

extern "C" const char *port_mod_package_problem(PortModPackageResult result) {
    switch (result) {
    case PORT_MOD_PACKAGE_OK:
        return "";
    case PORT_MOD_PACKAGE_UNREADABLE:
        return OWN_WORD("Couldn't read this file. It may be damaged, or not a .hlmod file.");
    case PORT_MOD_PACKAGE_NOT_A_MOD:
        return OWN_WORD("This isn't a Holyland mod: it has no mod.json, files folder or text.json.");
    case PORT_MOD_PACKAGE_UNSAFE:
        return OWN_WORD("Not installed: a file in it tries to write outside the mod's folder.");
    case PORT_MOD_PACKAGE_NEWER_API:
        return OWN_WORD("This mod needs a newer version of Holyland.");
    case PORT_MOD_PACKAGE_NO_FOLDER:
        return OWN_WORD("Mods are turned off for this session (--mods none).");
    case PORT_MOD_PACKAGE_WRITE_FAILED:
        return OWN_WORD("Couldn't write to the mods folder. Check that the disk isn't full.");
    }
    return "";
}

extern "C" int port_mod_mark_removed(const char *mod_folder, int removed) {
    fs::path mark = path_of(mod_folder) / kRemoveMark;
    std::error_code error;
    if (!removed) {
        fs::remove(mark, error);
        return !error;
    }
    std::ofstream file(mark, std::ios::trunc);
    return bool(file);
}

extern "C" int port_mod_marked_removed(const char *mod_folder) {
    std::error_code error;
    return fs::exists(path_of(mod_folder) / kRemoveMark, error);
}

extern "C" int port_mod_update_waiting(const char *mods_folder, const char *id) {
    std::error_code error;
    return fs::is_directory(path_of(mods_folder) / fs::u8path(std::string(kUpdatePrefix) + id), error);
}

extern "C" void port_mods_tidy(const char *mods_folder) {
    fs::path mods = path_of(mods_folder);
    std::error_code error;
    std::vector<fs::path> folders;
    for (fs::directory_iterator it(mods, error), end; !error && it != end; it.increment(error)) {
        std::error_code kind_error;
        if (it->is_directory(kind_error)) {
            folders.push_back(it->path());
        }
    }
    for (const fs::path &folder : folders) {
        std::string name = utf8_of(folder.filename());
        if (starts_with(name, kInstallingPrefix)) {
            fs::remove_all(folder, error); // (unpacking stopped half way)
        } else if (starts_with(name, kUpdatePrefix)) {
            std::string id = name.substr(kUpdatePrefix.size());
            fs::path place = mods / fs::u8path(id);
            if (id != id_of(id)) {
                std::fprintf(stderr, "[mods] %s left: not an update Holyland made\n", name.c_str());
                continue;
            }
            if (fs::exists(place / kRemoveMark, error)) {
                fs::remove_all(folder, error); // (removed after it was updated: the update goes with it)
                continue;
            }
            fs::remove_all(place, error);
            if (error) {
                std::fprintf(stderr, "[mods] %s not updated: %s\n", id.c_str(), error.message().c_str());
                continue;
            }
            fs::rename(folder, place, error);
            std::fprintf(stderr, "[mods] %s updated%s\n", utf8_of(place.filename()).c_str(),
                         error ? (": " + error.message()).c_str() : "");
        }
    }
    for (const fs::path &folder : folders) {
        if (fs::exists(folder / kRemoveMark, error)) {
            fs::remove_all(folder, error);
            std::fprintf(stderr, "[mods] %s removed%s\n", utf8_of(folder.filename()).c_str(),
                         error ? (": " + error.message()).c_str() : "");
        }
    }
}
