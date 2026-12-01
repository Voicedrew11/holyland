// The mods site's Ed25519 key: the public half of the key verdite.org signs each mod's entry with (its
// tools/mod-sync/sign.ts, the MOD_LIST_SIGNING_KEY secret there; made 2026-11-30, its docs/MODS.md), checked by
// port/platform/mod_link.cpp. It vouches for the site's list of mods, not for a Holyland release
// (launcher/release_key.h). A new key is an edit here; builds made before it refuse every entry the new one signs.
#pragma once

#include <array>
#include <cstdint>

namespace port {

inline constexpr std::array<std::uint8_t, 32> kModListKey = {
    0x28, 0xe4, 0x2a, 0x4c, 0xdc, 0x83, 0x17, 0x79, 0xbd, 0xd2, 0x98, 0x30, 0x5d, 0x95, 0xbd, 0xb9, 0xe6, 0xbe, 0xd9, 0x9f, 0xe0, 0xb3, 0x17, 0x7e, 0xa1, 0x5e, 0x4d, 0x26, 0x09, 0x32, 0x8e, 0x67};

} // namespace port
