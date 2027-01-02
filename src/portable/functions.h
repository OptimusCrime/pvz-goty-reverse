#pragma once
// What the game asks of Windows, answered without Windows: with the C++ library and SDL (docs/portable_plan.md).
//
// The game calls Windows only through the original's table of imports (game_data.h, WindowsFunction), which own_program/player_copy.cpp fills by name. In the portable program the names lead
// here. Every argument arrives as wide as an address (CallLibrary, game/tables.h). Our functions name their parameters by what they need of them; from the ninth on, which some systems pass
// closely packed in memory, they have to be Word or a pointer.
#include <cstdint>
#include <span>
#include <string_view>

namespace portable {
using Word = std::intptr_t;

struct Named {
    const char* name;
    void* function;
    template <class Result, class... Places> Named(const char* name, Result (*function)(Places...)) : name(name), function(reinterpret_cast<void*>(function)) {}
};
using Functions = std::span<const Named>;

// Each from the file of that subject.
Functions ClockFunctions();      // time and waiting
Functions FileFunctions();       // files, folders, memory seen through a file
Functions LockFunctions();       // locks, threads, counting
Functions SettingFunctions();    // the registry
Functions SystemFunctions();     // versions, memory blocks, libraries, whatever is only answered
Functions PointerFunctions();    // pictures for the pointer and the window
Functions LetterFunctions();     // the fonts of the system
Functions MessageBoxFunctions();
Functions WindowFunctions();     // windows, messages, the clipboard

// A function of Windows by its name, or null.
void* FunctionNamed(std::string_view name);

#ifndef _WIN32
void KeepCommandLine(int count, char** words);  // what the program was started with; the game asks for it in one piece
#endif

// A library the game loads itself, by its file's name; its handle is only good for FunctionOf. Null: there is none.
void* LibraryNamed(std::string_view file);
void* FunctionOf(void* library, std::string_view name);

// The libraries behind them: drawing, sound, music, folders, the version of a file.
Functions DirectDrawLibrary();
Functions DirectSoundLibrary();
Functions MusicLibrary();
Functions FolderLibrary();
Functions VersionLibrary();
}  // namespace portable
