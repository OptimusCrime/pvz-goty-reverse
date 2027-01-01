#pragma once
// What the original keeps in its arrays, as far as moving it around needs to know it.
#include "layout.h"
#include "game_vector.h"

namespace pvzre::containers {
using Byte = std::uint8_t;
using Address = void*;
struct Overlay { void* widget; int priority; };                  // what a widget draws on top of the others, and how far up
struct TexturePiece { void* texture; float right, bottom; };     // one of the parts a picture is cut into for the graphics card
struct AwardEntry { int words[6]; };                             // of the screen with the awards
static_assert(In32Bits(sizeof(Colour) == 16 && sizeof(Overlay) == 8 && sizeof(TexturePiece) == 12 && sizeof(AwardEntry) == 24));

using ByteVector = Vector<Byte>;               using BytePlace = VectorPlace<Byte>;
using LetterVector = Vector<char16_t>;         using LetterPlace = VectorPlace<char16_t>;
using IntVector = Vector<int>;                 using IntPlace = VectorPlace<int>;
using AddressVector = Vector<Address>;         using AddressPlace = VectorPlace<Address>;
using DoubleVector = Vector<double>;           using DoublePlace = VectorPlace<double>;
using OverlayVector = Vector<Overlay>;         using OverlayPlace = VectorPlace<Overlay>;
using PieceVector = Vector<TexturePiece>;      using PiecePlace = VectorPlace<TexturePiece>;
using ColourVector = Vector<Colour>;             using ColourPlace = VectorPlace<Colour>;
using EntryVector = Vector<AwardEntry>;        using EntryPlace = VectorPlace<AwardEntry>;
using StringVector = Vector<String>;           using StringVectorPlace = VectorPlace<String>;
}  // namespace pvzre::containers
