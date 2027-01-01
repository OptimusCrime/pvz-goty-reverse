#include "framework/tables/our_file_tables.h"

namespace pvzre {
// Defined beside the kinds they belong to. A declaration here that does not fit its function does not link.
enum class Encoding : int;
enum class LetterResult : int;
struct Buffer;
struct DataElement;
struct EncodingParser;
struct FilePicture;
struct FontResource;
struct ListElement;
struct PackFile;
struct PackInterface;
struct PackSearch;
struct PictureRef;
struct PictureResource;
struct PropertiesParser;
struct Resource;
struct ResourceManager;
struct SingleElement;
struct SoundResource;
struct Text;
struct WideText;
struct XmlElement;
struct XmlParser;
namespace misc { template <class Value, class Key> struct Map; }
namespace windows { struct FoundFile; }
PackFile* PakInterface_Open(PackInterface* archives, const char* path, const char* mode);
int PakInterface_Close(PackInterface*, PackFile* file);
int PakInterface_Seek(PackInterface*, PackFile* file, int distance, int origin);
int PakInterface_Tell(PackInterface*, PackFile* file);
int PakInterface_Read(PackInterface*, void* room, int size, int count, PackFile* file);
int PakInterface_ReadChar(PackInterface*, PackFile* file);
int PakInterface_UnreadChar(PackInterface*, int letter, PackFile* file);
char* PakInterface_DefaultReadLine(PackInterface*, char* room, int, PackFile*);
char* PakInterface_ReadLine(PackInterface*, char* room, int letters, PackFile* file);
int PakInterface_AtEnd(PackInterface*, PackFile* file);
PackSearch* PakInterface_FindFirstFile(PackInterface* archives, const char* pattern, windows::FoundFile* found);
int PakInterface_FindNextFile(PackInterface* archives, PackSearch* search, windows::FoundFile* found);
int PakInterface_FindClose(PackInterface*, PackSearch* search);
Buffer* Buffer_Delete(Buffer* buffer, int flags);
EncodingParser* EncodingParser_Delete(EncodingParser* parser, int flags);
void EncodingParser_SetEncoding(EncodingParser* parser, Encoding encoding);
bool EncodingParser_OpenFile(EncodingParser* parser, const Text* path);
bool EncodingParser_CloseFile(EncodingParser* parser);
bool EncodingParser_AtEnd(EncodingParser* parser);
void EncodingParser_SetStringSource(EncodingParser* parser, const WideText* text);
LetterResult EncodingParser_GetChar(EncodingParser* parser, char16_t* maybeLetter);
bool EncodingParser_PutChar(EncodingParser* parser, const char16_t* letter);
bool EncodingParser_PutString(EncodingParser* parser, const WideText* text);
XmlParser* XMLParser_Delete(XmlParser* parser, int flags);
bool XMLParser_OpenFile(XmlParser* parser, const Text* path);
void XMLParser_SetStringSource(XmlParser* parser, const WideText* text);
bool XMLParser_NextElement(XmlParser* parser, XmlElement* element);
PropertiesParser* PropertiesParser_Delete(PropertiesParser* parser, int flags);
DataElement* DataElement_Delete(DataElement* element, int flags);
SingleElement* SingleDataElement_Delete(SingleElement* element, int flags);
SingleElement* SingleDataElement_Duplicate(SingleElement* element);
ListElement* ListDataElement_Delete(ListElement* list, int flags);
ListElement* ListDataElement_Duplicate(ListElement* list);
bool ResourceManager_ParseCommonResource(ResourceManager* manager, XmlElement* element, Resource* resource, misc::Map<Resource*, Text>* map);
bool ResourceManager_ParseSound(ResourceManager* manager, XmlElement* element);
bool ResourceManager_ParseImage(ResourceManager* manager, XmlElement* element);
bool ResourceManager_ParseFont(ResourceManager* manager, XmlElement* element);
bool ResourceManager_ParseSetDefaults(ResourceManager* manager, XmlElement* element);
bool ResourceManager_ParseResources(ResourceManager* manager);
void ResourceManager_DeleteResources(ResourceManager* manager, const Text* group);
void ResourceManager_DeleteResourcesOfMap(ResourceManager*, misc::Map<Resource*, Text>* map, const Text* group);
bool ResourceManager_LoadImage(ResourceManager* manager, PictureResource* resource);
bool ResourceManager_LoadFont(ResourceManager* manager, FontResource* resource);
bool ResourceManager_LoadSound(ResourceManager* manager, SoundResource* resource);
ResourceManager* ResourceManager_Delete(ResourceManager* manager, int flags);
bool ResourceManager_LoadNext(ResourceManager* manager);
void ResourceManager_StartLoading(ResourceManager* manager, const Text* group);
bool ResourceManager_LoadResources(ResourceManager* manager, const Text* group);
PictureRef* ResourceManager_GetImageThrow(ResourceManager* manager, PictureRef* result, const Text* id);
int ResourceManager_GetSoundThrow(ResourceManager* manager, const Text* id);
void* ResourceManager_GetFontThrow(ResourceManager* manager, const Text* id);
void ResourceManager_FreeImageRes(PictureResource* picture);
SoundResource* ResourceManager_DeleteSoundRes(SoundResource* sound, int flags);
void ResourceManager_FreeSoundRes(SoundResource* sound);
FontResource* ResourceManager_DeleteFontRes(FontResource* font, int flags);
void ResourceManager_FreeFontRes(FontResource* font);
FilePicture* ImageLib_DeleteImage(FilePicture* picture, int flags);
namespace definitions {
Resource* ResourceRecord_Delete(Resource* record, int how);
PictureResource* PictureRecord_Delete(PictureResource* record, int how);
}  // namespace definitions

ArchiveTable MakeArchiveTable() {
    ArchiveTable table{};
    table.DefaultOpen = DoesNothing;
    table.Open = Ours<PakInterface_Open>;
    table.Close = Ours<PakInterface_Close>;
    table.Seek = Ours<PakInterface_Seek>;
    table.Tell = Ours<PakInterface_Tell>;
    table.Read = Ours<PakInterface_Read>;
    table.ReadChar = Ours<PakInterface_ReadChar>;
    table.UnreadChar = Ours<PakInterface_UnreadChar>;
    table.DefaultReadLine = Ours<PakInterface_DefaultReadLine>;
    table.ReadLine = Ours<PakInterface_ReadLine>;
    table.AtEnd = Ours<PakInterface_AtEnd>;
    table.FindFirstFile = Ours<PakInterface_FindFirstFile>;
    table.FindNextFile = Ours<PakInterface_FindNextFile>;
    table.FindClose = Ours<PakInterface_FindClose>;
    return table;
}

BufferTable MakeBufferTable() {
    BufferTable table{};
    table.Delete = Ours<Buffer_Delete>;
    return table;
}

ParserTable MakeEncodingParserTable() {
    ParserTable table{};
    table.Delete = Ours<EncodingParser_Delete>;
    table.SetEncoding = Ours<EncodingParser_SetEncoding>;
    table.OpenFile = Ours<EncodingParser_OpenFile>;
    table.CloseFile = Ours<EncodingParser_CloseFile>;
    table.AtEnd = Ours<EncodingParser_AtEnd>;
    table.SetStringSource = Ours<EncodingParser_SetStringSource>;
    table.GetChar = Ours<EncodingParser_GetChar>;
    table.PutChar = Ours<EncodingParser_PutChar>;
    table.PutString = Ours<EncodingParser_PutString>;
    return table;
}

XmlParserTable MakeXmlParserTable() {
    XmlParserTable table{kEncodingParserTable.Ours()};
    table.Delete = Ours<XMLParser_Delete>;
    table.OpenFile = Ours<XMLParser_OpenFile>;
    table.SetStringSource = Ours<XMLParser_SetStringSource>;
    table.NextElement = Ours<XMLParser_NextElement>;
    return table;
}

DeletableTable MakePropertiesParserTable() {
    DeletableTable table{};
    table.Delete = Ours<PropertiesParser_Delete>;
    return table;
}

ElementTable MakeElementTable() {
    ElementTable table{};
    table.Delete = Ours<DataElement_Delete>;
    table.Duplicate = NotThere;
    return table;
}

ElementTable MakeSingleElementTable() {
    ElementTable table = kElementTable.Ours();
    table.Delete = Ours<SingleDataElement_Delete>;
    table.Duplicate = Ours<SingleDataElement_Duplicate>;
    return table;
}

ElementTable MakeListElementTable() {
    ElementTable table = kElementTable.Ours();
    table.Delete = Ours<ListDataElement_Delete>;
    table.Duplicate = Ours<ListDataElement_Duplicate>;
    return table;
}

ResourceManagerTable MakeResourceManagerTable() {
    ResourceManagerTable table{};
    table.ParseCommonResource = Ours<ResourceManager_ParseCommonResource>;
    table.ParseSound = Ours<ResourceManager_ParseSound>;
    table.ParseImage = Ours<ResourceManager_ParseImage>;
    table.ParseFont = Ours<ResourceManager_ParseFont>;
    table.ParseSetDefaults = Ours<ResourceManager_ParseSetDefaults>;
    table.ParseResources = Ours<ResourceManager_ParseResources>;
    table.DeleteResources = Ours<ResourceManager_DeleteResources>;
    table.DeleteResourcesOfMap = Ours<ResourceManager_DeleteResourcesOfMap>;
    table.LoadImage = Ours<ResourceManager_LoadImage>;
    table.LoadFont = Ours<ResourceManager_LoadFont>;
    table.LoadSound = Ours<ResourceManager_LoadSound>;
    table.Delete = Ours<ResourceManager_Delete>;
    table.LoadNext = Ours<ResourceManager_LoadNext>;
    table.ResourceLoaded = DoesNothing;
    table.StartLoading = Ours<ResourceManager_StartLoading>;
    table.LoadResources = Ours<ResourceManager_LoadResources>;
    table.GetImageThrow = Ours<ResourceManager_GetImageThrow>;
    table.GetSoundThrow = Ours<ResourceManager_GetSoundThrow>;
    table.GetFontThrow = Ours<ResourceManager_GetFontThrow>;
    return table;
}

ResourceTable MakeResourceTable() {
    ResourceTable table{};
    table.Delete = Ours<definitions::ResourceRecord_Delete>;
    table.FreeContents = DoesNothing;
    return table;
}

ResourceTable MakePictureResourceTable() {
    ResourceTable table = kResourceTable.Ours();
    table.Delete = Ours<definitions::PictureRecord_Delete>;
    table.FreeContents = Ours<ResourceManager_FreeImageRes>;
    return table;
}

ResourceTable MakeSoundResourceTable() {
    ResourceTable table = kResourceTable.Ours();
    table.Delete = Ours<ResourceManager_DeleteSoundRes>;
    table.FreeContents = Ours<ResourceManager_FreeSoundRes>;
    return table;
}

ResourceTable MakeFontResourceTable() {
    ResourceTable table = kResourceTable.Ours();
    table.Delete = Ours<ResourceManager_DeleteFontRes>;
    table.FreeContents = Ours<ResourceManager_FreeFontRes>;
    return table;
}

DeletableTable MakeFilePictureTable() {
    DeletableTable table{};
    table.Delete = Ours<ImageLib_DeleteImage>;
    return table;
}

void FillFileTables() {
    kArchiveTable.Fill();
    kBufferTable.Fill();
    kEncodingParserTable.Fill();
    kXmlParserTable.Fill();
    kPropertiesParserTable.Fill();
    kElementTable.Fill();
    kSingleElementTable.Fill();
    kListElementTable.Fill();
    kResourceManagerTable.Fill();
    kResourceTable.Fill();
    kPictureResourceTable.Fill();
    kSoundResourceTable.Fill();
    kFontResourceTable.Fill();
    kFilePictureTable.Fill();
}
}  // namespace pvzre
