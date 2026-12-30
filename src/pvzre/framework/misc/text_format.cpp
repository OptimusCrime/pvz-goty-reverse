// Texts from patterns: numbers put in as in C, %names% from a list of properties (re/framework_app.md).
#include <cstdarg>

#include "framework/misc/text_maps.h"
#include "framework/misc/text_shared.h"
#include "framework/misc/windows_calls.h"

namespace pvzre {
using namespace misc;
namespace {
constexpr int kUsualLetters = 160, kMostLetters = 1'000'000;
ORIGINAL(0x6A2679, int, Library_Print, (char* room, int letters, const char* pattern, const void* arguments), STACK(3) STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6A67C4, char*, Library_Resize, (char* block, int size), STACK(1) STACK(0))
ORIGINAL(0x6A53BD, void, Library_Free, (void* block), STACK(0))
ORIGINAL(0x627A50, Text*, String_FromPlaces, (Text* text, const Text* owner, const char* from, const Text* sameOwner, const char* to), STACK(4) STACK(3) STACK(2) STACK(1) REG(ecx, 0))
}  // namespace

Text* String_FormatWithList(Text* result, const char* pattern, const void* arguments) {
    char room[kUsualLetters + 1];
    int letters = Library_Print(room, kUsualLetters, pattern, arguments);
    if (letters >= 0 && letters <= kUsualLetters) {
        room[letters] = 0;
        return String_FromC(result, room);
    }
    char* block = nullptr;
    for (int size = kUsualLetters; (letters == -1 || letters > size) && size < kMostLetters;) {
        size *= 2;
        block = Library_Resize(block, size + 1);
        letters = Library_Print(block, size, pattern, arguments);
    }
    if (letters == -1) {
        Library_Free(block);
        return String_FromC(result, "");
    }
    block[letters] = 0;
    LocalText made(block);
    Library_Free(block);
    return String_Copy(result, &made);
}
REPLACE(0x606E20, 0, String_FormatWithList, s0, s1, s2)

// The original takes any number of values behind the pattern; the bridge hands on where they lie.
Text* Text_FormatFrom(Text* result, const char* pattern, const void* values) {
    LocalText made([&](Text* t) { String_FormatWithList(t, pattern, values); });
    return String_Copy(result, &made);
}

// %name% becomes the value of that property, nothing if there is none; what comes in is looked at again.
Text* String_Evaluate(Text* result, const Text* text, const TextMap* values) {
    LocalText made(text);
    for (;;) {
        const int start = IndexOf(made, '%');
        const int end = start == kNotFound ? kNotFound : IndexOf(made, '%', start + 1);
        if (end == kNotFound) break;
        LocalText name([&](Text* t) { String_Part(t, &made, start + 1, end - start - 1); });
        LocalText value;
        if (const TextNode* found = values->Find(name)) String_AssignString(&value, &found->value);
        else String_AssignC(&value, "");
        String_Erase(&made, start, end + 1 - start);
        Text put;  // the library makes a text of the letters first
        String_FromPlaces(&put, &value, Letters(value), &value, Letters(value) + Length(value));
        String_ReplaceAll(&made, start, 0, &put);
        String_Free(&put);
    }
    return String_Copy(result, &made);
}
REPLACE(0x6070B0, 0, String_Evaluate, s0, s1, s2)
}  // namespace pvzre
