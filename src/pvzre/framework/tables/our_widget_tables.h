#pragma once
// Widgets and who hears from them: their tables of functions, made from ours. See own_table.h.
#include "framework/tables/own_table.h"
#include "framework/tables/widget_tables.h"

namespace pvzre {
ContainerTable MakeContainerTable();
ContainerTable MakeWidgetManagerTable();
WidgetTable MakeWidgetTable();
ButtonListenerTable MakeButtonListenerTable();
ScrollListenerTable MakeScrollListenerTable();
DialogTable MakeDialogTable();
ButtonListenerTable MakeDialogButtonsTable();
ButtonTable MakeButtonTable();
ButtonTable MakeDialogButtonTable();
ButtonTable MakeHyperlinkTable();
ButtonTable MakeScrollbuttonTable();
ScrollbarTable MakeScrollbarTable();
ButtonListenerTable MakeScrollbarButtonsTable();
SliderTable MakeSliderTable();
ListTable MakeListTable();
ScrollListenerTable MakeListScrollTable();
EditTable MakeEditTable();
CheckboxTable MakeCheckboxTable();

inline constexpr TablePlace<ContainerTable, MakeContainerTable> kContainerTable{0x6FC194};
inline constexpr TablePlace<ContainerTable, MakeWidgetManagerTable> kWidgetManagerTable{0x6FC114};
inline constexpr TablePlace<WidgetTable, MakeWidgetTable> kWidgetTable{0x6FBFF4};
inline constexpr TablePlace<ButtonListenerTable, MakeButtonListenerTable> kButtonListenerTable{0x6FC210};
inline constexpr TablePlace<ScrollListenerTable, MakeScrollListenerTable> kScrollListenerTable{0x6FC5DC};
inline constexpr TablePlace<DialogTable, MakeDialogTable> kDialogTable{0x6FC234};
inline constexpr TablePlace<ButtonListenerTable, MakeDialogButtonsTable> kDialogButtonsTable{0x6FC368};
inline constexpr TablePlace<ButtonTable, MakeButtonTable> kButtonTable{0x6FC38C};
inline constexpr TablePlace<ButtonTable, MakeDialogButtonTable> kDialogButtonTable{0x6FC4B4};
inline constexpr TablePlace<ButtonTable, MakeHyperlinkTable> kHyperlinkTable{0x6FCB2C};
inline constexpr TablePlace<ButtonTable, MakeScrollbuttonTable> kScrollbuttonTable{0x6FC77C};
inline constexpr TablePlace<ScrollbarTable, MakeScrollbarTable> kScrollbarTable{0x6FC5E4};
inline constexpr TablePlace<ButtonListenerTable, MakeScrollbarButtonsTable> kScrollbarButtonsTable{0x6FC758};
inline constexpr TablePlace<SliderTable, MakeSliderTable> kSliderTable{0x6FC8A4};
inline constexpr TablePlace<ListTable, MakeListTable> kListTable{0x6FC9CC};
inline constexpr TablePlace<ScrollListenerTable, MakeListScrollTable> kListScrollTable{0x6FCB20};
inline constexpr TablePlace<EditTable, MakeEditTable> kEditTable{0x6FCC54};
inline constexpr TablePlace<CheckboxTable, MakeCheckboxTable> kCheckboxTable{0x6FCD8C};

void FillWidgetTables();  // for the program of its own
}  // namespace pvzre
