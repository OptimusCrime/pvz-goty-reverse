// Texts: looked up by name, names in them replaced (re/text.md); messages, tool tips and other small things that show them.
#include "framework/library.h"
#include "framework/misc/text_print.h"
#include "game/app/app_originals.h"

namespace pvzre {
namespace {
void Empty(Text* text) { text->capacity = 15; text->size = 0; text->inside[0] = 0; }
int LengthOf(const char* letters) { int length = 0; while (letters[length]) ++length; return length; }
bool IsName(const char* letters, int length) { return length >= 3 && letters[0] == '['; }
void Assign(Text* text, const char* letters) { String_AssignLetters(text, letters, LengthOf(letters)); }
// Puts another text in the place of the first occurrence of a word.
void Replace(Text* text, const char* word, const Text* by) {
    const int at = String_IndexOf(text, word, LengthOf(word), 0);
    if (at != -1) String_ReplacePart(text, at, LengthOf(word), by, 0, -1);
}
}  // namespace

int Text_LengthC(const char* letters) { return LengthOf(letters); }
REPLACE(0x405EB0, 0, Text_LengthC, s0)

// [NAME] becomes the text of that name, anything else stays.
Text* Text_Lookup(Text* result, const Text* text) {
    if (IsName(Letters(text), static_cast<int>(text->size))) {
        MadeText name;
        String_Part(&name, text, 1, static_cast<int>(text->size) - 2);
        return Text_Find(result, &name);
    }
    Empty(result);
    String_AssignPart(result, text, 0, -1);
    return result;
}
REPLACE(0x527CA0, 0, Text_Lookup, edi, edx)

Text* Text_Translate(Text* result, const char* name) {
    const int length = name ? LengthOf(name) : 0;
    if (length > 0 && IsName(name, length)) {
        MadeText inner;
        Empty(&inner);
        String_AssignLetters(&inner, name + 1, length - 2);
        return Text_Find(result, &inner);
    }
    Empty(result);
    String_AssignLetters(result, name ? name : "", length);
    return result;
}
REPLACE(0x527D50, 0, Text_Translate, esi, ecx)

Text* Text_ReplaceName(Text* result, const Text* in, const char* name, const Text* by) {
    Text_Lookup(result, in);
    const int at = String_IndexOf(result, name, LengthOf(name), 0);
    if (at == -1) return result;
    MadeText found;
    Text_Lookup(&found, by);
    String_ReplacePart(result, at, LengthOf(name), &found, 0, -1);
    return result;
}
REPLACE(0x521A30, 0, Text_ReplaceName, s0, edx, ecx, s1)

Text* Text_ReplaceNumber(Text* result, const Text* in, const char* name, int number) {
    Text_Lookup(result, in);
    const int at = String_IndexOf(result, name, LengthOf(name), 0);
    if (at == -1) return result;
    MadeText digits;
    Text_Format(&digits, g_patternNumber, number);
    String_ReplacePart(result, at, LengthOf(name), &digits, 0, -1);
    return result;
}
REPLACE(0x521AF0, 0, Text_ReplaceNumber, s0, edx, s1, s2)

// One text for a single thing, another for more, with the number in it.
Text* Text_FormatCount(Text* result, int count, const char* one, const char* many) {
    const OwnText words(count == 1 ? one : many);
    return Text_ReplaceNumber(result, &words, g_wordCount, count);
}
REPLACE(0x45B360, 8, Text_FormatCount, s0, s1, edi, ecx)

void Text_RemoveReturns(Text* text) {
    for (int at = 0; at < static_cast<int>(text->size);) {
        if (Letters(text)[at] == '\r') String_ReplaceChars(text, at, 0);
        else ++at;
    }
}
REPLACE_VOID(0x527700, 0, Text_RemoveReturns, eax)

Text* Achievements_Name(Text* result, int row) {
    MadeText name;
    Text_Translate(&name, g_achievementTexts[row].name);
    Empty(result);
    Assign(result, Letters(&name));
    return result;
}
REPLACE(0x45BEC0, 4, Achievements_Name, edi, s0)

Text* Achievements_Description(Text* result, int row) {
    MadeText words;
    Text_Translate(&words, g_achievementTexts[row].description);
    Empty(result);
    Assign(result, Letters(&words));
    return result;
}
REPLACE(0x45BF60, 4, Achievements_Description, edi, s0)

Text* Achievements_ServiceName(Text* result, int row) {
    Empty(result);
    Assign(result, g_achievementTexts[row].serviceName);
    return result;
}
REPLACE(0x45C000, 0, Achievements_ServiceName, esi, eax)

// Area and level in it: six areas of ten levels.
Text* Level_FormatName(Text* result, int level) {
    int area = (level - 1) / 10 + 1;
    if (area <= 1) area = 1;
    else if (area >= 6) area = 6;
    return Text_Format(result, g_patternLevel, area, level - area * 10 + 10);
}
REPLACE(0x458EC0, 0, Level_FormatName, esi, ecx)

void* Message_Font(Message* message) {
    if (message->style == 16) return g_fontMessageBig;
    if (message->style >= 1 && message->style <= 18) return g_fontMessage;
    return reinterpret_cast<void*>(std::intptr_t{message->style - 1});  // no such style: the original leaves the number there
}
REPLACE(0x45FBB0, 0, Message_Font, eax)

void Message_Clear(Message* message) {
    for (std::uint32_t& letter : message->letters) {
        Animation* const animation = message->app->effects ? message->app->effects->animations->Find(letter) : nullptr;
        if (!animation) continue;
        Reanim_Free(animation);
        letter = 0;
    }
}
REPLACE_VOID(0x45F1D0, 0, Message_Clear, edi)

void ToolTip_SetHeading(ToolTip* tip, const Text* text) {
    { MadeText words; String_AssignPart(&FieldAt<Text>(tip, 0), Text_Lookup(&words, text), 0, -1); }
    ToolTip_CalculateSize(tip);
}
REPLACE_VOID(0x529060, 0, ToolTip_SetHeading, esi, edx)

void ToolTip_SetBody(ToolTip* tip, const Text* text) {
    { MadeText words; String_AssignPart(&FieldAt<Text>(tip, 0x1C), Text_Lookup(&words, text), 0, -1); }
    ToolTip_CalculateSize(tip);
}
REPLACE_VOID(0x528FE0, 0, ToolTip_SetBody, esi, edx)

void ToolTip_SetWarning(ToolTip* tip, const Text* text) {
    { MadeText words; String_AssignPart(&FieldAt<Text>(tip, 0x38), Text_Lookup(&words, text), 0, -1); }
    ToolTip_CalculateSize(tip);
}
REPLACE_VOID(0x5290E0, 0, ToolTip_SetWarning, esi, edx)

void ToolTip_FreeTexts(ToolTip* tip) {
    for (const int place : {0x38, 0x1C, 0}) {
        Text& text = FieldAt<Text>(tip, place);
        if (text.capacity >= 16) Library_Delete(text.elsewhere);
        Empty(&text);
    }
}
REPLACE_VOID(0x40BE60, 0, ToolTip_FreeTexts, esi)

// What the player holds, at the start of a level.
Hand* HeldPacket_Construct(Hand* hand) {
    App* const app = g_newRecordsApp;
    hand->app = app;
    hand->board = app->board;
    hand->x = hand->y = 0;
    FieldAt<int>(hand, 0x10) = FieldAt<int>(hand, 0x14) = 80;
    hand->visible = false;
    FieldAt<int>(hand, 0x1C) = -1;
    FieldAt<int>(hand, 0x20) = 400000;
    hand->slot = 0;
    hand->type = PlantKind::Peashooter;
    return hand;
}
REPLACE(0x43D010, 0, HeldPacket_Construct, eax)

// An arrow that points at what the lesson wants to be clicked; the one before goes.
void Tutorial_ShowArrow(Board* board, int x, int y) {
    if (Particles* const before = board->app->effects->particles->systems.Find(board->lessonArrow)) ParticleSystem_End(before);
    board->lessonArrow = 0;
    board->lessonArrow = Effects_AddParticles(board->app->effects->particles, static_cast<float>(x), static_cast<float>(y), 400000, 56)->id;
}
REPLACE_VOID(0x4144B0, 8, Tutorial_ShowArrow, edi, s0, s1)
}  // namespace pvzre
