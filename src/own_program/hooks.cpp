// How recording and playing back step into the program of its own (pvzre/replay/hook.h): the jump at the original's address leads to the hook instead of to our function.
// Calls that must pass a hook go over that address in our sources, too; tools/settle.py watches over it.
#include <windows.h>
#include <cstdint>
#include "own_program/player_copy.h"
#include "pvzre/replay/hook.h"
#include "pvzre/replay/seams.h"

void pvzre::Hook(void** original, void* hook) {
    void* const before = own_program::LeadElsewhere(reinterpret_cast<std::uint32_t>(*original), hook);
    if (!before) {
        OutputDebugStringA("a hook stands at a place without a function of ours");
        TerminateProcess(GetCurrentProcess(), 1);
    }
    *original = before;
}
void pvzre::ClearNewMemory() { g_clearsMemory = true; }
