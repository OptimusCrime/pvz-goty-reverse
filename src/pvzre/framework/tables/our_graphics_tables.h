#pragma once
// Pictures, fonts, paper and the card: their tables of functions, made from ours. See own_table.h.
#include "framework/tables/file_tables.h"
#include "framework/tables/font_tables.h"
#include "framework/tables/own_table.h"
#include "framework/tables/picture_tables.h"

namespace pvzre {
PictureTable MakePictureTable();
MemoryPictureTable MakeMemoryPictureTable();
SurfacePictureTable MakeSurfacePictureTable();
DeletableTable MakeGraphicsTable();
DeletableTable MakeNativeDisplayTable();
DeletableTable MakeCardTable();
DeletableTable MakeDrawingTable();
DeletableTable MakeTesterTable();
DeletableTable MakeTestImageTable();
FontTable MakeFontTable();
FontTable MakeSysFontTable();
ImageFontTable MakeImageFontTable();
CommandParserTable MakeCommandParserTable();
CommandParserTable MakeFontDataTable();
DeletableTable MakeActiveLayerTable();

inline constexpr TablePlace<PictureTable, MakePictureTable> kPictureTable{0x6FDD94};
inline constexpr TablePlace<MemoryPictureTable, MakeMemoryPictureTable> kMemoryPictureTable{0x6FDDDC};
inline constexpr TablePlace<SurfacePictureTable, MakeSurfacePictureTable> kSurfacePictureTable{0x6FDCC4};
inline constexpr TablePlace<DeletableTable, MakeGraphicsTable> kGraphicsTable{0x6FDE84};
inline constexpr TablePlace<DeletableTable, MakeNativeDisplayTable> kNativeDisplayTable{0x6FDCBC};
inline constexpr TablePlace<DeletableTable, MakeCardTable> kCardTable{0x6FDE6C};
inline constexpr TablePlace<DeletableTable, MakeDrawingTable> kDrawingTable{0x6FDE7C};
inline constexpr TablePlace<DeletableTable, MakeTesterTable> kTesterTable{0x6FDE74};
inline constexpr TablePlace<DeletableTable, MakeTestImageTable> kTestImageTable{0x6FDEC0};
inline constexpr TablePlace<FontTable, MakeFontTable> kFontTable{0x6FDED4};
inline constexpr TablePlace<FontTable, MakeSysFontTable> kSysFontTable{0x6FDE8C};
inline constexpr TablePlace<ImageFontTable, MakeImageFontTable> kImageFontTable{0x6FDF4C};
inline constexpr TablePlace<CommandParserTable, MakeCommandParserTable> kCommandParserTable{0x702058};
inline constexpr TablePlace<CommandParserTable, MakeFontDataTable> kFontDataTable{0x6FDF08};
inline constexpr TablePlace<DeletableTable, MakeActiveLayerTable> kActiveLayerTable{0x6FDF40};

void FillGraphicsTables();  // for the program of its own
}  // namespace pvzre
