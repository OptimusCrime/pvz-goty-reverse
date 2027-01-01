#pragma once
// What we do not rewrite: adverts, the test login, the licence client and the report about the computer. In pvzre.dll the original's own do it.
// The program of its own (docs/own_program.md) has none of them: left_out_own.cpp. Whether somebody owns the game it asks Steam, before anything else (src/own_program/steam.h).
#include "framework/app/program_shared.h"
#include "replace.h"

#ifdef PVZRE_OWN_PROGRAM
#pragma push_macro("ORIGINAL")
#undef ORIGINAL
#define ORIGINAL(address, result, name, parameters, places) result name parameters;
#endif

namespace pvzre {
ORIGINAL(0x5FDA20, void*, Internet_Construct, (void* internet), REG(ecx, 0))
ORIGINAL(0x5FDC20, void, Internet_LoadAdverts, (void* internet), REG(ecx, 0))
ORIGINAL(0x5FF3E0, void, Internet_UpdateAdverts, (void* internet), REG(ecx, 0))
ORIGINAL(0x607E40, void*, TestLogin_Construct, (void* room, Program* program), STACK(1) REG(ecx, 0))
ORIGINAL(0x5CEF00, void, DumpProgramInfo, (Program* program), REG(ecx, 0))

// The licence client, not looked at
ORIGINAL(0x638460, void, Licence_Keep, (Program* program, Text name, Text code, int timesPlayed, int timesStarted), STACK(16) STACK(15) STACK(14) STACK(13) STACK(12) STACK(11) STACK(10) STACK(9) STACK(8) STACK(7) STACK(6) STACK(5) STACK(4) STACK(3) STACK(2) STACK(1) REG(ecx, 0))
}  // namespace pvzre

#ifdef PVZRE_OWN_PROGRAM
#pragma pop_macro("ORIGINAL")
#endif
