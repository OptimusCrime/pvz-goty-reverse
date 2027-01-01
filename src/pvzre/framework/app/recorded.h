// Functions that recording and playing back step in front of (replay/hook.h; HOOKED in tools/settle.py). A call by name would pass that step by, so ours
// call them by their place in the original: recorded::SexyAppBase_EraseFile(...). Other systems have no such places; there the name is all there is, and nothing is recorded yet.
#pragma once
#include "game/records.h"
#include "replace.h"

namespace pvzre {
struct Program;
bool SexyAppBase_EraseFile(Program* program, const Text* path);
bool SexyAppBase_WriteBytesToFile(Program* program, const Text* path, const void* data, int size);
bool SexyAppBase_ReadDemoBuffer(Program* program, Text* error);
bool SexyAppBase_PrepareDemoCommand(Program* program, bool needed);
void SexyAppBase_ProcessDemo(Program* program);
void AppData_SetFolder(const Text* folder);

namespace recorded {
#ifdef _M_IX86
ORIGINAL(0x5D3FC0, bool, SexyAppBase_EraseFile, (Program* program, const Text* path), STACK(1) REG(ecx, 0))
ORIGINAL(0x5D3390, bool, SexyAppBase_WriteBytesToFile, (Program* program, const Text* path, const void* data, int size), STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x5CD540, bool, SexyAppBase_ReadDemoBuffer, (Program* program, Text* error), STACK(1) REG(ecx, 0))
ORIGINAL(0x5D89A0, bool, SexyAppBase_PrepareDemoCommand, (Program* program, bool needed), STACK(1) REG(ecx, 0))
ORIGINAL(0x5D8AA0, void, SexyAppBase_ProcessDemo, (Program* program), REG(ecx, 0))
ORIGINAL(0x6054C0, void, AppData_SetFolder, (const Text* folder), STACK(0))
#else
using pvzre::SexyAppBase_EraseFile, pvzre::SexyAppBase_WriteBytesToFile, pvzre::SexyAppBase_ReadDemoBuffer;
using pvzre::SexyAppBase_PrepareDemoCommand, pvzre::SexyAppBase_ProcessDemo, pvzre::AppData_SetFolder;
#endif
}  // namespace recorded

inline bool App_EraseFile(App* app, const Text* name) { return recorded::SexyAppBase_EraseFile(reinterpret_cast<Program*>(app), name); }
inline bool App_WriteBytes(App* app, const Text* name, const void* bytes, int size) { return recorded::SexyAppBase_WriteBytesToFile(reinterpret_cast<Program*>(app), name, bytes, size); }
}  // namespace pvzre
