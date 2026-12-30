// Arrays of strings.
#include "game_elements.h"

namespace pvzre::containers {
StringVector* StringVector_ConstructCopy(StringVector* vector, const StringVector* other) { vector->ConstructCopy(*other); return vector; }
REPLACE(0x55DF20, 4, StringVector_ConstructCopy, ecx, s0)
StringVector* StringVector_Assign(StringVector* vector, const StringVector* other) { return &vector->Assign(*other); }
REPLACE(0x55E0E0, 4, StringVector_Assign, ecx, s0)
StringVectorPlace* StringVector_EraseOne(StringVector* vector, StringVectorPlace* result, StringVectorPlace at) { return vector->EraseOne(result, at.at); }
REPLACE(0x55E2E0, 12, StringVector_EraseOne, ecx, s0, s1, s2)
StringVectorPlace* StringVector_Erase(StringVector* vector, StringVectorPlace* result, StringVectorPlace from, StringVectorPlace to) { return vector->Erase(result, from.at, to.at); }
REPLACE(0x55E350, 20, StringVector_Erase, ecx, s0, s1, s2, s3, s4)
// In the game itself, where arguments come in registers.
void StringVector_Destruct(StringVector* vector) { vector->Destruct(); }
REPLACE_VOID(0x529580, 0, StringVector_Destruct, esi)
void StringVector_Free(StringVector* vector) { vector->Free(); }
REPLACE_VOID(0x529850, 0, StringVector_Free, esi)
Size StringVector_Count(const StringVector* vector) { return vector->Count(); }
REPLACE(0x5295D0, 0, StringVector_Count, eax)
Size StringVector_Room(const StringVector* vector) { return vector->Room(); }
REPLACE(0x5296E0, 0, StringVector_Room, ecx)
String* StringVector_At(const StringVector* vector, Size index) { return vector->At(index); }
REPLACE(0x5295F0, 0, StringVector_At, esi, edi)
StringVectorPlace* StringVector_Begin(const StringVector* vector, StringVectorPlace* result) { return result->Construct(vector->first, vector); }
REPLACE(0x5298E0, 0, StringVector_Begin, edi, esi)
StringVectorPlace* StringVector_End(const StringVector* vector, StringVectorPlace* result) { return result->Construct(vector->behind, vector); }
REPLACE(0x529710, 0, StringVector_End, edi, esi)
StringVectorPlace* StringVector_MakePlace(const StringVector* vector, StringVectorPlace* result, String* record) { return result->Construct(record, vector); }
REPLACE(0x529BE0, 0, StringVector_MakePlace, esi, edi, ebx)
bool StringVector_Reserve(StringVector* vector, Size count) { return vector->Reserve(count); }
REPLACE(0x529810, 0, StringVector_Reserve, esi, edi)
void StringVector_AddLast(StringVector* vector, const String* value) { vector->AddLast(*value); }
REPLACE_VOID(0x529630, 4, StringVector_AddLast, ebx, s0)
StringVectorPlace* StringVector_InsertOne(StringVector* vector, StringVectorPlace* result, StringVectorPlace before, const String* value) { return vector->InsertOne(result, before, *value); }
REPLACE(0x529730, 16, StringVector_InsertOne, eax, s0, s1, s2, s3)
void StringVector_InsertString(StringVector* vector, const String* value, StringVectorPlace before) { vector->InsertMany(before.at, 1, *value); }
REPLACE_VOID(0x529920, 16, StringVector_InsertString, s0, s1, s2, s3)
}  // namespace pvzre::containers
