// A player's name as it was typed, and the number of today (re/app_life.md, re/shop.md).
#include "game/app/app_originals.h"

namespace pvzre {
namespace {
// Seconds since 1970, and the library's record of a day and its time.
struct DayAndTime { int second, minute, hour, day, month, year, weekday, dayOfYear, summerTime; };
ORIGINAL(0x6A209A, std::int64_t, Time_Now, (std::int64_t* maybe), STACK(0))
ORIGINAL(0x405980, void, String_CutFrom, (Text* text, int from, int count), STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x6A211F, int, Time_ToLocal, (DayAndTime* local, const std::int64_t* time), STACK(1) STACK(0))
}  // namespace

// The name in the field of a dialog: no spaces at its ends, single ones within.
Text* Text_TrimName(void* dialog, Text* result) {
    constexpr int kField = 0x194, kTextOfField = 0xA4;
    result->capacity = 15;
    result->size = 0;
    result->inside[0] = 0;
    const char* const field = *reinterpret_cast<const char* const*>(static_cast<const char*>(dialog) + kField);
    const Text* const typed = reinterpret_cast<const Text*>(field + kTextOfField);
    char before = ' ';
    for (int i = 0; i < static_cast<int>(typed->size); ++i) {
        const char letter = Letters(typed)[i];
        if (letter != ' ' || before != ' ') String_AppendRepeated(result, 1, letter);
        before = letter;
    }
    if (result->size && Letters(result)[result->size - 1] == ' ') String_CutFrom(result, result->size - 1, -1);
    return result;
}
REPLACE(0x463D20, 8, Text_TrimName, s0, s1)

int Date_DaysSince2000() {
    constexpr int kYear2000 = 100;  // of the library's years
    const std::int64_t now = Time_Now(nullptr);
    DayAndTime local;
    Time_ToLocal(&local, &now);
    const int years = local.year - kYear2000, before = years - 1;
    return years * 365 + before / 4 - before / 100 + before / 400 + local.dayOfYear + 1;
}
REPLACE(0x45CA20, 0, Date_DaysSince2000, ecx)  // it takes nothing
}  // namespace pvzre
