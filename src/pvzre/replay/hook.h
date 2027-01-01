#pragma once
// How recording and playing back step in. Each of the two programs has its own way: dllmain.cpp with Detours, own_program/hooks.cpp through the jumps that lead to our functions.
// Some hooks sit on functions that are ours, and two attachments to one place in one go do not add up: one is lost in silence.
// So a hook goes through here: where the function is ours, the hook takes its place at the front and calls ours behind it.
namespace pvzre {
void Hook(void** original, void* hook);  // *original: where the function is; afterwards what the hook calls to go on
// The game does not clear the memory of its records (a level for one), so what it does can depend on what lay there before. Recording and playing back both get it cleared.
void ClearNewMemory();
}
