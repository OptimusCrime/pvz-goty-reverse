// What a key does in the field to write in: letters, deleting, moving, the clipboard, one step back (re/framework_input.md).
#include "framework/widgets/widget_rows.h"

namespace pvzre {
void EditWidget_EnforceMaxPixels(Edit* edit);
Text* String_CopyForPath(Text* result, const Text* text);
struct Program; struct Text; void SexyAppBase_CopyToClipboard(Program* program, const Text* text);
inline void Program_CopyToClipboard(App* app, const Text* text) { return Same<void>(static_cast<void (*)(Program*, const Text*)>(pvzre::SexyAppBase_CopyToClipboard), app, text); }
struct Program; struct Text; Text* SexyAppBase_GetClipboard(Program* program, Text* result);
inline Text* Program_GetClipboard(App* app, Text* room) { return Same<Text*>(static_cast<Text* (*)(Program*, Text*)>(pvzre::SexyAppBase_GetClipboard), app, room); }

namespace {
constexpr int kNothingMarked = -1, kToTheEnd = -1;
constexpr char kCopy = 3, kPaste = 0x16, kCut = 0x18, kStepBack = 0x1A;  // with the control key
enum Key : int { kBackspace = 8, kEnter = 0xD, kEnd = 0x23, kHome = 0x24, kLeft = 0x25, kRight = 0x27, kDeleteKey = 0x2E };
namespace asks { constexpr int Entered = 0, AllowsLetter = 8, AllowsText = 0xC; }
constexpr int kLetterWidth = 0x20;       // of the font
constexpr int kAllLetters = 0xF5;        // a switch of the program: letters above 0x7F, too

bool IsMarked(const Edit& edit) { return edit.otherEnd != kNothingMarked && edit.otherEnd != edit.caret; }
bool WordAt(Edit* edit, int at) { return CallVirtual<bool>(edit, slot::EditIsPartOfWord, static_cast<int>(static_cast<unsigned char>(LettersOf(edit->text)[at]))); }
bool AllowsLetter(Edit* edit, char letter) { return CallVirtual<bool>(edit->listener, asks::AllowsLetter, edit->id, static_cast<int>(static_cast<unsigned char>(letter))); }

void Replace(Edit* edit, int from, int to, const Text* by) {  // the letters from .. to - 1; by: null for nothing
    const OwnText tail(&edit->text, to, kToTheEnd), head(&edit->text, 0, from);
    OwnText whole;
    if (by) {
        OwnText start;
        Label_Join(&start, &head, by);
        Label_Join(&whole, &start, &tail);
        Label_Assign(&edit->text, &whole);
    } else {
        Label_Join(&whole, &head, &tail);
        Label_Assign(&edit->text, &whole);
    }
}
void ReplaceMarked(Edit* edit, const Text* by) {
    Replace(edit, std::min(edit->caret, edit->otherEnd), std::max(edit->caret, edit->otherEnd), by);
    edit->caret = std::min(edit->caret, edit->otherEnd);
    edit->otherEnd = kNothingMarked;
}
void CopyMarked(Edit* edit, const Text* seen) {
    const int from = std::min(edit->caret, edit->otherEnd), to = std::max(edit->caret, edit->otherEnd);
    const OwnText part(seen, from, to);  // the original's mistake: as many letters as lie before the end of the marked part, so mostly more than are marked
    OwnText letters;
    String_CopyForPath(&letters, &part);
    Program_CopyToClipboard(edit->manager->app, &letters);
}
bool Paste(Edit* edit) {  // only the first line, without the letters that are not allowed
    OwnText lines;
    {
        OwnText raw;
        Program_GetClipboard(edit->manager->app, &raw);
        String_CopyForPath(&lines, &raw);
    }
    if (lines.size == 0) return false;
    OwnText line;
    for (std::uint32_t i = 0; i < lines.size; ++i) {
        const char letter = LettersOf(lines)[i];
        if (letter == '\r' || letter == '\n') break;
        if (CallVirtual<int>(edit->font, kLetterWidth, static_cast<int>(static_cast<unsigned char>(letter))) && AllowsLetter(edit, letter)) Label_AddLetter(&line, letter);
    }
    if (edit->otherEnd == kNothingMarked) Replace(edit, edit->caret, edit->caret, &line);
    else ReplaceMarked(edit, &line);
    edit->caret += LengthOf(line);
    return true;
}
void StepBack(EditWhole* edit) {  // and forward again the next time
    edit->lastEdit = -1;
    const OwnText text(&edit->text);
    const int caret = edit->caret, otherEnd = edit->otherEnd;
    Label_Assign(&edit->text, &edit->textBefore);
    edit->caret = edit->caretBefore;
    edit->otherEnd = edit->otherEndBefore;
    Label_Assign(&edit->textBefore, &text);
    edit->caretBefore = caret;
    edit->otherEndBefore = otherEnd;
}
void MoveLeft(Edit* edit, bool wordwise, bool marks) {
    if (wordwise) {
        while (edit->caret > 0 && !WordAt(edit, edit->caret - 1)) --edit->caret;
        while (edit->caret > 0 && WordAt(edit, edit->caret - 1)) --edit->caret;
    } else if (marks || edit->otherEnd == kNothingMarked) --edit->caret;
    else edit->caret = std::min(edit->caret, edit->otherEnd);
}
void MoveRight(Edit* edit, bool wordwise, bool marks) {
    if (wordwise) {
        while (edit->caret < LengthOf(edit->text) - 1 && WordAt(edit, edit->caret + 1)) ++edit->caret;
        while (edit->caret < LengthOf(edit->text) - 1 && !WordAt(edit, edit->caret + 1)) ++edit->caret;
    }
    if (marks || edit->otherEnd == kNothingMarked) ++edit->caret;
    else edit->caret = std::max(edit->caret, edit->otherEnd);
}
// The next three say whether this is a new step: letter after letter in one place is a single one.
bool DeleteBefore(EditWhole* edit) {
    if (edit->text.size == 0) return false;
    if (IsMarked(*edit)) return ReplaceMarked(edit, nullptr), true;
    if (edit->caret > 0) Replace(edit, edit->caret - 1, edit->caret, nullptr);
    else Label_Assign(&edit->text, &static_cast<const Text&>(OwnText(&edit->text, edit->caret, kToTheEnd)));
    --edit->caret;
    edit->otherEnd = kNothingMarked;
    const bool newStep = edit->caret != edit->lastEdit;
    edit->lastEdit = edit->caret - 1;
    return newStep;
}
bool DeleteBehind(EditWhole* edit) {
    if (edit->text.size == 0) return false;
    if (IsMarked(*edit)) return ReplaceMarked(edit, nullptr), true;
    if (edit->caret < LengthOf(edit->text)) Replace(edit, edit->caret, edit->caret + 1, nullptr);
    const bool newStep = edit->caret != edit->lastEdit;
    edit->lastEdit = edit->caret;
    return newStep;
}
bool Write(EditWhole* edit, const Text* letter) {
    bool newStep = true;
    if (IsMarked(*edit)) ReplaceMarked(edit, letter);
    else {
        Replace(edit, edit->caret, edit->caret, letter);
        newStep = edit->caret != edit->lastEdit + 1;
        edit->lastEdit = edit->caret;
        edit->otherEnd = kNothingMarked;
    }
    ++edit->caret;
    CallVirtual<void>(edit, slot::EditShowCaret, 0);
    return newStep;
}
bool CanBeWritten(Edit* edit, const Text* text, char letter) {
    const auto code = static_cast<std::uint32_t>(static_cast<int>(letter)), last = reinterpret_cast<const bool*>(g_program)[kAllLetters] ? 0xFFu : 0x7Fu;
    return code >= ' ' && code <= last && TextWidth(edit->font, text) > 0 && AllowsLetter(edit, letter);
}
}  // namespace

void EditWidget_ProcessKey(Edit* field, int key, char letter) {
    auto* edit = static_cast<EditWhole*>(field);
    const bool shift = edit->manager->keys[kKeyShift], control = edit->manager->keys[kKeyControl];
    if (key == kKeyShift || key == kKeyControl) return;
    bool newStep = false, unmarks = !shift;
    if (shift && edit->otherEnd == kNothingMarked) edit->otherEnd = edit->caret;
    const OwnText text(&edit->text);
    const int caret = edit->caret, otherEnd = edit->otherEnd;

    if (letter == kCopy || letter == kCut) {
        if (IsMarked(*edit)) {
            CopyMarked(edit, EditWidget_GetDisplayString(edit));
            if (letter == kCopy) unmarks = false;
            else ReplaceMarked(edit, nullptr), newStep = true;
        }
    } else if (letter == kPaste) newStep = Paste(edit);
    else if (letter == kStepBack) StepBack(edit), unmarks = false;
    else if (key == kLeft) MoveLeft(edit, control, shift);
    else if (key == kRight) MoveRight(edit, control, shift);
    else if (key == kBackspace) newStep = DeleteBefore(edit);
    else if (key == kDeleteKey) newStep = DeleteBehind(edit);
    else if (key == kHome) edit->caret = 0;
    else if (key == kEnd) edit->caret = LengthOf(edit->text);
    else if (key == kEnter) CallVirtual<void>(edit->listener, asks::Entered, edit->id, &edit->text);
    else {
        OwnText written;
        Label_Repeat(&written, 1, static_cast<unsigned char>(letter));
        if (CanBeWritten(edit, &written, letter)) newStep = Write(edit, &written);
        else unmarks = false;
    }

    if (edit->mostLetters != -1 && LengthOf(edit->text) > edit->mostLetters) Label_Assign(&edit->text, &static_cast<const Text&>(OwnText(&edit->text, 0, edit->mostLetters)));
    EditWidget_EnforceMaxPixels(edit);
    edit->caret = edit->caret < 0 ? 0 : std::min(edit->caret, LengthOf(edit->text));
    if (caret != edit->caret) {
        edit->blink = 0;
        edit->caretSeen = true;
    }
    CallVirtual<void>(edit, slot::EditShowCaret, 1);
    if (unmarks || edit->otherEnd == edit->caret) edit->otherEnd = kNothingMarked;
    if (!CallVirtual<bool>(edit->listener, asks::AllowsText, edit->id, &edit->text)) {
        Label_Assign(&edit->text, &text);
        edit->caret = caret;
        edit->otherEnd = otherEnd;
    } else if (newStep) {
        Label_Assign(&edit->textBefore, &text);
        edit->caretBefore = caret;
        edit->otherEndBefore = otherEnd;
    }
    Tell(edit, slot::Mark);
}
REPLACE_VOID(0x557110, 8, EditWidget_ProcessKey, ecx, s0, s1)
}  // namespace pvzre
