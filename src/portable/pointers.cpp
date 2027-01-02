// Pictures for the pointer and the window: the system's own, those made of two bitmaps among the game's data, and those in the player's copy of the program.
#include <SDL3/SDL.h>

#include <algorithm>
#include <cstddef>
#include <cstring>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "game_text.h"
#include "portable/windows.h"

namespace portable {
namespace {
// ---- what is packed into a program for Windows: a tree of three levels, by kind, name and language
using Bytes = std::span<const std::byte>;
enum PackedKind : std::uint32_t { kPointer = 1, kIcon = 3, kPointerGroup = 12, kIconGroup = 14 };
struct Key { std::uint32_t number; const char* name; };  // a name, or if there is none a number

template <class T> T ReadAt(Bytes bytes, std::size_t place) {
    T value{};
    if (place + sizeof value <= bytes.size()) std::memcpy(&value, bytes.data() + place, sizeof value);
    return value;
}
class Packed {
    static constexpr std::uint32_t kBelow = 0x80000000;  // another level, or a name
    Bytes program_, tree_;
    bool IsNamed(std::uint32_t name, const Key& key) const {
        if (!(name & kBelow)) return !key.name && name == key.number;
        if (!key.name) return false;
        const std::size_t place = name & ~kBelow, length = ReadAt<std::uint16_t>(tree_, place);
        if (std::strlen(key.name) != length) return false;
        for (std::size_t i = 0; i < length; ++i)
            if (ReadAt<std::uint16_t>(tree_, place + 2 * (i + 1)) != static_cast<unsigned char>(key.name[i])) return false;
        return true;
    }
    // Without a key the first.
    std::optional<std::uint32_t> Below(std::size_t level, const Key* key) const {
        constexpr std::size_t kHead = 16, kEntry = 8;
        const int count = ReadAt<std::uint16_t>(tree_, level + 12) + ReadAt<std::uint16_t>(tree_, level + 14);
        for (int i = 0; i < count; ++i) {
            const std::size_t entry = level + kHead + i * kEntry;
            if (!key || IsNamed(ReadAt<std::uint32_t>(tree_, entry), *key)) return ReadAt<std::uint32_t>(tree_, entry + 4) & ~kBelow;
        }
        return std::nullopt;
    }
public:
    Packed() : program_(reinterpret_cast<const std::byte*>(pvzre::InPlayerCopy(pvzre::kFirstPlace)), pvzre::kBehindPlaces - pvzre::kFirstPlace) {
        constexpr std::size_t kPlaceOfHead = 0x3C, kPlaceOfTree = 0x88;
        const std::size_t tree = ReadAt<std::uint32_t>(program_, ReadAt<std::uint32_t>(program_, kPlaceOfHead) + kPlaceOfTree);
        if (tree != 0 && tree < program_.size()) tree_ = program_.subspan(tree);
    }
    Bytes Find(PackedKind kind, const Key& name) const {
        const Key kindKey{kind, nullptr};
        const auto names = Below(0, &kindKey);
        const auto languages = names ? Below(*names, &name) : std::nullopt;
        const auto leaf = languages ? Below(*languages, nullptr) : std::nullopt;
        if (!leaf) return {};
        const std::size_t place = ReadAt<std::uint32_t>(tree_, *leaf), size = ReadAt<std::uint32_t>(tree_, *leaf + 4);
        return place + size <= program_.size() ? program_.subspan(place, size) : Bytes{};
    }
};

// ---- a picture as icons and pointers have it: the colours and below them which pixels are clear, both from the bottom up
using Surface = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;
Surface Unpack(Bytes bytes) {
    struct Head { std::uint32_t size; int width, bothHeights; std::uint16_t planes, bits; std::uint32_t packing, unused[3], colours, important; };
    const auto head = ReadAt<Head>(bytes, 0);
    Surface none(nullptr, SDL_DestroySurface);
    const int width = head.width, height = head.bothHeights / 2;
    constexpr int kLargest = 256;
    if (head.size != sizeof(Head) || width <= 0 || width > kLargest || height <= 0 || height > kLargest || head.bits == 16) return none;  // also those that are packed as png
    const std::size_t colours = head.bits > 8 ? 0 : head.colours ? head.colours : std::size_t{1} << head.bits;
    const std::size_t rowBytes = (static_cast<std::size_t>(width) * head.bits + 31) / 32 * 4, clearRowBytes = (static_cast<std::size_t>(width) + 31) / 32 * 4;
    const std::size_t pixels = head.size + colours * 4, clear = pixels + rowBytes * height;

    Surface surface(SDL_CreateSurface(width, height, SDL_PIXELFORMAT_ARGB8888), SDL_DestroySurface);
    if (!surface) return none;
    constexpr std::uint32_t kSolid = 0xFF000000;
    for (int y = 0; y < height; ++y) {
        auto* const row = reinterpret_cast<std::uint32_t*>(static_cast<std::byte*>(surface->pixels) + y * surface->pitch);
        const std::size_t fromBottom = height - 1 - y, from = pixels + fromBottom * rowBytes;
        for (int x = 0; x < width; ++x) {
            const bool isClear = ReadAt<std::uint8_t>(bytes, clear + fromBottom * clearRowBytes + x / 8) >> (7 - x % 8) & 1;
            std::uint32_t colour = 0;
            if (head.bits == 32) colour = ReadAt<std::uint32_t>(bytes, from + x * 4);
            else if (head.bits == 24) colour = ReadAt<std::uint32_t>(bytes, from + x * 3) & 0xFFFFFF;
            else {
                const int inByte = 8 / head.bits;
                const int index = ReadAt<std::uint8_t>(bytes, from + x / inByte) >> (inByte - 1 - x % inByte) * head.bits & ((1 << head.bits) - 1);
                colour = ReadAt<std::uint32_t>(bytes, head.size + index * 4) & 0xFFFFFF;
            }
            row[x] = head.bits == 32 && colour >> 24 ? colour : isClear ? 0 : colour | kSolid;
        }
    }
    return surface;
}
// Of several sizes the one nearest to the usual 32 pixels; of those the one with the most colours.
Surface FromProgram(PackedKind group, PackedKind single, const Key& name, Corner* middle) {
    constexpr std::size_t kHead = 6, kEntry = 14;
    constexpr int kUsualSide = 32;
    const Packed packed;
    const Bytes list = packed.Find(group, name);
    Surface best(nullptr, SDL_DestroySurface);
    const int count = ReadAt<std::uint16_t>(list, 4);
    int bestBits = 0;
    for (int i = 0; i < count; ++i) {
        const std::size_t entry = kHead + i * kEntry;
        Bytes bytes = packed.Find(single, {ReadAt<std::uint16_t>(list, entry + 12), nullptr});
        Corner itsMiddle{};
        if (single == kPointer && bytes.size() > 4) {
            itsMiddle = {ReadAt<std::int16_t>(bytes, 0), ReadAt<std::int16_t>(bytes, 2)};
            bytes = bytes.subspan(4);
        }
        Surface picture = Unpack(bytes);
        if (!picture) continue;
        const int bits = ReadAt<std::uint16_t>(bytes, 14), off = std::abs(picture->w - kUsualSide), bestOff = best ? std::abs(best->w - kUsualSide) : INT_MAX;
        if (off > bestOff || (off == bestOff && bits <= bestBits)) continue;
        best = std::move(picture);
        bestBits = bits;
        if (middle) *middle = itsMiddle;
    }
    return best;
}
// Windows takes a number in the place of a name.
Key KeyFrom(const char* name) {
    constexpr std::uintptr_t kNumbers = 0x10000;
    const auto number = reinterpret_cast<std::uintptr_t>(name);
    return number < kNumbers ? Key{static_cast<std::uint32_t>(number), nullptr} : Key{0, name};
}

// ---- pointers
SDL_SystemCursor SystemPointer(std::uintptr_t number) {
    switch (number) {
        case 0x7F01: return SDL_SYSTEM_CURSOR_TEXT;
        case 0x7F02: return SDL_SYSTEM_CURSOR_WAIT;
        case 0x7F82: return SDL_SYSTEM_CURSOR_NWSE_RESIZE;
        case 0x7F83: return SDL_SYSTEM_CURSOR_NESW_RESIZE;
        case 0x7F84: return SDL_SYSTEM_CURSOR_EW_RESIZE;
        case 0x7F85: return SDL_SYSTEM_CURSOR_NS_RESIZE;
        case 0x7F86: return SDL_SYSTEM_CURSOR_MOVE;
        case 0x7F88: return SDL_SYSTEM_CURSOR_NOT_ALLOWED;
        default: return SDL_SYSTEM_CURSOR_DEFAULT;
    }
}
// The game asks for the same one again and again.
void* LoadPointer(void* module, const char* name) {
    static std::map<std::pair<void*, std::uintptr_t>, SDL_Cursor*> loaded;
    const auto [place, isNew] = loaded.try_emplace({module, reinterpret_cast<std::uintptr_t>(name)}, nullptr);
    if (!isNew) return place->second;
    if (!module) return place->second = SDL_CreateSystemCursor(SystemPointer(reinterpret_cast<std::uintptr_t>(name)));
    Corner middle{};
    const Surface picture = FromProgram(kPointerGroup, kPointer, KeyFrom(name), &middle);
    return place->second = picture ? SDL_CreateColorCursor(picture.get(), middle.x, middle.y) : nullptr;
}
// Two bits for a pixel: whether the ground stays, and whether it is white (or, where the ground stays, turned over). SDL has them as dark and as covered.
void* MakePointer(void*, int x, int y, int width, int height, const std::uint8_t* stays, const std::uint8_t* light) {
    const std::size_t count = static_cast<std::size_t>(width) / 8 * height;
    std::vector<Uint8> dark(count), covered(count);
    for (std::size_t i = 0; i < count; ++i) {
        dark[i] = static_cast<Uint8>(~(stays[i] ^ light[i]));
        covered[i] = static_cast<Uint8>(~stays[i]);
    }
    return SDL_CreateCursor(dark.data(), covered.data(), width, height, x, y);
}
int EndPointer(SDL_Cursor* pointer) {
    SDL_DestroyCursor(pointer);
    return 1;
}
void* UsePointer(SDL_Cursor* pointer) {
    static SDL_Cursor* used = nullptr;
    SDL_Cursor* const before = used;
    if (!SDL_IsMainThread() || (pointer == used && pointer)) return before;
    used = pointer;
    if (pointer) {
        SDL_SetCursor(pointer);
        SDL_ShowCursor();
    } else SDL_HideCursor();
    return before;
}

void* LoadIcon(void*, const char* name) { return FromProgram(kIconGroup, kIcon, KeyFrom(name), nullptr).release(); }  // one for the whole time
}  // namespace

void UseIcon(SDL_Window* window, void* icon) { SDL_SetWindowIcon(window, static_cast<SDL_Surface*>(icon)); }

Functions PointerFunctions() {
    static const Named kFunctions[] = {{"LoadCursorA", LoadPointer}, {"CreateCursor", MakePointer}, {"DestroyCursor", EndPointer}, {"SetCursor", UsePointer}, {"LoadIconA", LoadIcon}};
    return kFunctions;
}
}  // namespace portable
