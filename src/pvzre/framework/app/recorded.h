// Functions that recording and playing back step in front of (replay/hook.h; HOOKED in tools/settle.py). A plain call by name would pass that step by, so ours
// call them as recorded::SexyAppBase_EraseFile(...): in the original's process by their place there, in the program of its own through step_in.h.
#pragma once
#include "game/records.h"
#include "replace.h"
#include "step_in.h"

namespace pvzre {
struct Program;
bool SexyAppBase_EraseFile(Program* program, const Text* path);
bool SexyAppBase_WriteBytesToFile(Program* program, const Text* path, const void* data, int size);
bool SexyAppBase_ReadDemoBuffer(Program* program, Text* error);
bool SexyAppBase_PrepareDemoCommand(Program* program, bool needed);
void SexyAppBase_ProcessDemo(Program* program);
void AppData_SetFolder(const Text* folder);

namespace recorded {
#ifndef PVZRE_OWN_PROGRAM
ORIGINAL(0x5D3FC0, bool, SexyAppBase_EraseFile, (Program* program, const Text* path), STACK(1) REG(ecx, 0))
ORIGINAL(0x5D3390, bool, SexyAppBase_WriteBytesToFile, (Program* program, const Text* path, const void* data, int size), STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x5CD540, bool, SexyAppBase_ReadDemoBuffer, (Program* program, Text* error), STACK(1) REG(ecx, 0))
ORIGINAL(0x5D89A0, bool, SexyAppBase_PrepareDemoCommand, (Program* program, bool needed), STACK(1) REG(ecx, 0))
ORIGINAL(0x5D8AA0, void, SexyAppBase_ProcessDemo, (Program* program), REG(ecx, 0))
ORIGINAL(0x6054C0, void, AppData_SetFolder, (const Text* folder), STACK(0))
#else
inline bool SexyAppBase_EraseFile(Program* program, const Text* path) { return g_inFront<&pvzre::SexyAppBase_EraseFile>(program, path); }
inline bool SexyAppBase_WriteBytesToFile(Program* program, const Text* path, const void* data, int size) { return g_inFront<&pvzre::SexyAppBase_WriteBytesToFile>(program, path, data, size); }
inline bool SexyAppBase_ReadDemoBuffer(Program* program, Text* error) { return g_inFront<&pvzre::SexyAppBase_ReadDemoBuffer>(program, error); }
inline bool SexyAppBase_PrepareDemoCommand(Program* program, bool needed) { return g_inFront<&pvzre::SexyAppBase_PrepareDemoCommand>(program, needed); }
inline void SexyAppBase_ProcessDemo(Program* program) { g_inFront<&pvzre::SexyAppBase_ProcessDemo>(program); }
inline void AppData_SetFolder(const Text* folder) { g_inFront<&pvzre::AppData_SetFolder>(folder); }
#endif
}  // namespace recorded

inline bool App_EraseFile(App* app, const Text* name) { return recorded::SexyAppBase_EraseFile(reinterpret_cast<Program*>(app), name); }
inline bool App_WriteBytes(App* app, const Text* name, const void* bytes, int size) { return recorded::SexyAppBase_WriteBytesToFile(reinterpret_cast<Program*>(app), name, bytes, size); }
}  // namespace pvzre
