// The Japanese disc's kana, kanji and full-width signs drawn again from IPA P Mincho, four times as fine as the game's
// 20 x 20 texel cells, for the sharper font (font_sheet.h). Made by tools/make_full_letters.py into full_letters.zst,
// which the game carries (full_letters_blob.cpp, written by the build); unpacked the first time a letter is asked for.
//
// Any thread: the unpacking is done once, under the C++ runtime's guard for a function's statics.
#pragma once

#include <cstdint>
#include <span>

namespace pcr::full_letters {

// A letter's cell, in fine texels
constexpr uint32_t cell_width = 80, cell_height = 80;

// The letter for c: its coverage, 0 (none) to 255, rows top down, written into out (cell_width x cell_height of them).
// False, out untouched, when c is not one of the letters or out is not that size, or the letters did not unpack.
bool coverage(char32_t c, std::span<uint8_t> out);

} // namespace pcr::full_letters
