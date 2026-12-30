// Playing back a recording (docs/replaying.md). The original can not do it by itself: at its start it asks the recording for the
// properties file before it has loaded the recording. So the launcher holds the game in GameApp_Init (it jumps on the spot),
// behind its first step, which reads the command line, and before the properties; the DLL has the recording loaded there by the original's own function, and lets the game go on.
#pragma once
#include <cstdint>

namespace pvzre {
inline constexpr std::uint32_t kInitAt = 0x456950, kHoldAt = 0x456985, kReadDemoAt = 0x5CD540, kSeedAt = 0x605330, kPrepareAt = 0x5D89A0, kPlayerAt = 0x5D8AA0, kAppAt = 0x731C50;
inline constexpr unsigned char kHold[2] = {0xEB, 0xFE}, kHoldPlace[2] = {0x38, 0x9D};  // jump on the spot; what stands there otherwise
inline constexpr std::uint32_t kWaitInTest = 0x5CD500;  // tools/check_playing.py puts its loading thread here; the game never uses it so
// The same place in our own GameApp_Init, which the game is in when the DLL was there first. Whoever plays a recording waits in it; nothing otherwise.
inline void (*g_atStart)() = nullptr;
}  // namespace pvzre
