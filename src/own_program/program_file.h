#pragma once
// How a program for Windows with 32 bits lies in its file, as far as we read it (Microsoft's "PE format").
#include <cstddef>
#include <cstdint>
#include <span>

namespace own_program {
struct ProgramStart {
    static constexpr std::uint16_t kMark = 0x5A4D;
    std::uint16_t mark;
    std::uint8_t unused[0x3A];
    std::int32_t head;
};
static_assert(sizeof(ProgramStart) == 0x40);

struct ProgramPart {
    static constexpr std::uint32_t kCode = 0x20000000;
    char name[8];
    std::uint32_t size, place, sizeInFile, inFile, unused[3], kind;
};
static_assert(sizeof(ProgramPart) == 0x28);

struct PartPlace { std::uint32_t place, size; };
struct ProgramHead {
    static constexpr std::uint32_t kMark = 0x4550;
    std::uint32_t mark;
    std::uint16_t machine, partCount;
    std::uint32_t madeAt, unused0[2];
    std::uint16_t moreSize, kind;  // moreSize: what follows here, before the parts
    std::uint8_t unused1[0x1C];
    std::uint32_t base, unused2[7], headSize, unused3[8];
    PartPlace exports, imports, pictures;
    std::span<const ProgramPart> Parts() const {
        constexpr std::size_t kBeforeMore = 0x18;
        return {reinterpret_cast<const ProgramPart*>(reinterpret_cast<const std::uint8_t*>(this) + kBeforeMore + moreSize), partCount};
    }
};
static_assert(offsetof(ProgramHead, base) == 0x34 && offsetof(ProgramHead, headSize) == 0x54 && offsetof(ProgramHead, exports) == 0x78);

struct ImportedLibrary { std::uint32_t wanted, unused[2], name, functions; };  // all from the program's base
}  // namespace own_program
