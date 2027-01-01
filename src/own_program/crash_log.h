#pragma once
// Where the program of its own failed, if it does: one line in pvz.log. tools/crash.py gives the places their names.

namespace own_program {
using LogLine = void (*)(const char* format, ...);
void LogCrashes(LogLine log);
}  // namespace own_program
