#pragma once
// Archives, parsers and resources. See virtual_call.h.
#include <cstdint>
#include "framework/tables/virtual_call.h"

namespace pvzre {
namespace misc { template <class Value, class Key> struct Map; }
struct DataElement;
enum class Encoding : int;
enum class LetterResult : int;
struct FontResource;
namespace windows { struct FoundFile; }
struct ListElement;
struct PackFile;
struct PackSearch;
struct PictureRef;
struct PictureResource;
struct Resource;
struct SoundResource;
struct Text;
struct WideText;
struct XmlElement;

struct ArchiveTable {
    Entry<PackFile*(const char* path, const char* mode)> DefaultOpen;         // 0x0
    Entry<PackFile*(const char* path, const char* mode)> Open;                // 0x4
    Entry<int(PackFile* file)> Close;                                         // 0x8
    Entry<int(PackFile* file, int distance, int origin)> Seek;                // 0xc
    Entry<int(PackFile* file)> Tell;                                          // 0x10
    Entry<int(void* room, int size, int count, PackFile* file)> Read;         // 0x14
    Entry<int(PackFile* file)> ReadChar;                                      // 0x18
    Entry<int(int letter, PackFile* file)> UnreadChar;                        // 0x1c
    Entry<char*(char* room, int letters, PackFile* file)> DefaultReadLine;    // 0x20
    Entry<char*(char* room, int letters, PackFile* file)> ReadLine;           // 0x24
    Entry<int(PackFile* file)> AtEnd;                                         // 0x28
    Entry<PackSearch*(const char* pattern, windows::FoundFile* found)> FindFirstFile;  // 0x2c
    Entry<int(PackSearch* search, windows::FoundFile* found)> FindNextFile;            // 0x30
    Entry<int(PackSearch* search)> FindClose;                                 // 0x34
};

struct ParserTable {
    Entry<void*(int how)> Delete;                       // 0x0
    Entry<void(Encoding encoding)> SetEncoding;         // 0x4
    Entry<bool(const Text* path)> OpenFile;             // 0x8
    Entry<bool()> CloseFile;                            // 0xc
    Entry<bool()> AtEnd;                                // 0x10
    Entry<void(const WideText* text)> SetStringSource;  // 0x14
    Entry<LetterResult(char16_t* letter)> GetChar;      // 0x18
    Entry<bool(const char16_t* letter)> PutChar;        // 0x1c
    Entry<bool(const WideText* text)> PutString;        // 0x20
};

struct XmlParserTable : ParserTable {
    Entry<bool(XmlElement* element)> NextElement;  // 0x24
};

struct CommandParserTable : ParserTable {
    Entry<bool(const Text* message)> Error;               // 0x24
    Entry<DataElement*(const Text* name)> RunCommand;     // 0x28
    Entry<bool(const ListElement* words)> HandleCommand;  // 0x2c
    Entry<bool(const Text* path)> LoadDescriptor;         // 0x30
};

struct ElementTable {
    Entry<void*(int how)> Delete;     // 0x0
    Entry<DataElement*()> Duplicate;  // 0x4
};

struct ResourceManagerTable {
    Entry<bool(XmlElement* element, Resource* resource, misc::Map<Resource*, Text>* map)> ParseCommonResource;  // 0x0
    Entry<bool(XmlElement* element)> ParseSound;                                                 // 0x4
    Entry<bool(XmlElement* element)> ParseImage;                                                 // 0x8
    Entry<bool(XmlElement* element)> ParseFont;                                                  // 0xc
    Entry<bool(XmlElement* element)> ParseSetDefaults;                                           // 0x10
    Entry<bool()> ParseResources;                                                                // 0x14
    Entry<void(const Text* group)> DeleteResources;                                              // 0x18
    Entry<void(misc::Map<Resource*, Text>* map, const Text* group)> DeleteResourcesOfMap;                       // 0x1c
    Entry<bool(PictureResource* resource)> LoadImage;                                            // 0x20
    Entry<bool(FontResource* resource)> LoadFont;                                                // 0x24
    Entry<bool(SoundResource* resource)> LoadSound;                                              // 0x28
    Entry<void*(int how)> Delete;                                                                // 0x2c
    Entry<bool()> LoadNext;                                                                      // 0x30
    Entry<void(Resource* resource)> ResourceLoaded;                                              // 0x34
    Entry<void(const Text* group)> StartLoading;                                                 // 0x38
    Entry<bool(const Text* group)> LoadResources;                                                // 0x3c
    Entry<PictureRef*(PictureRef* result, const Text* id)> GetImageThrow;                        // 0x40
    Entry<int(const Text* id)> GetSoundThrow;                                                    // 0x44
    Entry<void*(const Text* id)> GetFontThrow;                                                   // 0x48
};

struct ResourceTable {
    Entry<void*(int how)> Delete;  // 0x0
    Entry<void()> FreeContents;    // 0x4
};

struct BufferTable {
    Entry<void*(int how)> Delete;  // 0x0
};
}  // namespace pvzre
