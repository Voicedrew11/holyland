// The discs the player added (port/include/port/disc_list.hpp)
#include "port/disc_list.hpp"

#include <cstdio>
#include <fstream>
#include <memory>
#include <sstream>
#include <system_error>

#include "cJSON.h"

extern "C" {
#include "port/disc_release.h"
#include "port/file_replace.h"
}

namespace port {

namespace fs = std::filesystem;

namespace {

// a path as UTF-8 text (C++20's u8string is char8_t's; the launcher builds this as C++17)
std::string utf8(const fs::path &path) {
    auto text = path.u8string();
    return std::string(text.begin(), text.end());
}


struct JsonDeleter {
    void operator()(cJSON *item) const { cJSON_Delete(item); }
};
using Json = std::unique_ptr<cJSON, JsonDeleter>;

constexpr unsigned kAllLanguages = (1u << DISC_LANGUAGE_COUNT) - 1;

const char *string_item(const cJSON *object, const char *name) {
    const cJSON *item = cJSON_GetObjectItemCaseSensitive(object, name);
    return cJSON_IsString(item) ? item->valuestring : nullptr;
}

// a disc's "languages": ["en", "fr"] as a mask, codes not known left out
unsigned languages_of(const cJSON *array) {
    unsigned languages = 0;
    const cJSON *code = nullptr;
    cJSON_ArrayForEach(code, array) {
        DiscLanguage language;
        if (cJSON_IsString(code) && disc_language_from_code(code->valuestring, &language))
            languages |= 1u << language;
    }
    return languages;
}

// one "discs" entry, or nullopt when it has no path or serial
std::optional<KnownDisc> disc_of(const cJSON *item) {
    const char *path = string_item(item, "path");
    const char *serial = string_item(item, "serial");
    if (path == nullptr || serial == nullptr || path[0] == 0 || serial[0] == 0)
        return std::nullopt;
    return KnownDisc{path, serial, languages_of(cJSON_GetObjectItemCaseSensitive(item, "languages"))};
}

Json disc_json(const KnownDisc &disc) {
    Json item(cJSON_CreateObject());
    if (!item)
        return nullptr;
    cJSON_AddStringToObject(item.get(), "path", disc.path.c_str());
    cJSON_AddStringToObject(item.get(), "serial", disc.serial.c_str());
    cJSON *languages = cJSON_AddArrayToObject(item.get(), "languages");
    for (int language = 0; languages != nullptr && language < DISC_LANGUAGE_COUNT; language++)
        if ((disc.languages & kAllLanguages) >> language & 1u)
            cJSON_AddItemToArray(languages, cJSON_CreateString(disc_language_code((DiscLanguage)language)));
    return item;
}

// object[name] = item, in its place when it is there (the file's order kept)
void set_item(cJSON *object, const char *name, cJSON *item) {
    if (cJSON_GetObjectItemCaseSensitive(object, name) != nullptr)
        cJSON_ReplaceItemInObjectCaseSensitive(object, name, item);
    else
        cJSON_AddItemToObject(object, name, item);
}

fs::path launcher_json(const fs::path &data_folder) {
    return data_folder / "launcher.json";
}

} // namespace

DiscList disc_list_parse(std::string_view launcher_json) {
    DiscList list;
    Json root(cJSON_ParseWithLength(launcher_json.data(), launcher_json.size()));
    if (!cJSON_IsObject(root.get()))
        return list;
    if (const char *playing = string_item(root.get(), "disc"))
        list.playing = playing;
    const cJSON *item = nullptr;
    cJSON_ArrayForEach(item, cJSON_GetObjectItemCaseSensitive(root.get(), "discs")) {
        if (auto disc = disc_of(item))
            list = disc_list_with(std::move(list), *disc);
    }
    return list;
}

std::optional<std::string> disc_list_written(std::string_view old_json, const DiscList &list) {
    Json root(old_json.empty() ? cJSON_CreateObject() : cJSON_ParseWithLength(old_json.data(), old_json.size()));
    if (!cJSON_IsObject(root.get()))
        return std::nullopt;
    cJSON *discs = cJSON_CreateArray();
    if (discs == nullptr)
        return std::nullopt;
    for (const KnownDisc &disc : list.discs)
        if (Json item = disc_json(disc))
            cJSON_AddItemToArray(discs, item.release());
    set_item(root.get(), "discs", discs);
    set_item(root.get(), "disc", cJSON_CreateString(list.playing.c_str()));
    std::unique_ptr<char, decltype(&cJSON_free)> text(cJSON_Print(root.get()), cJSON_free);
    if (!text)
        return std::nullopt;
    return std::string(text.get()) + "\n";
}

DiscList disc_list_with(DiscList list, const KnownDisc &disc) {
    for (KnownDisc &known : list.discs) {
        if (known.serial == disc.serial) {
            known = disc;
            return list;
        }
    }
    list.discs.push_back(disc);
    return list;
}

const KnownDisc *disc_list_release(const DiscList &list, std::string_view serial) {
    for (const KnownDisc &known : list.discs)
        if (known.serial == serial)
            return &known;
    return nullptr;
}

DiscList disc_list_load(const fs::path &data_folder) {
    std::ifstream in(launcher_json(data_folder), std::ios::binary);
    if (!in)
        return {};
    std::ostringstream text;
    text << in.rdbuf();
    return disc_list_parse(text.str());
}

bool disc_list_save(const fs::path &data_folder, const DiscList &list) {
    const fs::path file = launcher_json(data_folder);
    std::string old;
    if (std::ifstream in(file, std::ios::binary); in) {
        std::ostringstream text;
        text << in.rdbuf();
        old = text.str();
    }
    std::optional<std::string> text = disc_list_written(old, list);
    if (!text) {
        std::fprintf(stderr, "[discs] %s is not JSON: the discs are not written to it\n", utf8(file).c_str());
        return false;
    }
    std::error_code error;
    fs::create_directories(data_folder, error);
    fs::path part = file;
    part += ".new";
    {
        std::ofstream out(part, std::ios::binary | std::ios::trunc);
        out << *text;
        if (!out.flush()) {
            out.close();
            fs::remove(part, error);
            std::fprintf(stderr, "[discs] cannot write %s\n", utf8(part).c_str());
            return false;
        }
    }
    if (!port_replace_file(utf8(part).c_str(), utf8(file).c_str())) {
        fs::remove(part, error);
        std::fprintf(stderr, "[discs] cannot put %s in place\n", utf8(file).c_str());
        return false;
    }
    return true;
}

} // namespace port
