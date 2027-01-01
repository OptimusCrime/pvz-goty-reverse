#pragma once
// The program's players: how their list lies in memory (re/user_file.md).
#include <cstdint>

#include "layout.h"
#include "framework/containers/container_functions.h"
#include "game/records.h"

namespace pvzre {
// The list: a sorted tree of whole records, by name without looking at case.
enum class NodeColour : std::uint8_t { Red = 0, Black = 1 };
struct PlayerNode {
    PlayerNode* left;                         // 0x0
    PlayerNode* parent;                       // 0x4
    PlayerNode* right;                        // 0x8
    alignas(8) Text name;                     // 0x10: the record itself lies at 0x30: PlayerOf
    alignas(8) char record[sizeof(Player)];   // 0x30: a Player
    NodeColour colour;                        // 0x64b8
    bool end;                                 // 0x64b9
};
static_assert(In32Bits(sizeof(PlayerNode) == 0x64C0));
inline Player* PlayerOf(PlayerNode* node) { return reinterpret_cast<Player*>(node->record); }
struct PlayerMap { void* own; int unused[5]; PlayerNode* head; std::uint32_t size; };  // head: left the first, right the last, parent the top
struct PlayerPlace { void* own; PlayerNode* node; };                              // a place in it, as the original's library hands it on
struct PlayerPut { PlayerPlace place; bool isNew; };
struct PlayerPair {
    Text name;                                // 0x0
    alignas(8) Text playersName;              // 0x20: begins the record
    char unknown3C[sizeof(Player) - sizeof(Text)];
};
static_assert(In32Bits(sizeof(PlayerPair) == 0x64a8));
struct PlayerList { void* table; PlayerMap map; int nextNumber, nextUse; };
static_assert(In32Bits(sizeof(PlayerMap) == 0x20 && sizeof(PlayerList) == 0x2C));
inline void PlayerMap_Next(PlayerPlace* place) { return Same<void>(containers::GamePlayerMap_Next, place); }
}  // namespace pvzre
