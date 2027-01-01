// The player's language for the program of its own (number_style.h), from today's C++ library. Empty in pvzre.dll.
#include "game_data.h"
#include "framework/misc/number_style.h"
#ifdef PVZRE_OWN_PROGRAM
#include <locale>
#include <stdexcept>

namespace pvzre {
using namespace misc;
namespace {
std::locale LocaleOr(const char* name, const std::locale& otherwise) {
    try {
        return std::locale(name);
    } catch (const std::runtime_error&) {
        return otherwise;
    }
}
std::locale& Language() {
    static std::locale language = LocaleOr("English_United States", std::locale::classic());  // as the original begins
    return language;
}
const std::numpunct<char>& Style() { return std::use_facet<std::numpunct<char>>(Language()); }
}  // namespace

void Language_Set(const Text* name) {
    String_AssignString(&GameVariable<Text>(0x7E39A4), name);  // the name last asked for, known or not
    Language() = LocaleOr(Letters(*name), Language());
}
void Language_DigitGroups(Text* groups) { String_FromC(groups, Style().grouping().c_str()); }
char Language_DigitSeparator() { return Style().thousands_sep(); }
}  // namespace pvzre
#endif  // PVZRE_OWN_PROGRAM
