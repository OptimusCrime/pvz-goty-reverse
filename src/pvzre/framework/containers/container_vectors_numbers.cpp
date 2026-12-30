// Arrays of numbers and addresses: every copy the compiler made of their functions.
#include "game_elements.h"

namespace pvzre::containers {
ByteVector* ByteVector_Construct(ByteVector* vector) { vector->Construct(); return vector; }
REPLACE(0x63CEC0, 0, ByteVector_Construct, ecx)
bool ByteVector_Reserve(ByteVector* vector, Size count) { return vector->Reserve(count); }
REPLACE(0x618170, 4, ByteVector_Reserve, ecx, s0)
void ByteVector_Free(ByteVector* vector) { vector->Free(); }
REPLACE_VOID(0x61CEA0, 0, ByteVector_Free, ecx)
void ByteVector_AddLast(ByteVector* vector, const Byte* value) { vector->AddLast(*value); }
REPLACE_VOID(0x63CF50, 4, ByteVector_AddLast, ecx, s0)
BytePlace* ByteVector_InsertOne(ByteVector* vector, BytePlace* result, BytePlace before, const Byte* value) { return vector->InsertOne(result, before, *value); }
REPLACE(0x63D020, 16, ByteVector_InsertOne, ecx, s0, s1, s2, s3)
void ByteVector_InsertMany(ByteVector* vector, BytePlace before, Size count, const Byte* value) { vector->InsertMany(before.at, count, *value); }
REPLACE_VOID(0x63D110, 16, ByteVector_InsertMany, ecx, s0, s1, s2, s3)
BytePlace* ByteVector_Erase(ByteVector* vector, BytePlace* result, BytePlace from, BytePlace to) { return vector->Erase(result, from.at, to.at); }
REPLACE(0x61CE00, 20, ByteVector_Erase, ecx, s0, s1, s2, s3, s4)
void ByteVector_Clear(ByteVector* vector) { vector->Clear(); }
REPLACE_VOID(0x618110, 0, ByteVector_Clear, ecx)
void ByteVector_InsertRange(ByteVector* vector, BytePlace before, const Byte* from, const Byte* to) { vector->InsertRange(before.at, from, to); }
REPLACE_VOID(0x63D8B0, 20, ByteVector_InsertRange, ecx, s0, s1, s2, s3)

LetterVector* LetterVector_Construct(LetterVector* vector) { vector->Construct(); return vector; }
REPLACE(0x613EA0, 0, LetterVector_Construct, ecx)
void LetterVector_Destruct(LetterVector* vector) { vector->Destruct(); }
REPLACE_VOID(0x613F30, 0, LetterVector_Destruct, ecx)
bool LetterVector_Reserve(LetterVector* vector, Size count) { return vector->Reserve(count); }
REPLACE(0x617970, 4, LetterVector_Reserve, ecx, s0)
void LetterVector_Free(LetterVector* vector) { vector->Free(); }
REPLACE_VOID(0x617A00, 0, LetterVector_Free, ecx)
char16_t* LetterVector_Last(const LetterVector* vector) { LetterPlace place = vector->End(); return place.Advance(-1)->Value(); }
REPLACE(0x613F60, 0, LetterVector_Last, ecx)
void LetterVector_AddLast(LetterVector* vector, const char16_t* value) { vector->AddLast(*value); }
REPLACE_VOID(0x613FB0, 4, LetterVector_AddLast, ecx, s0)
void LetterVector_RemoveLast(LetterVector* vector) { vector->RemoveLast(); }
REPLACE_VOID(0x614080, 0, LetterVector_RemoveLast, ecx)
LetterPlace* LetterVector_InsertOne(LetterVector* vector, LetterPlace* result, LetterPlace before, const char16_t* value) { return vector->InsertOne(result, before, *value); }
REPLACE(0x6178D0, 16, LetterVector_InsertOne, ecx, s0, s1, s2, s3)
void LetterVector_InsertMany(LetterVector* vector, LetterPlace before, Size count, const char16_t* value) { vector->InsertMany(before.at, count, *value); }
REPLACE_VOID(0x61C480, 16, LetterVector_InsertMany, ecx, s0, s1, s2, s3)
LetterPlace* LetterVector_Erase(LetterVector* vector, LetterPlace* result, LetterPlace from, LetterPlace to) { return vector->Erase(result, from.at, to.at); }
REPLACE(0x61C3E0, 20, LetterVector_Erase, ecx, s0, s1, s2, s3, s4)
void LetterVector_Resize(LetterVector* vector, Size count, char16_t value) { vector->Resize(count, value); }
REPLACE_VOID(0x6177B0, 8, LetterVector_Resize, ecx, s0, s1)

IntVector* IntVector_Construct(IntVector* vector) { vector->Construct(); return vector; }
REPLACE(0x55D530, 0, IntVector_Construct, ecx)
IntVector* IntVector_ConstructCopy(IntVector* vector, const IntVector* other) { vector->ConstructCopy(*other); return vector; }
REPLACE(0x5BC970, 4, IntVector_ConstructCopy, ecx, s0)
bool IntVector_Reserve(IntVector* vector, Size count) { return vector->Reserve(count); }
REPLACE(0x61BBB0, 4, IntVector_Reserve, ecx, s0)
void IntVector_AddLast(IntVector* vector, const int* value) { vector->AddLast(*value); }
REPLACE_VOID(0x55D5C0, 4, IntVector_AddLast, ecx, s0)
IntPlace* IntVector_InsertOne(IntVector* vector, IntPlace* result, IntPlace before, const int* value) { return vector->InsertOne(result, before, *value); }
REPLACE(0x55E9E0, 16, IntVector_InsertOne, ecx, s0, s1, s2, s3)
void IntVector_InsertMany(IntVector* vector, IntPlace before, Size count, const int* value) { vector->InsertMany(before.at, count, *value); }
REPLACE_VOID(0x560580, 16, IntVector_InsertMany, ecx, s0, s1, s2, s3)
IntPlace* IntVector_Erase(IntVector* vector, IntPlace* result, IntPlace from, IntPlace to) { return vector->Erase(result, from.at, to.at); }
REPLACE(0x55D6A0, 20, IntVector_Erase, ecx, s0, s1, s2, s3, s4)
void IntVector_Clear(IntVector* vector) { vector->Clear(); }
REPLACE_VOID(0x55D730, 0, IntVector_Clear, ecx)
void IntVector_Resize(IntVector* vector, Size count, int value) { vector->Resize(count, value); }
REPLACE_VOID(0x5BEF90, 8, IntVector_Resize, ecx, s0, s1)
IntPlace* IntVector_Begin(const IntVector* vector, IntPlace* result) { return result->Construct(vector->first, vector); }
REPLACE(0x55FA40, 4, IntVector_Begin, ecx, s0)
IntPlace* IntVector_End(const IntVector* vector, IntPlace* result) { return result->Construct(vector->behind, vector); }
REPLACE(0x55E980, 4, IntVector_End, ecx, s0)

void DoubleVector_Destruct(DoubleVector* vector) { vector->Destruct(); }
REPLACE_VOID(0x5BEC00, 0, DoubleVector_Destruct, ecx)
void DoubleVector_Free(DoubleVector* vector) { vector->Free(); }
REPLACE_VOID(0x5C1D30, 0, DoubleVector_Free, ecx)
void DoubleVector_AddLast(DoubleVector* vector, const double* value) { vector->AddLast(*value); }
REPLACE_VOID(0x616200, 4, DoubleVector_AddLast, ecx, s0)
DoublePlace* DoubleVector_InsertOne(DoubleVector* vector, DoublePlace* result, DoublePlace before, const double* value) { return vector->InsertOne(result, before, *value); }
REPLACE(0x61BDE0, 16, DoubleVector_InsertOne, ecx, s0, s1, s2, s3)
void DoubleVector_InsertMany(DoubleVector* vector, DoublePlace before, Size count, const double* value) { vector->InsertMany(before.at, count, *value); }
REPLACE_VOID(0x6207E0, 16, DoubleVector_InsertMany, ecx, s0, s1, s2, s3)
DoublePlace* DoubleVector_Erase(DoubleVector* vector, DoublePlace* result, DoublePlace from, DoublePlace to) { return vector->Erase(result, from.at, to.at); }
REPLACE(0x61BE80, 20, DoubleVector_Erase, ecx, s0, s1, s2, s3, s4)
void DoubleVector_Clear(DoubleVector* vector) { vector->Clear(); }
REPLACE_VOID(0x6162E0, 0, DoubleVector_Clear, ecx)

AddressVector* AddressVector_Construct(AddressVector* vector) { vector->Construct(); return vector; }
REPLACE(0x616090, 0, AddressVector_Construct, ecx)
void AddressVector_Destruct(AddressVector* vector) { vector->Destruct(); }
REPLACE_VOID(0x616120, 0, AddressVector_Destruct, ecx)
void AddressVector_Free(AddressVector* vector) { vector->Free(); }
REPLACE_VOID(0x61BC50, 0, AddressVector_Free, ecx)
Size AddressVector_Count(const AddressVector* vector) { return vector->Count(); }
REPLACE(0x55DEC0, 0, AddressVector_Count, ecx)
Address* AddressVector_At(const AddressVector* vector, Size index) { return vector->At(index); }
REPLACE(0x55DEE0, 4, AddressVector_At, ecx, s0)
void AddressVector_AddLast(AddressVector* vector, const Address* value) { vector->AddLast(*value); }
REPLACE_VOID(0x5BD240, 4, AddressVector_AddLast, ecx, s0)
AddressPlace* AddressVector_InsertOne(AddressVector* vector, AddressPlace* result, AddressPlace before, const Address* value) { return vector->InsertOne(result, before, *value); }
REPLACE(0x5BFAF0, 16, AddressVector_InsertOne, ecx, s0, s1, s2, s3)
void AddressVector_InsertMany(AddressVector* vector, AddressPlace before, Size count, const Address* value) { vector->InsertMany(before.at, count, *value); }
REPLACE_VOID(0x5C2F90, 16, AddressVector_InsertMany, ecx, s0, s1, s2, s3)
AddressPlace* AddressVector_Erase(AddressVector* vector, AddressPlace* result, AddressPlace from, AddressPlace to) { return vector->Erase(result, from.at, to.at); }
REPLACE(0x61BB10, 20, AddressVector_Erase, ecx, s0, s1, s2, s3, s4)
void AddressVector_Clear(AddressVector* vector) { vector->Clear(); }
REPLACE_VOID(0x616150, 0, AddressVector_Clear, ecx)
// In the game itself, where arguments come in registers.
AddressVector* AddressVector_ConstructEmpty(AddressVector* vector) { vector->MakeProxy(); vector->first = vector->behind = vector->room = nullptr; return vector; }
REPLACE(0x40A6B0, 4, AddressVector_ConstructEmpty, s0)
void AddressVector_FreeAll(AddressVector* vector) { vector->Destruct(); }
REPLACE_VOID(0x446830, 0, AddressVector_FreeAll, esi)
void AddressVector_FreeRecords(AddressVector* vector) { vector->Free(); }
REPLACE_VOID(0x522700, 0, AddressVector_FreeRecords, esi)
AddressPlace* AddressVector_EraseRange(AddressVector* vector, AddressPlace* result, AddressPlace from, AddressPlace to) {
    result->Construct(from.at, vector); CheckPlace(vector->first <= to.at && to.at <= vector->behind);
    if (!result->IsAt({vector->proxy, to.at})) vector->behind = CopyRange(to.at, vector->behind, result->at);
    return result;
}
REPLACE(0x446F80, 16, AddressVector_EraseRange, esi, ebx, s0, s1, s2, s3)
}  // namespace pvzre::containers
