#pragma once
// How recording and playing back step in front of a function. They name its place in the original and ours of the same meaning:
//
//   using Update = Step<0x4577A0, App_UpdateFrame>;
//   Update::In(TracedUpdate);          from now on TracedUpdate(app) is called instead
//   Update::GoOn(app);                 what it calls to go on
//
// In the program of its own that is a pointer which all callers go through (step_in.h). In the original's process Detours does it (dllmain.cpp). Some steps sit on functions that are ours,
// and two attachments to one place in one go do not add up, one is lost in silence; so there a step goes through Hook: where the function is ours, the step takes its place at the front and
// calls ours behind it.
#include <cstdint>
#ifndef PVZRE_OWN_PROGRAM
#include <intrin.h>
#endif
#include "step_in.h"

namespace pvzre {
#ifdef PVZRE_OWN_PROGRAM
template <std::uint32_t place, auto ours> struct Step;
template <std::uint32_t place, class Result, class... Places, Result (*ours)(Places...)> struct Step<place, ours> {
    static constexpr const void* caller = nullptr;
    static void In(Result (*step)(Places...)) { g_inFront<ours> = step; }
    static Result GoOn(Places... arguments) { return ours(arguments...); }
};
template <std::uint32_t place, auto ours> using FreeStep = Step<place, ours>;
#else
void Hook(void** original, void* hook);  // *original: where the function is; afterwards what the hook calls to go on

// The original's function takes its object in ecx; __fastcall with an unused second argument does the same.
template <std::uint32_t place, auto ours> struct Step;
template <std::uint32_t place, class Result, class Self, class... Places, Result (*ours)(Self, Places...)> struct Step<place, ours> {
    using Original = Result(__thiscall*)(Self, Places...);
    static inline Original goOn = reinterpret_cast<Original>(place);
    static inline Result (*step)(Self, Places...) = nullptr;
    static inline const void* caller = nullptr;  // who has asked last
    static Result __fastcall Entry(Self self, void*, Places... arguments) {
        caller = _ReturnAddress();
        return step(self, arguments...);
    }
    static void In(Result (*ourStep)(Self, Places...)) {
        step = ourStep;
        Hook(reinterpret_cast<void**>(&goOn), reinterpret_cast<void*>(Entry));
    }
    static Result GoOn(Self self, Places... arguments) { return goOn(self, arguments...); }
};
// The same for a function without an object.
template <std::uint32_t place, auto ours> struct FreeStep;
template <std::uint32_t place, class Result, class... Places, Result (*ours)(Places...)> struct FreeStep<place, ours> {
    static inline Result(__cdecl* goOn)(Places...) = reinterpret_cast<Result(__cdecl*)(Places...)>(place);
    static void In(Result (*step)(Places...)) { Hook(reinterpret_cast<void**>(&goOn), reinterpret_cast<void*>(step)); }
    static Result GoOn(Places... arguments) { return goOn(arguments...); }
};
#endif
// The game does not clear the memory of its records (a level for one), so what it does can depend on what lay there before. Recording and playing back both get it cleared.
void ClearNewMemory();
}  // namespace pvzre
