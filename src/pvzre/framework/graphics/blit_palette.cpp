// The colours of a small picture as a list of at most 256, and for each pixel its number in it (re/framework_textures.md).
#include <algorithm>
#include <cstdint>

#include "replace.h"

namespace pvzre {
namespace {
// The colours found so far in the order of their values, each with the number it got.
class KnownColours {
public:
    static constexpr int kMost = 256;
    int Count() const { return count_; }
    // Where a colour stands, or where it would.
    int PlaceOf(std::uint32_t colour) const { return static_cast<int>(std::lower_bound(sorted_, sorted_ + count_, colour) - sorted_); }
    bool Has(int place, std::uint32_t colour) const { return place < count_ && sorted_[place] == colour; }
    std::uint8_t NumberAt(int place) const { return numbers_[place]; }
    void Insert(int place, std::uint32_t colour) {
        std::copy_backward(sorted_ + place, sorted_ + count_, sorted_ + count_ + 1);
        std::copy_backward(numbers_ + place, numbers_ + count_, numbers_ + count_ + 1);
        sorted_[place] = colour;
        numbers_[place] = static_cast<std::uint8_t>(count_++);
    }
private:
    std::uint32_t sorted_[kMost];
    std::uint8_t numbers_[kMost];
    int count_ = 0;
};
}  // namespace

// False when there are more colours than numbers; what was written until then stays.
bool Palette_Quantize(const std::uint32_t* bits, int width, int height, std::uint8_t* numbers, std::uint32_t* colours) {
    KnownColours known;
    for (int i = 0; i < width * height; ++i) {
        const std::uint32_t colour = bits[i];
        const int place = known.PlaceOf(colour);
        if (!known.Has(place, colour)) {
            if (known.Count() >= KnownColours::kMost) return false;
            colours[known.Count()] = colour;
            known.Insert(place, colour);
        }
        numbers[i] = known.NumberAt(place);
    }
    return true;
}
REPLACE(0x5BBCE0, 0, Palette_Quantize, s0, s1, s2, s3, s4)
}  // namespace pvzre
