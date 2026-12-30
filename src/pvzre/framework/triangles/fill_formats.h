#pragma once
// The four layouts of a pixel on the ground: writing a colour, covering the ground with it in part, adding it.
// Colours come in as 8 bits each of red, green and blue. For covering and adding they are already weighted with their alpha.
#include <cstdint>

namespace pvzre {
constexpr std::uint32_t kRed = 0xFF0000, kGreen = 0xFF00, kBlue = 0xFF, kRedBlue = kRed | kBlue, kSolid = 0xFF000000;
constexpr std::uint32_t kFullAlpha = 0xFF;

// All bits of a colour if the sum ran over into the bit above it.
constexpr std::uint32_t Overrun(std::uint32_t sum, int bit, std::uint32_t colour) { return (sum >> bit & 1) * colour; }

struct FillFormat8888 {  // with an alpha of its own
    using Pixel = std::uint32_t;
    static constexpr bool kCanAdd = false;
    static constexpr std::uint32_t kWhole = 0x100;
    static Pixel Copy(std::uint32_t colour) { return colour | kSolid; }
    static Pixel Cover(std::uint32_t ground, std::uint32_t light, std::uint32_t alpha) {
        const std::uint32_t groundAlpha = ground >> 24, rest = kWhole - alpha, sum = kWhole - ((kWhole - groundAlpha) * rest >> 8);
        const auto mixed = [=](std::uint32_t mask) { return (((ground & mask) * groundAlpha >> 8 & mask) * rest + ((light & mask) << 8)) / sum & mask; };
        return mixed(kRed) | mixed(kGreen) | mixed(kBlue) | (sum - 1) << 24;
    }
};

struct FillFormat888 {
    using Pixel = std::uint32_t;
    static constexpr bool kCanAdd = true;
    static Pixel Copy(std::uint32_t colour) { return colour | kSolid; }
    static Pixel Cover(std::uint32_t ground, std::uint32_t light, std::uint32_t alpha) {
        const std::uint32_t rest = kFullAlpha - alpha;
        return (((ground & kRedBlue) * rest >> 8 & kRedBlue) | ((ground & kGreen) * rest >> 8 & kGreen)) + (light & (kRedBlue | kGreen)) | kSolid;
    }
    static Pixel Add(std::uint32_t ground, std::uint32_t light) {
        const std::uint32_t redBlue = (ground & kRedBlue) + (light & kRedBlue), green = (ground & kGreen) + (light & kGreen);
        return ((redBlue | Overrun(redBlue, 24, kRed) | Overrun(redBlue, 8, kBlue)) & kRedBlue) | ((green | Overrun(green, 16, kGreen)) & kGreen) | kSolid;
    }
};

struct FillFormat565 {
    using Pixel = std::uint16_t;
    static constexpr bool kCanAdd = true;
    static Pixel Copy(std::uint32_t colour) { return Pack(colour, colour); }
    static Pixel Cover(std::uint32_t ground, std::uint32_t light, std::uint32_t alpha) {
        const std::uint32_t rest = kFullAlpha - alpha;
        return Pack(((RedBlue(ground) * rest + kHalf) >> 8 & kRedBlue) + (light & kRedBlue), ((Green(ground) * rest + kHalf) >> 8 & kGreen) + (light & kGreen));
    }
    static Pixel Add(std::uint32_t ground, std::uint32_t light) {
        const std::uint32_t redBlue = RedBlue(ground) + (light & kRedBlue), green = Green(ground) + (light & kGreen);
        return Pack(redBlue | Overrun(redBlue, 24, kRed) | Overrun(redBlue, 8, kBlue), green | Overrun(green, 16, kGreen));
    }

private:
    static constexpr std::uint32_t kHalf = 0x80;
    // The ground's colours with 8 bits, the new low ones set.
    static std::uint32_t RedBlue(std::uint32_t ground) { return ((ground & 0xF800) << 5 | (ground & 0x1F)) << 3 | 0x70007; }
    static std::uint32_t Green(std::uint32_t ground) { return (ground & 0x7E0) << 5 | 0x300; }
    static Pixel Pack(std::uint32_t redBlue, std::uint32_t green) { return static_cast<Pixel>((redBlue >> 8 & 0xF800) | (green >> 5 & 0x7E0) | (redBlue >> 3 & 0x1F)); }
};

struct FillFormat555 {  // covers with 5 bits of alpha
    using Pixel = std::uint16_t;
    static constexpr bool kCanAdd = false;
    static Pixel Copy(std::uint32_t colour) { return static_cast<Pixel>((colour >> 9 & 0x7C00) | (colour >> 6 & 0x3E0) | (colour >> 3 & 0x1F)); }
    static Pixel Cover(std::uint32_t ground, std::uint32_t light, std::uint32_t alpha) {
        constexpr std::uint32_t kGreen5 = 0x3E0, kRedBlue5 = 0x7C1F;
        const std::uint32_t rest = (kFullAlpha - alpha) >> 3;
        return static_cast<Pixel>((((ground & kGreen5) * rest >> 5 & kGreen5) | ((ground & kRedBlue5) * rest >> 5 & kRedBlue5)) + Copy(light));
    }
};
}  // namespace pvzre
