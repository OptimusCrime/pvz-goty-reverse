#pragma once
namespace pvzre {
// Builds the global objects of the game before anything of it runs, as the C library of the original does from its list. For the program of its own (docs/own_program.md);
// in the running game the original has done it long before the DLL comes.
void BuildGlobals();
}  // namespace pvzre
