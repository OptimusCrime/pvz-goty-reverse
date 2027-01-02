#pragma once
// Something that the system's letters are written on (letters.cpp): the pixels of a surface or of a bitmap, or nothing when only the size of a text is asked for.
#include <cstdint>

#include "portable/screen.h"

namespace portable {
struct Canvas {
    std::uint32_t* pixels;
    Size size;
    std::uint32_t colour = 0;  // as Windows has it: 0xBBGGRR
    void* font = nullptr;      // null: the usual one
    void* bitmap = nullptr;
    bool isCut = false;        // nothing outside of the cut
    Corner cut{};
    Size cutSize{};
    Canvas(std::uint32_t* pixels, Size size) : pixels(pixels), size(size) {}
};
}  // namespace portable
