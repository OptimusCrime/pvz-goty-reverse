// The game's texts: reading the list, finding one by its name, and what a mark inside of one sets (re/text.md).
#include "layout.h"
#include "framework/containers/container_functions.h"
#include "framework/texts.h"
#include <cstring>

#include "game_data.h"
#include "framework/library.h"
#include "framework/misc/archive.h"
#include "framework/misc/text_print.h"
#include "game/app/app_originals.h"

namespace pvzre {  // written elsewhere
struct Program; void SexyAppBase_SetString(Program* program, const Text* name, const WideText* value);
}  // namespace pvzre

namespace pvzre {
Text* String_Trim(Text* result, const Text* text);
Text* String_ToUpper(Text* result, const Text* text);
void Text_RemoveReturns(Text* text);
WideText* String_ToWide(WideText* result, const Text* text);
Text* String_FromWideUnchecked(Text* result, const WideText* text);
inline void SexyAppBase_SetString(App* app, const Text* name, const WideText* text) { return Same<void>(static_cast<void (*)(Program*, const Text*, const WideText*)>(pvzre::SexyAppBase_SetString), app, name, text); }

namespace {
using TextArchive = Archive<0x731CA8>;
constexpr GameTextAt kAsText{0x6F9FC0};
constexpr char kNameStart = '[', kNameEnd = ']';
struct MadeWideText : WideText {
    explicit MadeWideText(const Text* text) { String_ToWide(this, text); }
    ~MadeWideText() { WideString_Free(this); }
};
void AssignTrimmed(Text* text, const char* letters, int length) {
    String_AssignLetters(text, letters, length);
    MadeText trimmed;
    String_Trim(&trimmed, text);
    String_AssignPart(text, &trimmed, 0, -1);
}

// The map from names to texts in the framework's application.
struct TextEntry { TextEntry *left, *parent, *right; Text name; WideText text; };
static_assert(In32Bits(offsetof(TextEntry, text) == 0x28));
struct TextMap { void* owner; char unused[0x14]; TextEntry* end; };
struct TextPlace { void* owner; TextEntry* entry; };
TextMap& AllTexts() { return FieldAt<TextMap>(g_newRecordsApp, 0x694); }
}  // namespace
inline TextPlace* Map_Find5288e0(TextMap* map, TextPlace* result, const Text* name) { return Same<TextPlace*>(containers::GameStringMap_Find, map, result, name); }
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
        const char* const blanks = GameText(0x6F9FB8);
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
    auto* const letters = static_cast<char*>(Library_NewArray(length + 1));
    bool fine = true;
    if (length > 0) {
        const int read = TextArchive::Read(letters, length, file);
        letters[read] = 0;
        fine = read > 0 && Text_ReadEntries(letters);
    }
    TextArchive::Close(file);
    Library_DeleteArray(letters);
    return fine;
}
REPLACE(0x5279C0, 0, Text_LoadFile, eax)

void Text_LoadListOrStop(const char* name) {
    constexpr int kWindowOf = 0x374, kExclamation = 0x30;
    if (Text_LoadFile(name)) return;
    MadeText words;
    Text_Format(&words, GameText(0x6F9FC4), name);
    void* window = g_newRecordsApp ? FieldAt<void*>(g_newRecordsApp, kWindowOf) : nullptr;
    if (!window) window = CallLibrary<void*>(WindowsFunction(0x6D53DC), 0);
    CallLibrary<int>(WindowsFunction(0x6D52A4), 0, window, Letters(&words), GameText(0x6EE648), kExclamation);
}
REPLACE_VOID(0x527B00, 0, Text_LoadListOrStop, eax)

// One that is missing is shown as such.
Text* Text_Find(Text* result, const Text* name) {
    OwnText copy("");
    String_AssignPart(&copy, name, 0, -1);
    if (const TextEntry* const entry = EntryOf(&copy)) String_FromWideUnchecked(result, &entry->text);
    else Text_Format(result, GameText(0x6F9FEC), Letters(name));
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
static_assert(In32Bits(sizeof(TextMarks) == 0x20));
// The first mark that the word begins with. No font and no colour: they stay as they are.
void Text_ApplyMark(const char* word, TextMarks* now) {
    const TextMarks* const marks = GameVariable<const TextMarks*>(0x723ACC);
    const int count = GameVariable<const int>(0x7254D0);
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
