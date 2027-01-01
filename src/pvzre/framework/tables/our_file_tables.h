#pragma once
// Files, what reads them, and the list of resources: their tables of functions, made from ours. See own_table.h.
#include "framework/tables/file_tables.h"
#include "framework/tables/own_table.h"

namespace pvzre {
ArchiveTable MakeArchiveTable();
BufferTable MakeBufferTable();
ParserTable MakeEncodingParserTable();
XmlParserTable MakeXmlParserTable();
DeletableTable MakePropertiesParserTable();
ElementTable MakeElementTable();
ElementTable MakeSingleElementTable();
ElementTable MakeListElementTable();
ResourceManagerTable MakeResourceManagerTable();
ResourceTable MakeResourceTable();
ResourceTable MakePictureResourceTable();
ResourceTable MakeSoundResourceTable();
ResourceTable MakeFontResourceTable();
DeletableTable MakeFilePictureTable();

inline constexpr TablePlace<ArchiveTable, MakeArchiveTable> kArchiveTable{0x703744};
inline constexpr TablePlace<BufferTable, MakeBufferTable> kBufferTable{0x701F7C};
inline constexpr TablePlace<ParserTable, MakeEncodingParserTable> kEncodingParserTable{0x701F20};
inline constexpr TablePlace<XmlParserTable, MakeXmlParserTable> kXmlParserTable{0x701F48};
inline constexpr TablePlace<DeletableTable, MakePropertiesParserTable> kPropertiesParserTable{0x701FD4};
inline constexpr TablePlace<ElementTable, MakeElementTable> kElementTable{0x702034};
inline constexpr TablePlace<ElementTable, MakeSingleElementTable> kSingleElementTable{0x702040};
inline constexpr TablePlace<ElementTable, MakeListElementTable> kListElementTable{0x70204C};
inline constexpr TablePlace<ResourceManagerTable, MakeResourceManagerTable> kResourceManagerTable{0x701F84};
inline constexpr TablePlace<ResourceTable, MakeResourceTable> kResourceTable{0x701FF8};
inline constexpr TablePlace<ResourceTable, MakePictureResourceTable> kPictureResourceTable{0x702004};
inline constexpr TablePlace<ResourceTable, MakeSoundResourceTable> kSoundResourceTable{0x702010};
inline constexpr TablePlace<ResourceTable, MakeFontResourceTable> kFontResourceTable{0x70201C};
inline constexpr TablePlace<DeletableTable, MakeFilePictureTable> kFilePictureTable{0x702F30};

void FillFileTables();  // for the program of its own
}  // namespace pvzre
