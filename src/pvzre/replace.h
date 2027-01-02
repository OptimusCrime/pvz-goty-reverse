#pragma once
// Our functions in place of the original's.
//
// The original was compiled with optimisation over all files, so a function takes its arguments wherever the compiler liked: in any register
// or on the stack, and its callers may count on every register it happens to leave alone. So each of our functions is ordinary C++ with
// ordinary arguments, and REPLACE makes the bridge: it saves all registers, hands the arguments over and puts back everything but eax.
//
//   REPLACE(0x410280, 0, Board_IsWater, eax, ecx, edx)     address, bytes the function takes off the stack, ours, where its arguments are
//
// REPLACE_VOID is the same for functions without a result in eax (void, float, double): eax, too, stays as it was.
// Places: eax ebx ecx edx esi edi ebp, and s0 to s12 for the stack in the original's order. A result is in eax or, for float and double, on the x87 stack.
// The table is plain data, so that tools/emutest.py can read it without starting the DLL. tools/emutest.py also reads these lines and
// the function's declaration above them to make up arguments.
#include <cstdint>
#include <type_traits>
#include "game_text.h"
#include "system_call.h"

namespace pvzre {
struct Replacement { std::uint32_t address; const char* name; void (*entry)(); };
// Calls a function of ours that is written with another view of the same records: two files that name only the fields they use.
template <class Result, class Theirs, class... Places, class... Arguments> Result Same(Theirs (*function)(Places...), Arguments... arguments) {
    static_assert(((sizeof(Places) == sizeof(Arguments) && std::is_floating_point_v<Places> == std::is_floating_point_v<Arguments>) && ...));  // a float passed as a whole number would be converted
    if constexpr (std::is_void_v<Result>) function((Places)(arguments)...);
    else return (Result)(function((Places)(arguments)...));
}
}
// The address of a function of ours that others call: its place in the original, which leads to ours; in the program of its own the function itself.
// CALLBACK_OF is the same for a function that Windows calls, which wants its arguments and its answer in its own way.
#ifdef PVZRE_OWN_PROGRAM
namespace pvzre {
template <auto ours> struct ForWindows;
template <class... Places, int (*ours)(Places...)> struct ForWindows<ours> {
    static std::intptr_t PVZRE_SYSTEM_CALL Call(Places... arguments) { return ours(arguments...); }
};
}
#define PLACE_OF(address, ours) reinterpret_cast<std::uintptr_t>(&ours)
#define CALLBACK_OF(address, ours) reinterpret_cast<std::uintptr_t>(&pvzre::ForWindows<&ours>::Call)
#else
#define PLACE_OF(address, ours) std::uintptr_t{address}
#define CALLBACK_OF(address, ours) std::uintptr_t{address}
#endif
#ifndef _M_IX86  // the standalone program on other systems: the functions alone, no bridges
#define REPLACE(...)
#define REPLACE_VOID(...)
#define REPLACE_OWN(...)
#define REPLACE_OWN_ANSWER(...)
#else
#pragma section(".repl$a", read)
#pragma section(".repl$m", read)
#pragma section(".repl$z", read)

