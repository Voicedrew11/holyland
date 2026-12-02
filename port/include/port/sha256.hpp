// SHA-256, for the launcher (its build key, its updates' checks) and the game (a mod from the mods site checked
// against its listing: port/include/port/mod_link.hpp). C++17. Any thread.
#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>

namespace port {

using Sha256 = std::array<std::uint8_t, 32>;

class Sha256Hasher {
public:
    Sha256Hasher();
    void add(std::string_view bytes);
    Sha256 finish(); // once
private:
    void block(const std::uint8_t *p);
    std::array<std::uint32_t, 8> state_;
    std::array<std::uint8_t, 64> pending_;
    std::size_t pending_size_ = 0;
    std::uint64_t total_bytes_ = 0;
};

// 64 lowercase hex digits
std::string to_hex(const Sha256 &digest);

// a file's SHA-256 in hex; "" when it cannot be read
std::string file_sha256(const std::filesystem::path &file);

} // namespace port
