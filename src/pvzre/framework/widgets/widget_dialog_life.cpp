// How a dialog with its buttons is made, and how it goes.
#include "framework/library.h"
#include "framework/widgets/widget_rows.h"

namespace pvzre {
void Widget_Destruct(Widget* widget);
DialogButton* DialogButton_ConstructBase(DialogButton* button, Picture* box, int id, void* listener);
struct Program; struct Text; Text* SexyAppBase_GetString(Program* program, Text* result, const Text* name, const Text* otherwise);
inline Text* Program_TextNamed(App* app, Text* room, const Text* name, const Text* otherwise) { return Same<Text*>(static_cast<Text* (*)(Program*, Text*, const Text*, const Text*)>(pvzre::SexyAppBase_GetString), app, room, name, otherwise); }

namespace {
// Names of the program's texts, and what is written when it has none of that name.
const char *const g_keyYes = reinterpret_cast<const char*>(0x6FBF5C), *const g_keyNo = reinterpret_cast<const char*>(0x6FBF70), *const g_keyOk = reinterpret_cast<const char*>(0x6FBEE4), *const g_keyCancel = reinterpret_cast<const char*>(0x6FBEA4);
const Text &g_usualYes = *reinterpret_cast<const Text*>(0x7AAC3C), &g_usualNo = *reinterpret_cast<const Text*>(0x7AAC04), &g_usualOk = *reinterpret_cast<const Text*>(0x7AABE8), &g_usualCancel = *reinterpret_cast<const Text*>(0x7AAC20);
ColourRGB* const g_dialogColours = reinterpret_cast<ColourRGB*>(0x723A78);
constexpr int kPictureHeight = 0x28 / sizeof(int);
}  // namespace

// The buttons are 1000 and 1001; what is written on them stands in the program's texts, by name.
Dialog* Dialog_Construct(Dialog* dialog, Picture* box, Picture* maybeButtons, int id, bool modal, const Text* header, const Text* lines, const Text* footer, int kind) {
    enum Kind { kYesNo = 1, kOkCancel = 2, kThree = 3, kFooterOnly = 4 };
    constexpr int kFirstButton = 1000, kSecondButton = 1001, kNoResult = 0x7FFFFFFF, kInside = 24, kUsualButtonHeight = 24, kColours = 7;
    Widget_Construct(dialog);
    SetTable(dialog, 0x6FC234);
    SetTable(&dialog->buttonListener, 0x6FC368);
    MakeEmpty(dialog->header);
    MakeEmpty(dialog->footer);
    MakeEmpty(dialog->lines);
    dialog->border = {0, 0, 0, 0};
    dialog->inside = {kInside, kInside, kInside, kInside};
    dialog->id = id;
    dialog->result = kNoResult;
    dialog->box = box;
    dialog->modal = modal;
    dialog->linesAlign = dialog->lineSpacing = 0;
    dialog->belowHeader = 10;
    dialog->besideButtons = 0;
    dialog->betweenButtons = 8;
    dialog->listener = g_program ? reinterpret_cast<char*>(g_program) + 4 : nullptr;  // the part of the program that dialogs tell
    Label_Assign(&dialog->header, header);
    Label_Assign(&dialog->footer, footer);
    dialog->kind = kind;

    const auto button = [=](int number) { return DialogButton_ConstructBase(static_cast<DialogButton*>(Library_New(sizeof(DialogButton))), maybeButtons, number, &dialog->buttonListener); };
    const auto name = [](ButtonWidget* named, const char* key, const Text& otherwise) {
        OwnText label;
        Label_FromLetters(&label, key);
        OwnText text;
        Program_TextNamed(g_program, &text, &label, &otherwise);
        Label_Assign(&named->label, &text);
    };
    if (kind == kYesNo || kind == kOkCancel || kind == kThree) {
        dialog->yes = button(kFirstButton);
        dialog->no = button(kSecondButton);
        if (kind == kYesNo) {
            name(dialog->yes, g_keyYes, g_usualYes);
            name(dialog->no, g_keyNo, g_usualNo);
        } else {
            name(dialog->yes, g_keyOk, g_usualOk);
            name(dialog->no, g_keyCancel, g_usualCancel);
        }
        dialog->third = nullptr;
        if (kind == kThree) {
            dialog->third = button(kSecondButton);  // the same number as the second one
            name(dialog->third, g_keyCancel, g_usualCancel);
        }
    } else {
        dialog->yes = nullptr;
        if (kind == kFooterOnly) {
            dialog->yes = button(kFirstButton);
            Label_Assign(&dialog->yes->label, &dialog->footer);
        } else dialog->unused = 0;
        dialog->no = dialog->third = nullptr;
    }

    Label_Assign(&dialog->lines, lines);
    dialog->buttonHeight = maybeButtons ? reinterpret_cast<const int*>(maybeButtons)[kPictureHeight] : kUsualButtonHeight;
    dialog->partlySeeThrough = dialog->seeThrough = true;
    dialog->headerFont = dialog->linesFont = nullptr;
    dialog->pulled = false;
    dialog->overlayOrder = 1;
    if (!maybeButtons) g_dialogColours[3] = g_dialogColours[4] = {0, 0, 0};  // plain buttons: black letters, from now on for all dialogs
    Widget_SetColorsRGB(dialog, g_dialogColours, kColours);
    return dialog;
}
REPLACE(0x55AC00, 32, Dialog_Construct, ecx, s0, s1, s2, s3, s4, s5, s6, s7)

void Dialog_Destruct(Dialog* dialog) {
    SetTable(dialog, 0x6FC234);
    SetTable(&dialog->buttonListener, 0x6FC368);
    DeleteObject(dialog->yes);
    DeleteObject(dialog->no);
    DeleteObject(dialog->third);
    DeleteObject(dialog->headerFont);
    DeleteObject(dialog->linesFont);
    Label_Free(&dialog->lines);
    Label_Free(&dialog->footer);
    Label_Free(&dialog->header);
    Widget_Destruct(dialog);
}
REPLACE_VOID(0x55B4F0, 0, Dialog_Destruct, ecx)

Dialog* Dialog_Delete(Dialog* dialog, int how) { return Dialog_Destruct(dialog), Gone(dialog, how); }
REPLACE(0x55B4C0, 4, Dialog_Delete, ecx, s0)
}  // namespace pvzre
