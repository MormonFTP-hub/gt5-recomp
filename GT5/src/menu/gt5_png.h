// gt5_png.h - a picture as a PNG file, 8 or 16 bits a colour: screenshots, photos and their framed copies, the same on every system.
// Nothing here knows the menu or the graphics card.
#pragma once
#include <cstdint>
#include <filesystem>
#include <functional>

namespace gt5png {

// Row y as red, green, blue: bytes, or 16-bit values (0..65535) in this machine's order. Asked for from several threads at once.
typedef std::function<void(unsigned y, uint8_t* rgb)> Row8;
typedef std::function<void(unsigned y, uint16_t* rgb)> Row16;

// The whole file, or none: one that can't be written to its end is removed. However large the picture is, only a few rows of it are in
// memory here at a time.
bool write8(const std::filesystem::path& file, unsigned w, unsigned h, const Row8& row);
bool write16(const std::filesystem::path& file, unsigned w, unsigned h, const Row16& row);

}  // namespace gt5png
