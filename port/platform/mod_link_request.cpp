// A link from the mods site handed from the launcher to the game (port/include/port/mod_link_request.hpp)
#include "port/mod_link_request.hpp"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#endif

#include <cerrno>
#include <chrono>
#include <fstream>
#include <iterator>
#include <system_error>

namespace port {

namespace fs = std::filesystem;

namespace {

constexpr std::chrono::minutes kRequestLife{10};

fs::path request_file(const fs::path &data_folder) {
    return data_folder / "mod-link.txt";
}

fs::path running_file(const fs::path &data_folder) {
    return data_folder / "game.running";
}

} // namespace

bool mod_link_request_put(const fs::path &data_folder, std::string_view link) {
    std::error_code error;
    fs::create_directories(data_folder, error);
    fs::path file = request_file(data_folder), part = file;
    part += ".new";
    {
        std::ofstream out(part, std::ios::binary | std::ios::trunc);
        out << link << '\n';
        if (!out.flush()) {
            out.close();
            fs::remove(part, error);
            return false;
        }
    }
    fs::rename(part, file, error); // (whole, so the game never reads half of it)
    if (error) {
        fs::remove(part, error);
        return false;
    }
    return true;
}

std::optional<std::string> mod_link_request_take(const fs::path &data_folder) {
    fs::path file = request_file(data_folder);
    std::error_code error;
    if (!fs::is_regular_file(file, error))
        return std::nullopt;
    auto written = fs::last_write_time(file, error);
    bool fresh = !error && fs::file_time_type::clock::now() - written < kRequestLife;
    std::string text;
    if (fresh) {
        std::ifstream in(file, std::ios::binary);
        text.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    }
    fs::remove(file, error);
    while (!text.empty() && (text.back() == '\n' || text.back() == '\r' || text.back() == ' '))
        text.pop_back();
    if (text.empty() || text.size() > 2048)
        return std::nullopt;
    return text;
}

#ifdef _WIN32

// (shared with no one: another open of the file fails while the game has it)
bool game_running_claim(const fs::path &data_folder) {
    static HANDLE held = INVALID_HANDLE_VALUE;
    if (held != INVALID_HANDLE_VALUE)
        return true;
    held = CreateFileW(running_file(data_folder).c_str(), GENERIC_WRITE, 0, nullptr, OPEN_ALWAYS,
                       FILE_ATTRIBUTE_NORMAL, nullptr);
    return held != INVALID_HANDLE_VALUE;
}

bool game_running(const fs::path &data_folder) {
    HANDLE file = CreateFileW(running_file(data_folder).c_str(), GENERIC_WRITE, 0, nullptr, OPEN_EXISTING,
                              FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return GetLastError() == ERROR_SHARING_VIOLATION;
    CloseHandle(file);
    return false;
}

#else

bool game_running_claim(const fs::path &data_folder) {
    static int held = -1;
    if (held >= 0)
        return true;
    std::error_code error;
    fs::create_directories(data_folder, error);
    int file = open(running_file(data_folder).c_str(), O_RDWR | O_CREAT | O_CLOEXEC, 0644);
    if (file < 0)
        return false;
    if (flock(file, LOCK_EX | LOCK_NB) != 0) {
        close(file);
        return false;
    }
    held = file; // (kept open, and locked, until the process ends)
    return true;
}

bool game_running(const fs::path &data_folder) {
    int file = open(running_file(data_folder).c_str(), O_RDWR | O_CLOEXEC);
    if (file < 0)
        return false;
    bool held = flock(file, LOCK_EX | LOCK_NB) != 0 && errno == EWOULDBLOCK;
    close(file);
    return held;
}

#endif

} // namespace port
