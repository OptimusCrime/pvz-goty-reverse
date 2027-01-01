#pragma once
// The screens of the game: their tables of functions, made from ours. See own_table.h.
#include "framework/tables/game_tables.h"
#include "framework/tables/own_table.h"
#include "framework/tables/widget_tables.h"

namespace pvzre {
WidgetTable MakeAchievementsTable();
WidgetTable MakeAwardTable();
WidgetTable MakeOverlayTable();
SeedChooserTable MakeSeedChooserTable();
GameDialogTable MakeAlmanacTable();
SliderListenerTable MakeAlmanacScrollTable();
ScrollbarTable MakeAlmanacSliderTable();
ButtonListenerTable MakeAlmanacSliderButtonsTable();
WidgetTable MakeChallengeTable();
ButtonListenerTable MakeChallengeButtonsTable();
WidgetTable MakeCreditsTable();
ButtonListenerTable MakeCreditsButtonsTable();
WidgetTable MakeMenuTable();
ButtonListenerTable MakeMenuButtonsTable();
DialogTable MakeStoreTable();
ButtonListenerTable MakeStoreButtonsTable();
WidgetTable MakeTitleTable();
ButtonListenerTable MakeTitleButtonsTable();
WidgetTable MakeBoardTable();
ButtonListenerTable MakeBoardButtonsTable();
WidgetTable MakeZombatarColoursTable();
ZombatarTable MakeZombatarTable();
ButtonListenerTable MakeZombatarButtonsTable();

inline constexpr TablePlace<WidgetTable, MakeAchievementsTable> kAchievementsTable{0x6EB1D0};
inline constexpr TablePlace<WidgetTable, MakeAwardTable> kAwardTable{0x6EBB20};
inline constexpr TablePlace<WidgetTable, MakeOverlayTable> kOverlayTable{0x6F9850};
inline constexpr TablePlace<SeedChooserTable, MakeSeedChooserTable> kSeedChooserTable{0x6F9180};
inline constexpr TablePlace<GameDialogTable, MakeAlmanacTable> kAlmanacTable{0x6EB4F8};
inline constexpr TablePlace<SliderListenerTable, MakeAlmanacScrollTable> kAlmanacScrollTable{0x6F237C};
inline constexpr TablePlace<ScrollbarTable, MakeAlmanacSliderTable> kAlmanacSliderTable{0x6EE1B0};
inline constexpr TablePlace<ButtonListenerTable, MakeAlmanacSliderButtonsTable> kAlmanacSliderButtonsTable{0x6EE320};
inline constexpr TablePlace<WidgetTable, MakeChallengeTable> kChallengeTable{0x6ED9F0};
inline constexpr TablePlace<ButtonListenerTable, MakeChallengeButtonsTable> kChallengeButtonsTable{0x6EDB08};
inline constexpr TablePlace<WidgetTable, MakeCreditsTable> kCreditsTable{0x6EE068};
inline constexpr TablePlace<ButtonListenerTable, MakeCreditsButtonsTable> kCreditsButtonsTable{0x6EE180};
inline constexpr TablePlace<WidgetTable, MakeMenuTable> kMenuTable{0x6EEC88};
inline constexpr TablePlace<ButtonListenerTable, MakeMenuButtonsTable> kMenuButtonsTable{0x6EEDA0};
inline constexpr TablePlace<DialogTable, MakeStoreTable> kStoreTable{0x6F9700};
inline constexpr TablePlace<ButtonListenerTable, MakeStoreButtonsTable> kStoreButtonsTable{0x6F9830};
inline constexpr TablePlace<WidgetTable, MakeTitleTable> kTitleTable{0x6F99A8};
inline constexpr TablePlace<ButtonListenerTable, MakeTitleButtonsTable> kTitleButtonsTable{0x6F9AC0};
inline constexpr TablePlace<WidgetTable, MakeBoardTable> kBoardTable{0x6ECC60};
inline constexpr TablePlace<ButtonListenerTable, MakeBoardButtonsTable> kBoardButtonsTable{0x6ECD78};
inline constexpr TablePlace<WidgetTable, MakeZombatarColoursTable> kZombatarColoursTable{0x6FA490};
inline constexpr TablePlace<ZombatarTable, MakeZombatarTable> kZombatarTable{0x6FABE0};
inline constexpr TablePlace<ButtonListenerTable, MakeZombatarButtonsTable> kZombatarButtonsTable{0x6FAE40};

void FillScreenTables();  // for the program of its own
}  // namespace pvzre
