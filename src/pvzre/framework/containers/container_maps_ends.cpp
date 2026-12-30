// The end of whole maps: their entries, then the record that knows who looks through them.
#include "game_maps.h"

namespace pvzre::containers {
void IntMap_Destruct(IntMap* map) { map->Destruct(); }
REPLACE_VOID(0x5CC1C0, 0, IntMap_Destruct, ecx)
void SharedImageMap_Destruct(SharedImageMap* map) { map->Destruct(); }
REPLACE_VOID(0x5CC230, 0, SharedImageMap_Destruct, ecx)
void WideStringMap_Destruct(WideStringMap* map) { map->Destruct(); }
REPLACE_VOID(0x5CC2A0, 0, WideStringMap_Destruct, ecx)
void StringDoubleMap_Destruct(StringDoubleMap* map) { map->Destruct(); }
REPLACE_VOID(0x5CC310, 0, StringDoubleMap_Destruct, ecx)
void StringArrayMap_Destruct(StringArrayMap* map) { map->Destruct(); }
REPLACE_VOID(0x5CC380, 0, StringArrayMap_Destruct, ecx)
void SizeMap_Destruct(SizeMap* map) { map->Destruct(); }
REPLACE_VOID(0x5D99D0, 0, SizeMap_Destruct, ecx)
void NumberSet_Destruct(NumberSet* map) { map->Destruct(); }
REPLACE_VOID(0x5DE920, 0, NumberSet_Destruct, ecx)
}  // namespace pvzre::containers
