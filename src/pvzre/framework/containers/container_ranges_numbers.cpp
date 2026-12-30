// Runs of numbers and addresses, copied and filled.
#include "game_elements.h"

namespace pvzre::containers {
Byte* ByteRange_CopyDown(const Byte* first, const Byte* behind, Byte* to) { return CopyRange(first, behind, to); }
REPLACE(0x626630, 0, ByteRange_CopyDown, s0, s1, s2)
Byte* ByteRange_CopyIn(const Byte* first, const Byte* behind, Byte* to) { return CopyRange(first, behind, to); }
REPLACE(0x6266A0, 12, ByteRange_CopyIn, s0, s1, s2)
Byte* ByteRange_Move(const Byte* first, const Byte* behind, Byte* to) { return CopyRange(first, behind, to); }
REPLACE(0x627180, 0, ByteRange_Move, s0, s1, s2)
Byte* ByteRange_CopyBlock(const Byte* first, const Byte* behind, Byte* to) { return CopyRange(first, behind, to); }
REPLACE(0x627330, 0, ByteRange_CopyBlock, s0, s1, s2)
Byte* ByteRange_CopyUp(const Byte* first, const Byte* behind, Byte* to) { return CopyRange(first, behind, to); }
REPLACE(0x63DF00, 0, ByteRange_CopyUp, s0, s1, s2)
Byte* ByteRange_CopyBack(Byte* first, Byte* behind, Byte* toBehind) { return CopyRangeBack(first, behind, toBehind); }
REPLACE(0x63D820, 0, ByteRange_CopyBack, s0, s1, s2)
void ByteRange_Fill(Byte* room, Size count, const Byte* value) { FillRangeNew(room, count, *value); }
REPLACE_VOID(0x63DFA0, 0, ByteRange_Fill, s0, s1, s2)
Byte* ByteRange_FillEnd(Byte* room, Size count, const Byte* value) { return FillRangeNew(room, count, *value); }
REPLACE(0x63D0C0, 12, ByteRange_FillEnd, s0, s1, s2)

char16_t* LetterRange_CopyDown(const char16_t* first, const char16_t* behind, char16_t* to) { return CopyRange(first, behind, to); }
REPLACE(0x626870, 0, LetterRange_CopyDown, s0, s1, s2)
char16_t* LetterRange_Move(const char16_t* first, const char16_t* behind, char16_t* to) { return CopyRange(first, behind, to); }
REPLACE(0x6278B0, 0, LetterRange_Move, s0, s1, s2)
char16_t* LetterRange_CopyBack(char16_t* first, char16_t* behind, char16_t* toBehind) { return CopyRangeBack(first, behind, toBehind); }
REPLACE(0x6268E0, 0, LetterRange_CopyBack, s0, s1, s2)
void LetterRange_Fill(char16_t* room, Size count, const char16_t* value) { FillRangeNew(room, count, *value); }
REPLACE_VOID(0x627370, 0, LetterRange_Fill, s0, s1, s2)
char16_t* LetterRange_FillEnd(char16_t* room, Size count, const char16_t* value) { return FillRangeNew(room, count, *value); }
REPLACE(0x617A80, 12, LetterRange_FillEnd, s0, s1, s2)

int* IntRange_CopyDown(const int* first, const int* behind, int* to) { return CopyRange(first, behind, to); }
REPLACE(0x560EC0, 0, IntRange_CopyDown, s0, s1, s2)
int* IntRange_Move(const int* first, const int* behind, int* to) { return CopyRange(first, behind, to); }
REPLACE(0x561C70, 0, IntRange_Move, s0, s1, s2)
int* IntRange_CopyPlaces(IntPlace first, IntPlace behind, int* to) { return CopyRange(first.at, behind.at, to); }
REPLACE(0x5C97A0, 0, IntRange_CopyPlaces, s0, s1, s2, s3, s4)
int* IntRange_CopyBack(int* first, int* behind, int* toBehind) { return CopyRangeBack(first, behind, toBehind); }
REPLACE(0x561220, 0, IntRange_CopyBack, s0, s1, s2)
void IntRange_Fill(int* room, Size count, const int* value) { FillRangeNew(room, count, *value); }
REPLACE_VOID(0x561B50, 0, IntRange_Fill, s0, s1, s2)
void IntRange_FillEnd(int* room, Size count, const int* value) { FillRangeNew(room, count, *value); }
REPLACE_VOID(0x5610A0, 0, IntRange_FillEnd, s0, s1, s2)

double* DoubleRange_CopyDown(const double* first, const double* behind, double* to) { return CopyRange(first, behind, to); }
REPLACE(0x6267F0, 0, DoubleRange_CopyDown, s0, s1, s2)
double* DoubleRange_Move(const double* first, const double* behind, double* to) { return CopyRange(first, behind, to); }
REPLACE(0x627920, 0, DoubleRange_Move, s0, s1, s2)
double* DoubleRange_CopyBack(double* first, double* behind, double* toBehind) { return CopyRangeBack(first, behind, toBehind); }
REPLACE(0x626A20, 0, DoubleRange_CopyBack, s0, s1, s2)
void DoubleRange_Fill(double* room, Size count, const double* value) { FillRangeNew(room, count, *value); }
REPLACE_VOID(0x6273E0, 0, DoubleRange_Fill, s0, s1, s2)
double* DoubleRange_FillEnd(double* room, Size count, const double* value) { return FillRangeNew(room, count, *value); }
REPLACE(0x61BF20, 12, DoubleRange_FillEnd, s0, s1, s2)

Address* AddressRange_CopyDown(Address const* first, Address const* behind, Address* to) { return CopyRange(first, behind, to); }
REPLACE(0x626770, 0, AddressRange_CopyDown, s0, s1, s2)
Address* AddressRange_Move(Address const* first, Address const* behind, Address* to) { return CopyRange(first, behind, to); }
REPLACE(0x5C9B60, 0, AddressRange_Move, s0, s1, s2)
Address* AddressRange_CopyBack(Address* first, Address* behind, Address* toBehind) { return CopyRangeBack(first, behind, toBehind); }
REPLACE(0x5C89F0, 0, AddressRange_CopyBack, s0, s1, s2)
Address* AddressRange_FillEnd(Address* room, Size count, const Address* value) { return FillRangeNew(room, count, *value); }
REPLACE(0x5BFB90, 12, AddressRange_FillEnd, s0, s1, s2)
}  // namespace pvzre::containers
