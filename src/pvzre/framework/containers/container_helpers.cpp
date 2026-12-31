// The smallest pieces, which the compiler left as functions of their own.
#include "framework/library.h"
#include "game_lists.h"

namespace pvzre::containers {
// Numbers and addresses.
void Slot_Null(Address* slot) { *slot = nullptr; }
REPLACE_VOID(0x45C4B0, 0, Slot_Null, eax)
Address* Slot_NullThis(Address* slot) { *slot = nullptr; return slot; }
REPLACE(0x45C690, 0, Slot_NullThis, ecx)
void Slot_Copy(const Address* from, Address* to) { *to = *from; }
REPLACE_VOID(0x40AE00, 0, Slot_Copy, eax, edx)
Address* Slot_Store(Address* slot, Address value) { *slot = value; return slot; }
REPLACE(0x40AE20, 0, Slot_Store, eax, ecx)
Address Slot_Get(const Address* slot) { return *slot; }
REPLACE(0x529E50, 0, Slot_Get, eax)
bool Slot_IsSet(const Address* slot) { return *slot != nullptr; }
REPLACE(0x45C640, 0, Slot_IsSet, ecx)
bool Slot_Equals(const Address* slot, const Address* other) { return *slot == *other; }
REPLACE(0x40AE10, 0, Slot_Equals, eax, edx)
bool Slot_EqualsArgument(const Address* slot, const Address* other) { return *slot == *other; }
REPLACE(0x45C620, 4, Slot_EqualsArgument, ecx, s0)
bool Number_Less(const int* a, const int* b) { return *a < *b; }
REPLACE(0x446F70, 0, Number_Less, eax, edx)
void Number_ConstructAt(int* room, const int* value) { if (room) *room = *value; }
REPLACE_VOID(0x45C4A0, 0, Number_ConstructAt, eax, ecx)

// Where things lie in nodes and containers.
char* Node_PartAt4(char* node) { return node + 4; }
REPLACE(0x528C00, 0, Node_PartAt4, eax)
char* Node_PartAt8(char* node) { return node + 8; }
REPLACE(0x4491C0, 0, Node_PartAt8, eax)
char* Node_PartAt12(char* node) { return node + 12; }
REPLACE(0x522740, 0, Node_PartAt12, eax)
IntMap::Node* Node_Parent(const IntMap::Node* node) { return node->parent; }
REPLACE(0x522B80, 0, Node_Parent, eax)
Address Proxy_Container(Address* const* proxy) { return *proxy ? **proxy : nullptr; }
REPLACE(0x40ADF0, 0, Proxy_Container, eax)
Size IntMap_Count(const IntMap* map) { return map->count; }
REPLACE(0x45C270, 0, IntMap_Count, eax)

// The proxies of new containers.
IntVector* IntVector_NewProxyInGame(IntVector* vector, int) { vector->MakeProxy(); return vector; }
REPLACE(0x5298C0, 4, IntVector_NewProxyInGame, esi, s0)
IntVector* IntVector_NewProxy(IntVector* vector, int) { vector->MakeProxy(); return vector; }
REPLACE(0x6213E0, 4, IntVector_NewProxy, ecx, s0)
IntVector* IntVector_NewProxyAgain(IntVector* vector, int) { vector->MakeProxy(); return vector; }
REPLACE(0x6416E0, 4, IntVector_NewProxyAgain, ecx, s0)
IntVector* IntVector_NewProxyThird(IntVector* vector, int) { vector->MakeProxy(); return vector; }
REPLACE(0x625810, 4, IntVector_NewProxyThird, ecx, s0)
StringList* StringList_NewProxy(StringList* list, int) { list->MakeProxy(); return list; }
REPLACE(0x61A0A0, 4, StringList_NewProxy, ecx, s0)
StringList* StringList_NewProxyAgain(StringList* list, int) { list->MakeProxy(); return list; }
REPLACE(0x61E6A0, 4, StringList_NewProxyAgain, ecx, s0)
StringSet* StringSet_NewProxy(StringSet* set, const void*, int) { set->MakeProxy(); return set; }
REPLACE(0x61F320, 8, StringSet_NewProxy, ecx, s0, s1)
StringSet* StringSet_NewProxyAgain(StringSet* set, const void*, int) { set->MakeProxy(); return set; }
REPLACE(0x6255B0, 8, StringSet_NewProxyAgain, ecx, s0, s1)
StringSet* StringSet_NewProxyThird(StringSet* set, const void*, int) { set->MakeProxy(); return set; }
REPLACE(0x5C6C20, 8, StringSet_NewProxyThird, ecx, s0, s1)
IntMap* IntMap_NewProxy(IntMap* map, int, int) { map->MakeProxy(); return map; }
REPLACE(0x6258B0, 8, IntMap_NewProxy, ecx, s0, s1)
void IntVector_FreeProxy(IntVector* vector) { vector->FreeProxy(); }
REPLACE_VOID(0x5E6AA0, 0, IntVector_FreeProxy, ecx)

// Memory, and what is only handed on.
void Block_Free(void* block) { Library_Delete(block); }
REPLACE_VOID(0x40A8A0, 0, Block_Free, eax)
void Block_FreePointed(Address* slot) { Library_Delete(*slot); }
REPLACE_VOID(0x40A7A0, 0, Block_FreePointed, eax)
int Allocator_Itself(int allocator) { return allocator; }
REPLACE(0x4058F0, 0, Allocator_Itself, ecx)
int Allocator_ItselfForOther(int allocator, int) { return allocator; }
REPLACE(0x4058E0, 4, Allocator_ItselfForOther, ecx, s0)
int Block_PlaceIn(int, int block) { return block; }
REPLACE(0x407270, 0, Block_PlaceIn, s0, s1)
void String_CopyInto(String* room, const String* other) { if (room) new (room) String(*other); }
REPLACE_VOID(0x45C550, 0, String_CopyInto, ecx, s0)
void String_CopyIntoRoom(String* room, const String* other) { if (room) new (room) String(*other); }
REPLACE_VOID(0x45C490, 0, String_CopyIntoRoom, ecx, eax)
char16_t* Letters_Fill(char16_t* room, char16_t letter, Size count) { for (Size i = 0; i < count; ++i) room[i] = letter; return room; }
REPLACE(0x5F42D0, 0, Letters_Fill, s0, s1, s2)
}  // namespace pvzre::containers
