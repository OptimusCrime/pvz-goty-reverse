#pragma once
// The game's library for music (bass.dll) is there for 32 bits only. In 64 bits this stands in for it, for now: every piece loads, plays and ends as asked, without a sound.
#ifndef _M_IX86
#include <windows.h>

namespace own_program {
// For the import table: as Windows' own, but they know the library for music.
HMODULE WINAPI LoadLibraryOrSilentMusic(const char* name);
BOOL WINAPI FreeLibraryOrSilentMusic(HMODULE library);
FARPROC WINAPI FunctionOrSilentMusic(HMODULE library, const char* name);
}  // namespace own_program
#endif
