#pragma once
// How Windows calls a function and wants to be called: only in 32 bits this is another way than the ordinary one. Elsewhere our own functions stand behind the calls (src/portable/).
#ifdef _WIN32
#define PVZRE_SYSTEM_CALL __stdcall
#else
#define PVZRE_SYSTEM_CALL
#endif
