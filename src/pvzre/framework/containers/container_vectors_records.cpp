// Arrays of small records: colours, overlays, pieces of textures, entries of the award screen.
#include "game_elements.h"

namespace pvzre::containers {
ColourVector* ColourVector_Construct(ColourVector* vector) { vector->Construct(); return vector; }
REPLACE(0x55D790, 0, ColourVector_Construct, ecx)
void ColourVector_Destruct(ColourVector* vector) { vector->Destruct(); }
REPLACE_VOID(0x55D820, 0, ColourVector_Destruct, ecx)
void ColourVector_Free(ColourVector* vector) { vector->Free(); }
REPLACE_VOID(0x55ECE0, 0, ColourVector_Free, ecx)
bool ColourVector_Reserve(ColourVector* vector, Size count) { return vector->Reserve(count); }
REPLACE(0x55EC40, 4, ColourVector_Reserve, ecx, s0)
ColourVector* ColourVector_Assign(ColourVector* vector, const ColourVector* other) { return &vector->Assign(*other); }
REPLACE(0x55D850, 4, ColourVector_Assign, ecx, s0)
void ColourVector_AddLast(ColourVector* vector, const Colour* value) { vector->AddLast(*value); }
REPLACE_VOID(0x55DC30, 4, ColourVector_AddLast, ecx, s0)
ColourPlace* ColourVector_InsertOne(ColourVector* vector, ColourPlace* result, ColourPlace before, const Colour* value) { return vector->InsertOne(result, before, *value); }
REPLACE(0x55DCF0, 16, ColourVector_InsertOne, ecx, s0, s1, s2, s3)
void ColourVector_InsertMany(ColourVector* vector, ColourPlace before, Size count, const Colour* value) { vector->InsertMany(before.at, count, *value); }
REPLACE_VOID(0x55ED80, 16, ColourVector_InsertMany, ecx, s0, s1, s2, s3)
ColourPlace* ColourVector_EraseOne(ColourVector* vector, ColourPlace* result, ColourPlace at) { return vector->EraseOne(result, at.at); }
REPLACE(0x55DD90, 12, ColourVector_EraseOne, ecx, s0, s1, s2)
ColourPlace* ColourVector_Erase(ColourVector* vector, ColourPlace* result, ColourPlace from, ColourPlace to) { return vector->Erase(result, from.at, to.at); }
REPLACE(0x55EB80, 20, ColourVector_Erase, ecx, s0, s1, s2, s3, s4)
void ColourVector_Clear(ColourVector* vector) { vector->Clear(); }
REPLACE_VOID(0x55DE50, 0, ColourVector_Clear, ecx)
void ColourVector_Resize(ColourVector* vector, Size count, Colour value) { vector->Resize(count, value); }
REPLACE_VOID(0x55EA80, 20, ColourVector_Resize, ecx, s0, s1, s2, s3, s4)
Size ColourVector_CountInGame(const ColourVector* vector) { return vector->Count(); }
REPLACE(0x433950, 0, ColourVector_CountInGame, ecx)
Colour* ColourVector_AtInGame(const ColourVector* vector, Size index) { return vector->At(index); }
REPLACE(0x433930, 0, ColourVector_AtInGame, esi, edi)

OverlayVector* OverlayVector_Construct(OverlayVector* vector) { vector->Construct(); return vector; }
REPLACE(0x55D380, 0, OverlayVector_Construct, ecx)
void OverlayVector_Destruct(OverlayVector* vector) { vector->Destruct(); }
REPLACE_VOID(0x55D410, 0, OverlayVector_Destruct, ecx)
void OverlayVector_Free(OverlayVector* vector) { vector->Free(); }
REPLACE_VOID(0x55E760, 0, OverlayVector_Free, ecx)
bool OverlayVector_Reserve(OverlayVector* vector, Size count) { return vector->Reserve(count); }
REPLACE(0x5C1C90, 4, OverlayVector_Reserve, ecx, s0)
void OverlayVector_InsertMany(OverlayVector* vector, OverlayPlace before, Size count, const Overlay* value) { vector->InsertMany(before.at, count, *value); }
REPLACE_VOID(0x55FB60, 16, OverlayVector_InsertMany, ecx, s0, s1, s2, s3)
OverlayPlace* OverlayVector_Erase(OverlayVector* vector, OverlayPlace* result, OverlayPlace from, OverlayPlace to) { return vector->Erase(result, from.at, to.at); }
REPLACE(0x55FAA0, 20, OverlayVector_Erase, ecx, s0, s1, s2, s3, s4)
void OverlayVector_Resize(OverlayVector* vector, Size count, Overlay value) { vector->Resize(count, value); }
REPLACE_VOID(0x55E640, 12, OverlayVector_Resize, ecx, s0, s1, s2)

PieceVector* PieceVector_Construct(PieceVector* vector) { vector->Construct(); return vector; }
REPLACE(0x5BCAE0, 0, PieceVector_Construct, ecx)
void PieceVector_Destruct(PieceVector* vector) { vector->Destruct(); }
REPLACE_VOID(0x5BCB70, 0, PieceVector_Destruct, ecx)
void PieceVector_Free(PieceVector* vector) { vector->Free(); }
REPLACE_VOID(0x5BF340, 0, PieceVector_Free, ecx)
bool PieceVector_Reserve(PieceVector* vector, Size count) { return vector->Reserve(count); }
REPLACE(0x5BF2A0, 4, PieceVector_Reserve, ecx, s0)
TexturePiece* PieceVector_Last(const PieceVector* vector) { PiecePlace place = vector->End(); return place.Advance(-1)->Value(); }
REPLACE(0x5BCBA0, 0, PieceVector_Last, ecx)
void PieceVector_InsertMany(PieceVector* vector, PiecePlace before, Size count, const TexturePiece* value) { vector->InsertMany(before.at, count, *value); }
REPLACE_VOID(0x5C2140, 16, PieceVector_InsertMany, ecx, s0, s1, s2, s3)
PiecePlace* PieceVector_Erase(PieceVector* vector, PiecePlace* result, PiecePlace from, PiecePlace to) { return vector->Erase(result, from.at, to.at); }
REPLACE(0x5BF1E0, 20, PieceVector_Erase, ecx, s0, s1, s2, s3, s4)
void PieceVector_Resize(PieceVector* vector, Size count, TexturePiece value) { vector->Resize(count, value); }
REPLACE_VOID(0x5BF0B0, 16, PieceVector_Resize, ecx, s0, s1, s2, s3)

EntryVector* EntryVector_Construct(EntryVector* vector) { vector->Construct(); return vector; }
REPLACE(0x614EC0, 0, EntryVector_Construct, ecx)
void EntryVector_Free(EntryVector* vector) { vector->Free(); }
REPLACE_VOID(0x619ED0, 0, EntryVector_Free, ecx)
bool EntryVector_Reserve(EntryVector* vector, Size count) { return vector->Reserve(count); }
REPLACE(0x619E30, 4, EntryVector_Reserve, ecx, s0)
void EntryVector_AddLast(EntryVector* vector, const AwardEntry* value) { vector->AddLast(*value); }
REPLACE_VOID(0x40A700, 4, EntryVector_AddLast, edi, s0)
EntryPlace* EntryVector_InsertOne(EntryVector* vector, EntryPlace* result, const AwardEntry* value, EntryPlace before) { return vector->InsertOne(result, before, *value); }
REPLACE(0x40A7B0, 16, EntryVector_InsertOne, eax, s0, s1, s2, s3)
void EntryVector_InsertEntry(EntryVector* vector, const AwardEntry* value, EntryPlace before) { vector->InsertMany(before.at, 1, *value); }
REPLACE_VOID(0x40A8B0, 12, EntryVector_InsertEntry, ecx, s0, s1, s2)
}  // namespace pvzre::containers
