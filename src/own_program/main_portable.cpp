// The program's start outside of Windows, where nothing has to be kept free before the functions are loaded.
//
//   pvz                       play
//   pvz --prepare <folder>    only read the player's copy and say whether it can be used
#include <cstring>

#include "own_program/game.h"
#include "portable/functions.h"

int main(int count, char** words) {
    if (count == 3 && std::strcmp(words[1], "--prepare") == 0) return pvz_prepare(words[2]);
    portable::KeepCommandLine(count, words);
    return pvz_play();
}
