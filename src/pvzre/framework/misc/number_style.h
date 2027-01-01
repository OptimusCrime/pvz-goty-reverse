#pragma once
// How the player's language writes numbers: the original's C++ library knows it; for the program of its own today's does (number_style_own.cpp).
#include "game_data.h"
#include "framework/misc/text_shared.h"
#include "game/tables.h"

namespace pvzre {
#ifdef PVZRE_OWN_PROGRAM
void Language_Set(const Text* name);  // a name of Windows such as "English_United States"; an unknown one changes nothing
void Language_DigitGroups(Text* groups);  // how many digits stand together, from the right, each number as a letter
char Language_DigitSeparator();
#else
ORIGINAL(0x606290, void, Language_Set, (const Text* name), STACK(0))
namespace misc {
inline void*& g_numberStyle = GameVariable<void*>(0x7E384C);  // the record of the library
}
inline void Language_DigitGroups(Text* groups) {
    constexpr int kGrouping = 0xC;  // places in its table
    CallForeign<void>(misc::g_numberStyle, kGrouping, groups);
}
inline char Language_DigitSeparator() {
    constexpr int kSeparator = 8;
    return CallForeign<char>(misc::g_numberStyle, kSeparator);
}
#endif
}  // namespace pvzre
