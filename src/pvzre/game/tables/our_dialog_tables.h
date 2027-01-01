#pragma once
// The dialogs of the game and what lies in them: their tables of functions, made from ours. See own_table.h.
#include "framework/tables/game_tables.h"
#include "framework/tables/own_table.h"
#include "framework/tables/widget_tables.h"

namespace pvzre {
StoneButtonTable MakeStoneButtonTable();
ButtonTable MakeGameButtonTable();
ButtonTable MakePictureButtonTable();
EditTable MakeNameFieldTable();
WidgetTable MakeDialogCoverTable();
GameDialogTable MakeBaseDialogTable();
ButtonListenerTable MakeGameDialogButtonsTable();
GameDialogTable MakeCopySeedDialogTable();
GameDialogTable MakeLostDialogTable();
ButtonListenerTable MakeLostDialogButtonsTable();
GameDialogTable MakeNameDialogTable();
EditListenerTable MakeNameDialogEditTable();
DialogTable MakeOptionsDialogTable();
ButtonListenerTable MakeOptionsDialogButtonsTable();
SliderListenerTable MakeOptionsDialogSlidersTable();
CheckboxListenerTable MakeOptionsDialogBoxesTable();
GameDialogTable MakeContinueDialogTable();
ButtonListenerTable MakeContinueDialogButtonsTable();
GameDialogTable MakeTermsDialogTable();
ButtonListenerTable MakeTermsDialogButtonsTable();
CheckboxListenerTable MakeTermsDialogBoxTable();
SliderListenerTable MakeTermsDialogSliderTable();
GameDialogTable MakeUserDialogTable();
ButtonListenerTable MakeUserDialogButtonsTable();
ListListenerTable MakeUserDialogListTable();
EditListenerTable MakeUserDialogEditTable();
GameDialogTable MakeZombatarDialogTable();

inline constexpr TablePlace<StoneButtonTable, MakeStoneButtonTable> kStoneButtonTable{0x6EE668};
inline constexpr TablePlace<ButtonTable, MakeGameButtonTable> kGameButtonTable{0x6EE7A8};
inline constexpr TablePlace<ButtonTable, MakePictureButtonTable> kPictureButtonTable{0x6EE680};
inline constexpr TablePlace<EditTable, MakeNameFieldTable> kNameFieldTable{0x6F1BB0};
inline constexpr TablePlace<WidgetTable, MakeDialogCoverTable> kDialogCoverTable{0x6F1E70};
inline constexpr TablePlace<GameDialogTable, MakeBaseDialogTable> kBaseDialogTable{0x6F1D38};
inline constexpr TablePlace<ButtonListenerTable, MakeGameDialogButtonsTable> kGameDialogButtonsTable{0x6F93D8};
inline constexpr TablePlace<GameDialogTable, MakeCopySeedDialogTable> kCopySeedDialogTable{0x6F92A0};
inline constexpr TablePlace<GameDialogTable, MakeLostDialogTable> kLostDialogTable{0x6F1F88};
inline constexpr TablePlace<ButtonListenerTable, MakeLostDialogButtonsTable> kLostDialogButtonsTable{0x6F20C0};
inline constexpr TablePlace<GameDialogTable, MakeNameDialogTable> kNameDialogTable{0x6F2510};
inline constexpr TablePlace<EditListenerTable, MakeNameDialogEditTable> kNameDialogEditTable{0x6F2648};
inline constexpr TablePlace<DialogTable, MakeOptionsDialogTable> kOptionsDialogTable{0x6F2388};
inline constexpr TablePlace<ButtonListenerTable, MakeOptionsDialogButtonsTable> kOptionsDialogButtonsTable{0x6F24B8};
inline constexpr TablePlace<SliderListenerTable, MakeOptionsDialogSlidersTable> kOptionsDialogSlidersTable{0x6F24D4};
inline constexpr TablePlace<CheckboxListenerTable, MakeOptionsDialogBoxesTable> kOptionsDialogBoxesTable{0x6F24D8};
inline constexpr TablePlace<GameDialogTable, MakeContinueDialogTable> kContinueDialogTable{0x6EDD78};
inline constexpr TablePlace<ButtonListenerTable, MakeContinueDialogButtonsTable> kContinueDialogButtonsTable{0x6EDEB0};
inline constexpr TablePlace<GameDialogTable, MakeTermsDialogTable> kTermsDialogTable{0x6FAE88};
inline constexpr TablePlace<ButtonListenerTable, MakeTermsDialogButtonsTable> kTermsDialogButtonsTable{0x6FAFC0};
inline constexpr TablePlace<CheckboxListenerTable, MakeTermsDialogBoxTable> kTermsDialogBoxTable{0x6FAFDC};
inline constexpr TablePlace<SliderListenerTable, MakeTermsDialogSliderTable> kTermsDialogSliderTable{0x6FAFE0};
inline constexpr TablePlace<GameDialogTable, MakeUserDialogTable> kUserDialogTable{0x6FA120};
inline constexpr TablePlace<ButtonListenerTable, MakeUserDialogButtonsTable> kUserDialogButtonsTable{0x6FA258};
inline constexpr TablePlace<ListListenerTable, MakeUserDialogListTable> kUserDialogListTable{0x6FA274};
inline constexpr TablePlace<EditListenerTable, MakeUserDialogEditTable> kUserDialogEditTable{0x6FA280};
inline constexpr TablePlace<GameDialogTable, MakeZombatarDialogTable> kZombatarDialogTable{0x6FAD08};

void FillDialogTables();  // for the program of its own
}  // namespace pvzre
