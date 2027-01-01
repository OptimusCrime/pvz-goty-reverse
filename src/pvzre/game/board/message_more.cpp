// The letters of a flying message, amounts of money, questions to the player, typed words (re/text.md, re/dialogs.md, re/app_life.md).
#include "framework/tables/font_tables.h"
#include "framework/tables/program_table.h"
#include "framework/tables/widget_tables.h"
#include "game/app/app_originals.h"

namespace pvzre {
void* Message_Font(Message* message);

namespace {
constexpr int kNewLine = '\n';
int LetterWidth(void* font, char letter) { return CallVirtual(font, &FontTable::CharWidth, static_cast<int>(static_cast<unsigned char>(letter))); }
}  // namespace

// An animation for every letter; each line stands in the middle.
void Message_LayOut(Message* message) {
    void* const font = message->style >= 1 && message->style <= 18 ? Message_Font(message) : static_cast<void*>(message);  // the original has no font for other styles
    int length = 0;
    while (message->words[length]) ++length;
    message->letterTime = length + 100;
    float widths[8], widest = 0;
    int lines = 0;
    for (int at = 0, start = 0; at <= length; ++at) {
        if (at != length && message->words[at] != kNewLine) continue;
        MadeText line;
        line.inside[0] = 0;
        line.size = 0;
        line.capacity = 15;
        String_AssignLetters(&line, message->words + start, at - start);
        widths[lines] = static_cast<float>(CallVirtual(font, &FontTable::StringWidth, &line));
        if (widths[lines] > widest) widest = widths[lines];
        ++lines;
        start = at + 1;
    }
    float x = static_cast<float>(-widths[0] * 0.5), y = 0;
    for (int at = 0, line = 0; at < length; ++at) {
        const int kind = message->flyingLetters;
        Pool<Animation>* const animations = message->app->effects->animations;
        Animation* const letter = Effects_AddReanim(animations);
        letter->pool = animations;
        letter->drawOrder = 0;
        Reanim_EnsureLoaded(kind, 0);
        letter->kind = kind;
        Reanim_Initialise(letter, &g_animationData[kind], x, y);
        letter->hanging = true;
        letter->loop = 3;
        letter->loops = 0;
        letter->at = letter->rate >= 0 ? 0.0f : 0.9999999f;
        letter->lastTime = -1;
        Reanim_SetTrackRange(letter, g_partDaveEnters, &letter->firstFrame, &letter->frameCount);
        message->letters[at] = letter->id;
        x = static_cast<float>(LetterWidth(font, message->words[at]) + x);
        if (message->words[at] != kNewLine) continue;
        x = static_cast<float>(-widths[++line] * 0.5);
        y = static_cast<float>(CallVirtual(font, &FontTable::GetLineSpacing) + y);
    }
}
REPLACE_VOID(0x45F410, 4, Message_LayOut, s0)

// The amount, kept in tens, with the sign of the currency.
Text* Text_FormatMoney(Text* result, int tens) {
    {
        MadeText sign;
        Text_Translate(&sign, g_nameCurrency);
        const OwnText signCopy(Letters(&sign));
        MadeText pattern;
        Text_Translate(&pattern, g_nameMoneyPattern);
        const OwnText patternCopy(Letters(&pattern));
        Text_ReplaceName(result, &patternCopy, g_wordCurrency, &signCopy);
    }
    MadeText digits;
    Text_WithThousands(&digits, tens * 10);
    const OwnText digitsCopy(Letters(&digits));
    MadeText whole;
    String_AssignPart(result, Text_ReplaceName(&whole, result, g_wordAmount, &digitsCopy), 0, -1);
    return result;
}
REPLACE(0x45B6F0, 8, Text_FormatMoney, s0, s1)

// Asks and waits for the answer: 1000 the first button, 1001 the second.
int App_AskDialog(App* app, int number, const char* heading, const char* words, const char* yes, const char* no, int buttons) {
    void* const focus = app->windows->focus;
    void* dialog;
    {
        const OwnText first(yes), body(words), head(heading);
        dialog = CallVirtual(app, &ProgramTable::ShowDialogText, number, true, &head, &body, &first, buttons);
    }
    const auto name = [&](ButtonWidget* button, const char* with) {
        if (!button) return;
        MadeText text;
        String_AssignPart(&button->label, Text_Translate(&text, with), 0, -1);
    };
    name(static_cast<BaseDialog*>(dialog)->left, yes);
    name(static_cast<BaseDialog*>(dialog)->right, no);
    GiveFocus(app, dialog);
    const int answer = CallVirtual(dialog, &DialogTable::WaitForResult, true);
    GiveFocus(app, focus);
    return answer;
}
REPLACE(0x455530, 28, App_AskDialog, s0, s1, s2, s3, s4, s5, s6)

// The framework's dialog with the texts looked up by their names.
void* GameApp_ShowDialogText(App* app, int number, bool modal, const Text* heading, const Text* words, const Text* foot, int buttons) {
    MadeText headingFound, wordsFound, footFound;
    Text_Lookup(&headingFound, heading);
    Text_Lookup(&wordsFound, words);
    Text_Lookup(&footFound, foot);
    void* const dialog = App_FrameworkDialog(app, number, modal, &headingFound, &wordsFound, &footFound, buttons);
    Widget*& focus = app->windows->focus;
    if (!focus) focus = static_cast<Widget*>(dialog);
    return dialog;
}
REPLACE(0x4557E0, 24, GameApp_ShowDialogText, ecx, s0, s1, s2, s3, s4, s5)

// A word that does something when it is typed: keeps the last letters and says whether they are the word.
bool Input_TypedMatches(TypedWord* word, char key) {
    String_AppendRepeated(&word->typed, 1, key);
    const std::uint32_t length = word->word.size;
    if (length == 0) return false;
    if (word->typed.size > length) {
        MadeText rest;
        String_AssignPart(&word->typed, String_Part(&rest, &word->typed, 1, static_cast<int>(length)), 0, -1);
    }
    if (String_Compare(&word->typed, 0, static_cast<int>(word->typed.size), Letters(&word->word), static_cast<int>(length)) != 0) return false;
    String_Clear(&word->typed);
    return true;
}
REPLACE(0x52AE10, 8, Input_TypedMatches, s0, s1)
}  // namespace pvzre
