// The game's texts: reading the list, finding one by its name, and what a mark inside of one sets (re/text.md).
#include <cstring>

#include "framework/misc/archive.h"
#include "game/app/app_originals.h"

namespace pvzre {
ORIGINAL(0x605C80, Text*, String_Trim, (Text* result, const Text* text), STACK(1) STACK(0))
ORIGINAL(0x6057E0, Text*, String_ToUpper, (Text* result, const Text* text), STACK(1) STACK(0))
void Text_RemoveReturns(Text* text);
struct WideText { int unused; union { wchar_t inside[8]; wchar_t* elsewhere; }; std::uint32_t size, capacity; };
static_assert(sizeof(WideText) == sizeof(Text));
ORIGINAL(0x605980, WideText*, String_ToWide, (WideText* result, const Text* text), STACK(1) STACK(0))
ORIGINAL(0x605BC0, Text*, String_FromWideUnchecked, (Text* result, const WideText* text), STACK(1) STACK(0))
THIS_AND(0x5DE050, void, SexyAppBase_SetString, (App* app, const Text* name, const WideText* text), STACK(2) STACK(1))

namespace {
using TextArchive = Archive<0x731CA8>;
const char* const kAsText = reinterpret_cast<const char*>(0x6F9FC0);
constexpr char kNameStart = '[', kNameEnd = ']';
struct MadeWideText : WideText {
    explicit MadeWideText(const Text* text) { String_ToWide(this, text); }
    ~MadeWideText() { if (capacity >= sizeof inside / sizeof(wchar_t)) FreeBlock(elsewhere); }
};
void AssignTrimmed(Text* text, const char* letters, int length) {
    String_AssignLetters(text, letters, length);
    MadeText trimmed;
    String_Trim(&trimmed, text);
    String_AssignPart(text, &trimmed, 0, -1);
}

// The map from names to texts in the framework's application.
struct TextEntry { TextEntry *left, *parent, *right; Text name; WideText text; };
static_assert(offsetof(TextEntry, text) == 0x28);
struct TextMap { void* owner; char unused[0x14]; TextEntry* end; };
struct TextPlace { void* owner; TextEntry* entry; };
TextMap& AllTexts() { return FieldAt<TextMap>(g_newRecordsApp, 0x694); }
}  // namespace
ORIGINAL(0x5288E0, TextPlace*, Map_Find5288e0, (TextMap* map, TextPlace* result, const Text* name), STACK(2) STACK(1) REG(esi, 0))
namespace {
const TextEntry* EntryOf(const Text* name) {
    TextPlace place;
    Map_Find5288e0(&AllTexts(), &place, name);
    return place.entry == AllTexts().end ? nullptr : place.entry;
}
}  // namespace

// A name in brackets. At the end, where only blanks are left, the name is empty.
bool Text_ReadName(const char** at, Text* name) {
    const char* const open = std::strchr(*at, kNameStart);
    if (!open) {
        const char* const blanks = reinterpret_cast<const char*>(0x6F9FB8);
        if (std::strspn(*at, blanks) != std::strlen(*at)) return false;
        String_AssignLetters(name, "", 0);
        return true;
    }
    const char* const start = open + 1;
    const char* const close = std::strchr(start, kNameEnd);
    if (!close) return false;
    const int length = static_cast<int>(close - start);
    AssignTrimmed(name, start, length);
    if (!name->size) return false;
    *at += length + 2;  // the original takes it that nothing stood before the bracket
    return true;
}
REPLACE(0x5275E0, 0, Text_ReadName, s0, ebx)

// All up to the next name.
bool Text_ReadValue(const char** at, Text* text) {
    const char* const next = std::strchr(*at, kNameStart);
    const int length = static_cast<int>(next ? next - *at : std::strlen(*at));
    AssignTrimmed(text, *at, length);
    Text_RemoveReturns(text);
    *at += length;
    return true;
}
REPLACE(0x527750, 0, Text_ReadValue, s0, edi)

bool Text_ReadEntries(const char* letters) {
    const char* at = letters;
    for (;;) {
        OwnText name("");
        if (!Text_ReadName(&at, &name)) return false;
        if (!name.size) return true;
        OwnText text("");
        Text_ReadValue(&at, &text);
        MadeText upper;
        String_ToUpper(&upper, &name);
        MadeWideText wide(&text);
        SexyAppBase_SetString(g_newRecordsApp, &upper, &wide);
    }
}
REPLACE(0x527810, 0, Text_ReadEntries, s0)

// An empty file is fine.
bool Text_LoadFile(const char* name) {
    ArchiveFile* const file = TextArchive::Open(name, kAsText);
    if (!file) return false;
    TextArchive::Seek(file, 0, TextArchive::kFromEnd);
    const int length = TextArchive::Tell(file);
    TextArchive::Seek(file, 0, TextArchive::kFromStart);
    auto* const letters = static_cast<char*>(NewArray(length + 1));
    bool fine = true;
    if (length > 0) {
        const int read = TextArchive::Read(letters, length, file);
        letters[read] = 0;
        fine = read > 0 && Text_ReadEntries(letters);
    }
    TextArchive::Close(file);
    FreeArray(letters);
    return fine;
}
REPLACE(0x5279C0, 0, Text_LoadFile, eax)

void Text_LoadListOrStop(const char* name) {
    constexpr int kWindowOf = 0x374, kExclamation = 0x30;
    if (Text_LoadFile(name)) return;
    MadeText words;
    Text_FormatName(&words, reinterpret_cast<const char*>(0x6F9FC4), name);
    void* window = g_newRecordsApp ? FieldAt<void*>(g_newRecordsApp, kWindowOf) : nullptr;
    if (!window) window = CallLibrary<void*>(reinterpret_cast<void*>(0x6D53DC), 0);
    CallLibrary<int>(reinterpret_cast<void*>(0x6D52A4), 0, window, Letters(&words), reinterpret_cast<const char*>(0x6EE648), kExclamation);
}
REPLACE_VOID(0x527B00, 0, Text_LoadListOrStop, eax)

// One that is missing is shown as such.
Text* Text_Find(Text* result, const Text* name) {
    OwnText copy("");
    String_AssignPart(&copy, name, 0, -1);
    if (const TextEntry* const entry = EntryOf(&copy)) String_FromWideUnchecked(result, &entry->text);
    else Text_FormatName(result, reinterpret_cast<const char*>(0x6F9FEC), Letters(name));
    return result;
}
REPLACE(0x527B80, 0, Text_Find, s0, ecx)

// Is there a text for this [NAME]? What stands last is taken for the bracket.
bool Text_Exists(const Text* name) {
    constexpr int kShortest = 3, kBrackets = 2;
    if (static_cast<int>(name->size) < kShortest || Letters(name)[0] != kNameStart) return false;
    MadeText inside;
    String_Part(&inside, name, 1, static_cast<int>(name->size) - kBrackets);
    return EntryOf(&inside) != nullptr;
}
REPLACE(0x527E40, 0, Text_Exists, edx)

struct TextMarks { const char* name; void** font; Colour colour; int lineChange, flags; };
static_assert(sizeof(TextMarks) == 0x20);
// The first mark that the word begins with. No font and no colour: they stay as they are.
void Text_ApplyMark(const char* word, TextMarks* now) {
    const TextMarks* const marks = *reinterpret_cast<const TextMarks**>(0x723ACC);
    const int count = *reinterpret_cast<const int*>(0x7254D0);
    for (int i = 0; i < count; ++i) {
        const TextMarks& mark = marks[i];
        if (std::strncmp(word, mark.name, std::strlen(mark.name)) != 0) continue;
        if (mark.font) now->font = mark.font;
        if (mark.colour.red || mark.colour.green || mark.colour.blue || mark.colour.alpha) now->colour = mark.colour;
        now->lineChange = mark.lineChange;
        now->flags = mark.flags;
        return;
    }
}
REPLACE_VOID(0x527F30, 0, Text_ApplyMark, s0, s1)
}  // namespace pvzre