// where pushad and the call leave them, seen from ebp
#define AT_edi 0
#define AT_esi 4
#define AT_ebp 8
#define AT_ebx 16
#define AT_edx 20
#define AT_ecx 24
#define AT_eax 28
#define AT_s0 36
#define AT_s1 40
#define AT_s2 44
#define AT_s3 48
#define AT_s4 52
#define AT_s5 56
#define AT_s6 60
#define AT_s7 64
#define AT_s8 68
#define AT_s9 72
#define AT_s10 76
#define AT_s11 80
#define AT_s12 84
#define PV_1(a) __asm push dword ptr [ebp + AT_##a]
#define PV_2(a, b) PV_1(b) PV_1(a)
#define PV_3(a, b, c) PV_1(c) PV_2(a, b)
#define PV_4(a, b, c, d) PV_1(d) PV_3(a, b, c)
#define PV_5(a, b, c, d, e) PV_1(e) PV_4(a, b, c, d)
#define PV_6(a, b, c, d, e, f) PV_1(f) PV_5(a, b, c, d, e)
#define PV_7(a, b, c, d, e, f, g) PV_1(g) PV_6(a, b, c, d, e, f)
#define PV_8(a, b, c, d, e, f, g, h) PV_1(h) PV_7(a, b, c, d, e, f, g)
#define PV_9(a, b, c, d, e, f, g, h, i) PV_1(i) PV_8(a, b, c, d, e, f, g, h)
#define PV_10(a, b, c, d, e, f, g, h, i, j) PV_1(j) PV_9(a, b, c, d, e, f, g, h, i)
#define PV_11(a, b, c, d, e, f, g, h, i, j, k) PV_1(k) PV_10(a, b, c, d, e, f, g, h, i, j)
#define PV_12(a, b, c, d, e, f, g, h, i, j, k, l) PV_1(l) PV_11(a, b, c, d, e, f, g, h, i, j, k)
#define PV_13(a, b, c, d, e, f, g, h, i, j, k, l, m) PV_1(m) PV_12(a, b, c, d, e, f, g, h, i, j, k, l)
#define PV_14(a, b, c, d, e, f, g, h, i, j, k, l, m, o) PV_1(o) PV_13(a, b, c, d, e, f, g, h, i, j, k, l, m)
#define PV_PICK(a, b, c, d, e, f, g, h, i, j, k, l, m, o, n, ...) n
#define PV_EXPAND(x) x
#define PV_PUSH(...) PV_EXPAND(PV_EXPAND(PV_PICK(__VA_ARGS__, PV_14, PV_13, PV_12, PV_11, PV_10, PV_9, PV_8, PV_7, PV_6, PV_5, PV_4, PV_3, PV_2, PV_1))(__VA_ARGS__))
#define PV_KEEP_EAX() __asm mov dword ptr [ebp + AT_eax], eax
#define PV_KEEP_NOTHING()
#define REPLACE(address, pops, ours, ...) PV_BRIDGE(address, pops, ours, PV_KEEP_EAX, __VA_ARGS__)
#define REPLACE_VOID(address, pops, ours, ...) PV_BRIDGE(address, pops, ours, PV_KEEP_NOTHING, __VA_ARGS__)
// Only in the program of its own: a place of the original that leads to something else there. Without a result, and nothing taken off the stack.
#define REPLACE_OWN(address, ours, ...) PV_BRIDGE(address, 0, ours, PV_KEEP_NOTHING, __VA_ARGS__)
// The same with a result and arguments on the stack.
#define REPLACE_OWN_ANSWER(address, pops, ours, ...) PV_BRIDGE(address, pops, ours, PV_KEEP_EAX, __VA_ARGS__)
#define PV_BRIDGE(address, pops, ours, result, ...)                                                                   \
    __declspec(naked) void ours##_entry() {                                                                           \
        __asm pushad __asm mov ebp, esp PV_PUSH(__VA_ARGS__) __asm call ours __asm mov esp, ebp                       \
        result() __asm popad __asm ret pops }                                          \
    extern const Replacement ours##_row;                                                                              \
    __declspec(allocate(".repl$m")) const Replacement ours##_row{address, #ours, &ours##_entry};

// The original's functions, called by ours. (Where we have replaced one, the call still goes to the original's address: in the game Detours leads it to ours.)
//
//   ORIGINAL(0x461910, void, Music_Choose, (Music* music), REG(eax, 0))
//
// REG(register, n) and STACK(n) say where argument n goes; stack arguments last one first, before the registers.
#define REG(r, n) __asm mov r, dword ptr [ebp + 8 + 4 * n]
#define STACK(n) __asm push dword ptr [ebp + 8 + 4 * n]
#define ORIGINAL(address, result, name, parameters, places)                                                           \
    inline constexpr std::uint32_t name##_at_##address = address;                                                               \
    __pragma(warning(suppress : 4100)) __declspec(naked) inline result __cdecl name parameters {                                                         \
        __asm push ebp __asm mov ebp, esp __asm push ebx __asm push esi __asm push edi places                         \
        __asm call dword ptr [name##_at_##address] __asm lea esp, [ebp - 12] __asm pop edi __asm pop esi __asm pop ebx __asm pop ebp __asm ret }
// While the introduction, lessons and shop are written beside other work: declared in the build that has them, the original's elsewhere.
#ifdef PVZRE_HAS_INTRO
#define ORIGINAL_BESIDE(address, result, name, parameters, places) result name parameters;
#else
#define ORIGINAL_BESIDE ORIGINAL
#endif  // PVZRE_HAS_INTRO
#endif  // _M_IX86
