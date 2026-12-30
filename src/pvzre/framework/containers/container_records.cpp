// Records that lie in lists and maps: put together, copied, taken down.
#include "game_lists.h"

namespace pvzre::containers {
using LetterNumber = Pair<signed char, int>;
using LetterRect = Pair<signed char, Rect>;
using NamedNumber = Pair<String, int>;
using StringPair = Pair<String, String>;
using NamedStrings = Pair<String, StringArray>;
using NamedPakFile = Pair<String, PakFile>;

NumberPair* NumberPair_Set(NumberPair* pair, unsigned first, unsigned second) { pair->key = first; pair->value = second; return pair; }
REPLACE(0x401A20, 0, NumberPair_Set, eax, ecx, edx)
bool NumberPair_Less(const NumberPair* a, const NumberPair* b) { return SmallerPair<Smaller>()(*a, *b); }
REPLACE(0x626720, 0, NumberPair_Less, s0, s1)
LetterNumber* LetterNumber_Make(LetterNumber* pair, const signed char* letter, const int* number) { pair->key = *letter; pair->value = *number; return pair; }
REPLACE(0x5BEC30, 8, LetterNumber_Make, ecx, s0, s1)
NamedNumber* NamedNumber_Make(NamedNumber* room, const String* name, const int* number) { new (&room->key) String(*name); room->value = *number; return room; }
REPLACE(0x48E580, 8, NamedNumber_Make, esi, s0, s1)
void NamedNumber_Copy(NamedNumber* room, const NamedNumber* other) { if (room) new (room) NamedNumber(*other); }
REPLACE_VOID(0x5F3750, 0, NamedNumber_Copy, s0, s1)
bool Letter_Less(const signed char* a, const signed char* b) { return *a < *b; }
REPLACE(0x522520, 0, Letter_Less, eax, edx)
void Colour_Swap(char* a, char* b) { std::swap(*a, *b); }
REPLACE_VOID(0x447A30, 0, Colour_Swap, ecx, eax)
LetterRect* LetterRect_Make(LetterRect* room, const signed char* letter, const Rect* rect) { room->key = *letter; room->value = *rect; return room; }
REPLACE(0x522B90, 0, LetterRect_Make, eax, edx, ecx)
CharData* CharData_Construct(CharData* room) { room->picture = {}; room->offset = {}; room->kernings.Construct(); room->width = room->order = 0; return room; }
REPLACE(0x5A1AC0, 0, CharData_Construct, ecx)
void CharData_Destroy(CharData* data) { std::destroy_at(data); }
REPLACE_VOID(0x5A2150, 0, CharData_Destroy, ecx)
void LetterData_Destroy(CharDataMap::Value* pair) { std::destroy_at(pair); }
REPLACE_VOID(0x5A21D0, 0, LetterData_Destroy, ecx)
StringPair* StringPair_Make(StringPair* room, const String* first, const String* second) { new (&room->key) String(*first); new (&room->value) String(*second); return room; }
REPLACE(0x5BEC60, 8, StringPair_Make, ecx, s0, s1)
void StringPair_Destroy(StringPair* pair) { std::destroy_at(pair); }
REPLACE_VOID(0x47C630, 0, StringPair_Destroy, esi)
bool StringPair_Less(const StringPair* a, const StringPair* b) { return SmallerPair<SmallerText>()(*a, *b); }
REPLACE(0x5F3480, 0, StringPair_Less, s0, s1)
void NamedStrings_Destroy(NamedStrings* pair) { std::destroy_at(pair); }
REPLACE_VOID(0x5F3950, 0, NamedStrings_Destroy, ecx)
void StringNode_DestroyValue(StringList::Node* node) { std::destroy_at(&node->value); }
REPLACE_VOID(0x616BE0, 0, StringNode_DestroyValue, ecx)
MusicRecord* MusicRecord_Make(MusicRecord* record, const int* song, const double* numbers) { record->song = *song; std::memcpy(record->numbers, numbers, sizeof(record->numbers)); return record; }
REPLACE(0x461DE0, 4, MusicRecord_Make, eax, ecx, s0)
CharData* CharData_Copy(CharData* room, const CharData* other) { return new (room) CharData(*other); }
REPLACE(0x5BECD0, 4, CharData_Copy, ecx, s0)
GraphicsState* GraphicsState_Copy(GraphicsState* room, const GraphicsState* other) { return new (room) GraphicsState(*other); }
REPLACE(0x5C8C30, 4, GraphicsState_Copy, ecx, s0)
PopupAd* PopupAd_Copy(PopupAd* room, const PopupAd* other) { return new (room) PopupAd(*other); }
REPLACE(0x626C50, 4, PopupAd_Copy, ecx, s0)
PakFile* PakFile_Copy(PakFile* room, const PakFile* other) { return new (room) PakFile(*other); }
REPLACE(0x641500, 4, PakFile_Copy, ecx, s0)
NamedPakFile* NamedPakFile_Copy(NamedPakFile* room, const NamedPakFile* other) { return new (room) NamedPakFile(*other); }
REPLACE(0x642CD0, 4, NamedPakFile_Copy, ecx, s0)
}  // namespace pvzre::containers
