#pragma once
// Functions that recording and playing back step in front of (replay/hook.h), in the program of its own: who calls one goes through a pointer, which leads to the function itself or to who has stepped in.
// In the original's process Detours does the same at the function's address.
namespace pvzre {
template <auto ours> inline auto g_inFront = ours;
template <auto ours> struct ThroughFront;
template <class Result, class... Places, Result (*ours)(Places...)> struct ThroughFront<ours> {
    static Result Call(Places... arguments) { return g_inFront<ours>(arguments...); }
};
}  // namespace pvzre
