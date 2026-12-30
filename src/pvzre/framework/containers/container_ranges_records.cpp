// Runs of records and strings, copied, moved and filled.
#include "game_elements.h"

namespace pvzre::containers {
Colour* ColourRange_Copy(const Colour* first, const Colour* behind, Colour* to) { return CopyRange(first, behind, to); }
REPLACE(0x560F40, 0, ColourRange_Copy, s0, s1, s2)
Colour* ColourRange_CopyOver(const Colour* first, const Colour* behind, Colour* to) { return CopyRange(first, behind, to); }
REPLACE(0x561370, 0, ColourRange_CopyOver, s0, s1, s2)
Colour* ColourRange_CopyBack(Colour* first, Colour* behind, Colour* toBehind) { return CopyRangeBack(first, behind, toBehind); }
REPLACE(0x5610E0, 0, ColourRange_CopyBack, s0, s1, s2)
Colour* ColourRange_CopyBackEach(Colour* first, Colour* behind, Colour* toBehind) { return CopyRangeBack(first, behind, toBehind); }
REPLACE(0x561620, 0, ColourRange_CopyBackEach, s0, s1, s2)
Colour* ColourRange_Move(const Colour* first, const Colour* behind, Colour* room) { return CopyRangeNew(first, behind, room); }
REPLACE(0x5613F0, 0, ColourRange_Move, s0, s1, s2)
Colour* ColourRange_MoveEnd(const Colour* first, const Colour* behind, Colour* room) { return CopyRangeNew(first, behind, room); }
REPLACE(0x5615A0, 0, ColourRange_MoveEnd, s0, s1, s2)
Colour* ColourRange_New(const Colour* first, const Colour* behind, Colour* room) { return CopyRangeNew(first, behind, room); }
REPLACE(0x5619A0, 0, ColourRange_New, s0, s1, s2)
void ColourRange_FillNew(Colour* room, Size count, const Colour* value) { FillRangeNew(room, count, *value); }
REPLACE_VOID(0x5616C0, 0, ColourRange_FillNew, s0, s1, s2)

Overlay* OverlayRange_Copy(const Overlay* first, const Overlay* behind, Overlay* to) { return CopyRange(first, behind, to); }
REPLACE(0x561130, 0, OverlayRange_Copy, s0, s1, s2)
Overlay* OverlayRange_CopyBack(Overlay* first, Overlay* behind, Overlay* toBehind) { return CopyRangeBack(first, behind, toBehind); }
REPLACE(0x5611D0, 0, OverlayRange_CopyBack, s0, s1, s2)
Overlay* OverlayRange_CopyBackEach(Overlay* first, Overlay* behind, Overlay* toBehind) { return CopyRangeBack(first, behind, toBehind); }
REPLACE(0x561830, 0, OverlayRange_CopyBackEach, s0, s1, s2)
Overlay* OverlayRange_Move(const Overlay* first, const Overlay* behind, Overlay* room) { return CopyRangeNew(first, behind, room); }
REPLACE(0x561C20, 0, OverlayRange_Move, s0, s1, s2)
Overlay* OverlayRange_MoveEnd(const Overlay* first, const Overlay* behind, Overlay* room) { return CopyRangeNew(first, behind, room); }
REPLACE(0x5617B0, 0, OverlayRange_MoveEnd, s0, s1, s2)
Overlay* OverlayRange_New(const Overlay* first, const Overlay* behind, Overlay* room) { return CopyRangeNew(first, behind, room); }
REPLACE(0x561CE0, 0, OverlayRange_New, s0, s1, s2)
void OverlayRange_FillNew(Overlay* room, Size count, const Overlay* value) { FillRangeNew(room, count, *value); }
REPLACE_VOID(0x5614C0, 0, OverlayRange_FillNew, s0, s1, s2)

TexturePiece* PieceRange_Copy(const TexturePiece* first, const TexturePiece* behind, TexturePiece* to) { return CopyRange(first, behind, to); }
REPLACE(0x5C8850, 0, PieceRange_Copy, s0, s1, s2)
TexturePiece* PieceRange_CopyBack(TexturePiece* first, TexturePiece* behind, TexturePiece* toBehind) { return CopyRangeBack(first, behind, toBehind); }
REPLACE(0x5C8900, 0, PieceRange_CopyBack, s0, s1, s2)
TexturePiece* PieceRange_CopyBackEach(TexturePiece* first, TexturePiece* behind, TexturePiece* toBehind) { return CopyRangeBack(first, behind, toBehind); }
REPLACE(0x5C9890, 0, PieceRange_CopyBackEach, s0, s1, s2)
TexturePiece* PieceRange_Move(const TexturePiece* first, const TexturePiece* behind, TexturePiece* room) { return CopyRangeNew(first, behind, room); }
REPLACE(0x5C9B10, 0, PieceRange_Move, s0, s1, s2)
TexturePiece* PieceRange_MoveEnd(const TexturePiece* first, const TexturePiece* behind, TexturePiece* room) { return CopyRangeNew(first, behind, room); }
REPLACE(0x5C9810, 0, PieceRange_MoveEnd, s0, s1, s2)
TexturePiece* PieceRange_New(const TexturePiece* first, const TexturePiece* behind, TexturePiece* room) { return CopyRangeNew(first, behind, room); }
REPLACE(0x5C9CA0, 0, PieceRange_New, s0, s1, s2)
void PieceRange_FillNew(TexturePiece* room, Size count, const TexturePiece* value) { FillRangeNew(room, count, *value); }
REPLACE_VOID(0x5C9930, 0, PieceRange_FillNew, s0, s1, s2)

AwardEntry* EntryRange_New(const AwardEntry* first, const AwardEntry* behind, AwardEntry* room) { return CopyRangeNew(first, behind, room); }
REPLACE(0x40ADB0, 0, EntryRange_New, ecx, edx, eax)
AwardEntry* EntryRange_Move(const AwardEntry* first, const AwardEntry* behind, AwardEntry* room) { return CopyRangeNew(first, behind, room); }
REPLACE(0x40ABE0, 8, EntryRange_Move, s0, edx, s1)
AwardEntry* EntryRange_CopyBack(AwardEntry* first, AwardEntry* behind, AwardEntry* toBehind) { return CopyRangeBack(first, behind, toBehind); }
REPLACE(0x40AD40, 0, EntryRange_CopyBack, esi, ecx, eax)
void EntryRange_Fill(AwardEntry* first, AwardEntry* behind, const AwardEntry* value) { FillRange(first, behind, *value); }
REPLACE_VOID(0x40AC10, 0, EntryRange_Fill, eax, edx, ecx)
void EntryRange_FillNew(AwardEntry* room, Size count, const AwardEntry* value) { FillRangeNew(room, count, *value); }
REPLACE_VOID(0x40AD00, 0, EntryRange_FillNew, eax, ecx, edx)
AwardEntry* EntryRange_FillEnd(AwardEntry* room, Size count, const AwardEntry* value) { return FillRangeNew(room, count, *value); }
REPLACE(0x40A880, 0, EntryRange_FillEnd, edi, esi, edx)

String* StringRange_Copy(const String* first, const String* behind, String* to) { return CopyRange(first, behind, to); }
REPLACE(0x560FF0, 0, StringRange_Copy, s0, s1, s2)
String* StringRange_CopyEach(const String* first, const String* behind, String* to) { return CopyRange(first, behind, to); }
REPLACE(0x561440, 0, StringRange_CopyEach, s0, s1, s2)
String* StringRange_New(const String* first, const String* behind, String* room) { return CopyRangeNew(first, behind, room); }
REPLACE(0x561A90, 0, StringRange_New, s0, s1, s2)
String* StringRange_NewEnd(const String* first, const String* behind, String* room) { return CopyRangeNew(first, behind, room); }
REPLACE(0x561040, 12, StringRange_NewEnd, s0, s1, s2)
String* StringRange_Move(String* first, String* behind, String* room) { return MoveRangeNew(first, behind, room); }
REPLACE(0x529E60, 0, StringRange_Move, ecx, s0, s1)
String* StringRange_MoveUp(String* first, String* behind, String* room) { return MoveRangeNew(first, behind, room); }
REPLACE(0x529CC0, 8, StringRange_MoveUp, s0, s1, edx)
String* StringRange_SwapBack(String* first, String* behind, String* toBehind) { return CopyRangeBack(first, behind, toBehind); }
REPLACE(0x529F80, 0, StringRange_SwapBack, s0, ecx, eax)
String* StringRange_SwapUp(String* first, String* behind, String* toBehind) { return CopyRangeBack(first, behind, toBehind); }
REPLACE(0x529D10, 0, StringRange_SwapUp, ebx, eax, edi)
void StringRange_Fill(String* first, String* behind, const String* value) { FillRange(first, behind, *value); }
REPLACE_VOID(0x529CF0, 0, StringRange_Fill, eax, edi, ebx)
void StringRange_FillNew(String* room, Size count, const String* value) { FillRangeNew(room, count, *value); }
REPLACE_VOID(0x529D70, 0, StringRange_FillNew, s0, ecx, s1)
String* StringRange_FillEnd(String* room, Size count, const String* value) { return FillRangeNew(room, count, *value); }
REPLACE(0x529890, 0, StringRange_FillEnd, edi, esi, edx)
void StringRange_Destroy(String* first, String* behind) { DestroyRange(first, behind); }
REPLACE_VOID(0x529E10, 0, StringRange_Destroy, eax, edi)
void StringRange_DestroyEnd(String* first, String* behind) { DestroyRange(first, behind); }
REPLACE_VOID(0x529900, 4, StringRange_DestroyEnd, s0, edi)
}  // namespace pvzre::containers
