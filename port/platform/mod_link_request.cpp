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
#ifdef _WIN32
#include <process.h> // _getpid
#define process_id _getpid
#else
#define process_id getpid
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
constexpr std::size_t kRequestMaxBytes = 2048;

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
    part += "." + std::to_string(process_id()) + ".new"; // (two links at once: each its own, the last renamed wins)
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
    bool too_long = false;
    if (fresh) {
        std::ifstream in(file, std::ios::binary);
        text.resize(kRequestMaxBytes + 1);
        in.read(text.data(), std::streamsize(text.size()));
        text.resize(std::size_t(in.gcount()));
        too_long = text.size() > kRequestMaxBytes;
    }
    fs::remove(file, error);
    while (!text.empty() && (text.back() == '\n' || text.back() == '\r' || text.back() == ' '))
        text.pop_back();
    if (text.empty() || too_long)
        return std::nullopt;
    return text;
}

#ifdef _WIN32

// A lock on the file's first byte, as flock on Linux: the file itself is shared, so a virus scanner or an indexer
// reading it is never taken for a game
HANDLE open_running(const fs::path &data_folder, DWORD disposition) {
    return CreateFileW(running_file(data_folder).c_str(), GENERIC_READ | GENERIC_WRITE,
                       FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, disposition,
                       FILE_ATTRIBUTE_NORMAL, nullptr);
}

bool lock_running(HANDLE file) {
    OVERLAPPED at = {};
    return LockFileEx(file, LOCKFILE_EXCLUSIVE_LOCK | LOCKFILE_FAIL_IMMEDIATELY, 0, 1, 0, &at) != 0;
}

bool game_running_claim(const fs::path &data_folder) {
    static HANDLE held = INVALID_HANDLE_VALUE;
    if (held != INVALID_HANDLE_VALUE)
        return true;
    std::error_code error;
    fs::create_directories(data_folder, error);
    HANDLE file = open_running(data_folder, OPEN_ALWAYS);
    if (file == INVALID_HANDLE_VALUE)
        return false;
    if (!lock_running(file)) {
        CloseHandle(file);
        return false;
    }
    held = file; // (kept open, and locked, until the process ends)
    return true;
}

bool game_running(const fs::path &data_folder) {
    HANDLE file = open_running(data_folder, OPEN_EXISTING);
    if (file == INVALID_HANDLE_VALUE)
        return false;
    bool free = lock_running(file);
    bool held = !free && GetLastError() == ERROR_LOCK_VIOLATION;
    if (free) {
        OVERLAPPED at = {};
        UnlockFileEx(file, 0, 1, 0, &at);
    }
    CloseHandle(file);
    return held;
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
