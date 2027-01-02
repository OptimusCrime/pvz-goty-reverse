#pragma once
// The checksum SHA-256 (FIPS 180-4).
#include <array>
#include <cstdint>
#include <span>

namespace own_program {
using Sha256 = std::array<std::uint8_t, 32>;
Sha256 Sha256Of(std::span<const std::uint8_t> bytes);
}  // namespace own_program
