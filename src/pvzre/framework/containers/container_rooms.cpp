// Room for so many records of one size: one copy per size, called by the arrays, and one per size for the nodes of lists and maps.
#include "game_memory.h"

namespace pvzre::containers {
template <Size kBytes> struct Block { char bytes[kBytes]; };

void* RoomOf4_Allocate(Size count) { return Allocate<Block<4>>(count); }
REPLACE(0x5C8B90, 0, RoomOf4_Allocate, s0)
void* RoomOf8_Allocate(Size count) { return Allocate<Block<8>>(count); }
REPLACE(0x5C8AF0, 0, RoomOf8_Allocate, s0)
void* RoomOf12_Allocate(Size count) { return Allocate<Block<12>>(count); }
REPLACE(0x5C8950, 0, RoomOf12_Allocate, s0)
void* RoomOf16_Allocate(Size count) { return Allocate<Block<16>>(count); }
REPLACE(0x5612C0, 0, RoomOf16_Allocate, s0)
void* RoomOf20_Allocate(Size count) { return Allocate<Block<20>>(count); }
REPLACE(0x5C8B40, 0, RoomOf20_Allocate, s0)
void* RoomOf24_Allocate(Size count) { return Allocate<Block<24>>(count); }
REPLACE(0x626980, 0, RoomOf24_Allocate, s0)
void* RoomOf28_Allocate(Size count) { return Allocate<Block<28>>(count); }
REPLACE(0x5F3900, 0, RoomOf28_Allocate, s0)
void* RoomOf36_Allocate(Size count) { return Allocate<Block<36>>(count); }
REPLACE(0x5F3660, 0, RoomOf36_Allocate, s0)
void* RoomOf40_Allocate(Size count) { return Allocate<Block<40>>(count); }
REPLACE(0x5F36B0, 0, RoomOf40_Allocate, s0)
void* RoomOf44_Allocate(Size count) { return Allocate<Block<44>>(count); }
REPLACE(0x5C89A0, 0, RoomOf44_Allocate, s0)
void* RoomOf48_Allocate(Size count) { return Allocate<Block<48>>(count); }
REPLACE(0x5C8BE0, 0, RoomOf48_Allocate, s0)
void* RoomOf52_Allocate(Size count) { return Allocate<Block<52>>(count); }
REPLACE(0x626B10, 0, RoomOf52_Allocate, s0)
void* RoomOf56_Allocate(Size count) { return Allocate<Block<56>>(count); }
REPLACE(0x626B60, 0, RoomOf56_Allocate, s0)
void* RoomOf64_Allocate(Size count) { return Allocate<Block<64>>(count); }
REPLACE(0x5F37E0, 0, RoomOf64_Allocate, s0)
void* RoomOf68_Allocate(Size count) { return Allocate<Block<68>>(count); }
REPLACE(0x5F3870, 0, RoomOf68_Allocate, s0)
void* RoomOf72_Allocate(Size count) { return Allocate<Block<72>>(count); }
REPLACE(0x631CE0, 0, RoomOf72_Allocate, s0)
void* RoomOf80_Allocate(Size count) { return Allocate<Block<80>>(count); }
REPLACE(0x5F3700, 0, RoomOf80_Allocate, s0)
void* RoomOf84_Allocate(Size count) { return Allocate<Block<84>>(count); }
REPLACE(0x626AC0, 0, RoomOf84_Allocate, s0)
void* RoomOf92_Allocate(Size count) { return Allocate<Block<92>>(count); }
REPLACE(0x642DE0, 0, RoomOf92_Allocate, s0)
void* RoomOf108_Allocate(Size count) { return Allocate<Block<108>>(count); }
REPLACE(0x6269D0, 0, RoomOf108_Allocate, s0)
void* RoomOf280_Allocate(Size count) { return Allocate<Block<280>>(count); }
REPLACE(0x5C8A90, 0, RoomOf280_Allocate, s0)
void* RoomOf292_Allocate(Size count) { return Allocate<Block<292>>(count); }
REPLACE(0x626BB0, 0, RoomOf292_Allocate, s0)
void* RoomOf1_Allocate(Size count) { return Allocate<Block<1>>(count); }
REPLACE(0x61CF20, 4, RoomOf1_Allocate, s0)

// For nodes.
void* RoomOf16_AllocateNodes(Size count) { return Allocate<Block<16>>(count); }
REPLACE(0x560D70, 4, RoomOf16_AllocateNodes, s0)
void* RoomOf44_AllocateNodes(Size count) { return Allocate<Block<44>>(count); }
REPLACE(0x5C2C90, 4, RoomOf44_AllocateNodes, s0)
void* RoomOf280_AllocateNodes(Size count) { return Allocate<Block<280>>(count); }
REPLACE(0x5C4B70, 4, RoomOf280_AllocateNodes, s0)
void* RoomOf20_AllocateNodes(Size count) { return Allocate<Block<20>>(count); }
REPLACE(0x5C59F0, 4, RoomOf20_AllocateNodes, s0)
void* RoomOf48_AllocateNodes(Size count) { return Allocate<Block<48>>(count); }
REPLACE(0x5C7430, 4, RoomOf48_AllocateNodes, s0)
void* RoomOf36_AllocateNodes(Size count) { return Allocate<Block<36>>(count); }
REPLACE(0x5EAAD0, 4, RoomOf36_AllocateNodes, s0)
void* RoomOf40_AllocateNodes(Size count) { return Allocate<Block<40>>(count); }
REPLACE(0x5EB250, 4, RoomOf40_AllocateNodes, s0)
void* RoomOf80_AllocateNodes(Size count) { return Allocate<Block<80>>(count); }
REPLACE(0x5EE800, 4, RoomOf80_AllocateNodes, s0)
void* RoomOf64_AllocateNodes(Size count) { return Allocate<Block<64>>(count); }
REPLACE(0x5EFA60, 4, RoomOf64_AllocateNodes, s0)
void* RoomOf68_AllocateNodes(Size count) { return Allocate<Block<68>>(count); }
REPLACE(0x5F24A0, 4, RoomOf68_AllocateNodes, s0)
void* RoomOf28_AllocateNodes(Size count) { return Allocate<Block<28>>(count); }
REPLACE(0x5F2560, 4, RoomOf28_AllocateNodes, s0)
void* RoomOf108_AllocateNodes(Size count) { return Allocate<Block<108>>(count); }
REPLACE(0x61E8F0, 4, RoomOf108_AllocateNodes, s0)
void* RoomOf84_AllocateNodes(Size count) { return Allocate<Block<84>>(count); }
REPLACE(0x623DD0, 4, RoomOf84_AllocateNodes, s0)
void* RoomOf12_AllocateNodes(Size count) { return Allocate<Block<12>>(count); }
REPLACE(0x625120, 4, RoomOf12_AllocateNodes, s0)
void* RoomOf24_AllocateNodes(Size count) { return Allocate<Block<24>>(count); }
REPLACE(0x625470, 4, RoomOf24_AllocateNodes, s0)
void* RoomOf52_AllocateNodes(Size count) { return Allocate<Block<52>>(count); }
REPLACE(0x625500, 4, RoomOf52_AllocateNodes, s0)
void* RoomOf56_AllocateNodes(Size count) { return Allocate<Block<56>>(count); }
REPLACE(0x625590, 4, RoomOf56_AllocateNodes, s0)
void* RoomOf292_AllocateNodes(Size count) { return Allocate<Block<292>>(count); }
REPLACE(0x625720, 4, RoomOf292_AllocateNodes, s0)
void* RoomOf72_AllocateNodes(Size count) { return Allocate<Block<72>>(count); }
REPLACE(0x631BC0, 4, RoomOf72_AllocateNodes, s0)
void* RoomOf92_AllocateNodes(Size count) { return Allocate<Block<92>>(count); }
REPLACE(0x642BC0, 4, RoomOf92_AllocateNodes, s0)

// Of the game.
void* RoomOf4_AllocateInGame(Size count) { return Allocate<Block<4>>(count); }
REPLACE(0x40ACA0, 0, RoomOf4_AllocateInGame, ecx)
void* RoomOf4_AllocateInGameAgain(Size count) { return Allocate<Block<4>>(count); }
REPLACE(0x40ABD0, 0, RoomOf4_AllocateInGameAgain, ecx)
void* RoomOf12_AllocateInGame(Size count) { return Allocate<Block<12>>(count); }
REPLACE(0x45C500, 0, RoomOf12_AllocateInGame, ecx)
void* RoomOf16_AllocateInGame(Size count) { return Allocate<Block<16>>(count); }
REPLACE(0x449950, 0, RoomOf16_AllocateInGame, ecx)
void* RoomOf16_AllocateInGameAgain(Size count) { return Allocate<Block<16>>(count); }
REPLACE(0x4492F0, 0, RoomOf16_AllocateInGameAgain, ecx)
void* RoomOf24_AllocateInGame(Size count) { return Allocate<Block<24>>(count); }
REPLACE(0x40AC40, 0, RoomOf24_AllocateInGame, ecx)
void* RoomOf28_AllocateInGame(Size count) { return Allocate<Block<28>>(count); }
REPLACE(0x529C60, 0, RoomOf28_AllocateInGame, ecx)
void* RoomOf36_AllocateInGame(Size count) { return Allocate<Block<36>>(count); }
REPLACE(0x5235D0, 0, RoomOf36_AllocateInGame, ecx)
void* RoomOf36_AllocateInGameAgain(Size count) { return Allocate<Block<36>>(count); }
REPLACE(0x5234E0, 0, RoomOf36_AllocateInGameAgain, ecx)
void* RoomOf44_AllocateInGame(Size count) { return Allocate<Block<44>>(count); }
REPLACE(0x523510, 0, RoomOf44_AllocateInGame, ecx)
void* RoomOf44_AllocateInGameAgain(Size count) { return Allocate<Block<44>>(count); }
REPLACE(0x523270, 0, RoomOf44_AllocateInGameAgain, ecx)
void* RoomOf48_AllocateInGame(Size count) { return Allocate<Block<48>>(count); }
REPLACE(0x523570, 0, RoomOf48_AllocateInGame, ecx)
void* RoomOf48_AllocateInGameAgain(Size count) { return Allocate<Block<48>>(count); }
REPLACE(0x5232A0, 0, RoomOf48_AllocateInGameAgain, ecx)
void* RoomOf72_AllocateInGame(Size count) { return Allocate<Block<72>>(count); }
REPLACE(0x462230, 0, RoomOf72_AllocateInGame, ecx)
void* RoomOf72_AllocateInGameAgain(Size count) { return Allocate<Block<72>>(count); }
REPLACE(0x462180, 0, RoomOf72_AllocateInGameAgain, ecx)
}  // namespace pvzre::containers
