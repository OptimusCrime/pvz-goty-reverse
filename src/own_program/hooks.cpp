// How recording and playing back step into the program of its own: see pvzre/replay/hook.h and pvzre/step_in.h. New memory comes from library_own.cpp.
#include "pvzre/replay/hook.h"
#include "pvzre/replay/seams.h"

void pvzre::ClearNewMemory() { g_clearsMemory = true; }
