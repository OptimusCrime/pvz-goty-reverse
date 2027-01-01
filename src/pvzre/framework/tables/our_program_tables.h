#pragma once
// The program, without the game: their tables of functions, made from ours. See own_table.h.
#include "framework/tables/own_table.h"
#include "framework/tables/program_table.h"
#include "framework/tables/widget_tables.h"

namespace pvzre {
ProgramTable MakeProgramTable();
DialogListenerTable MakeProgramDialogsTable();
OwnProgramTable MakeOwnProgramTable();
DialogListenerTable MakeOwnProgramDialogsTable();

inline constexpr TablePlace<ProgramTable, MakeProgramTable> kProgramTable{0x6FF074};
inline constexpr TablePlace<DialogListenerTable, MakeProgramDialogsTable> kProgramDialogsTable{0x6FF204};
inline constexpr TablePlace<OwnProgramTable, MakeOwnProgramTable> kOwnProgramTable{0x70346C};
inline constexpr TablePlace<DialogListenerTable, MakeOwnProgramDialogsTable> kOwnProgramDialogsTable{0x703618};

void FillProgramTables();  // for the program of its own
}  // namespace pvzre
