// Which build of the game a release makes (docs/port/LAUNCHER.md, "Builds"): a new release, other tools or
// other source makes a new key, so a new build; the same ones find the last build and play it.
#pragma once

#include <string>
#include <string_view>

#include "port/sha256.hpp"

namespace launcher {

// SHA-256: the game's too (port/include/port/sha256.hpp)
using port::Sha256;
using port::Sha256Hasher;
using port::to_hex;

// 16 hex digits naming builds/<key>/: the version, the release's manifest (every shipped file and its
// SHA-256) and the tools' id
std::string build_key(std::string_view version, std::string_view manifest, std::string_view toolchain_id);

} // namespace launcher
