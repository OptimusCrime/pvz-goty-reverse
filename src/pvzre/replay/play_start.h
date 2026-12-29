// Playing back a recording (docs/replaying.md). The original can not do it by itself: at its start it asks the recording for the
// properties file before it has loaded the recording. So the launcher holds the game at the start of GameApp_Init (it jumps on
// the spot), the DLL has the recording loaded there by the original's own function, and lets the game go on.
#pragma once
#include <cstdint>

namespace pvzre {
inline constexpr std::uint32_t kInitAt = 0x456950, kReadDemoAt = 0x5CD540, kSeedAt = 0x605330, kAppAt = 0x731C50;
inline constexpr unsigned char kHold[2] = {0xEB, 0xFE}, kInitStart[2] = {0x55, 0x8B};  // jump on the spot; what stands there otherwise
}  // namespace pvzre
