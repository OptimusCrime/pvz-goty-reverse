#pragma once
// The game as a program, and its files of players: their tables of functions, made from ours. See own_table.h.
#include "framework/tables/own_table.h"
#include "framework/tables/program_table.h"
#include "framework/tables/widget_tables.h"

namespace pvzre {
AppTable MakeAppTable();
DialogListenerTable MakeAppDialogsTable();
DeletableTable MakeDataReaderTable();
DeletableTable MakeDataWriterTable();
DeletableTable MakePlayerFileTable();
DeletableTable MakePlayerListTable();

inline constexpr TablePlace<AppTable, MakeAppTable> kAppTable{0x6F19E0};
inline constexpr TablePlace<DialogListenerTable, MakeAppDialogsTable> kAppDialogsTable{0x6F1B90};
inline constexpr TablePlace<DeletableTable, MakeDataReaderTable> kDataReaderTable{0x6EE4F4};
inline constexpr TablePlace<DeletableTable, MakeDataWriterTable> kDataWriterTable{0x6EE538};
inline constexpr TablePlace<DeletableTable, MakePlayerFileTable> kPlayerFileTable{0x6EE530};
inline constexpr TablePlace<DeletableTable, MakePlayerListTable> kPlayerListTable{0x6F2E84};

void FillAppTables();  // for the program of its own
}  // namespace pvzre
