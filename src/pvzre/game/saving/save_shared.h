#pragma once
// Files of players and of saved levels (re/user_file.md, re/saved_level.md): what is written, byte by byte, and where it goes.
#include "game/tables.h"
#include "replace.h"

namespace pvzre {
// A run of bits that grows; saved levels are written into one. The two flags behind it are the game's own.
struct SavedFile { union { char all[0x2C];
    AT(0x1C, int, bitsThere);
    AT(0x20, int, bitsRead);
    AT(0x28, bool, failed);
    AT(0x29, bool, reading);       // else it is written
}; };
static_assert(sizeof(SavedFile) == 0x2C);
constexpr std::uint32_t kLevelMark = 0xFEEDDEAD;
constexpr int kLevelVersion = 2;
struct LevelHeader { std::uint32_t mark; int version; std::uint32_t build; };

// The files of players: memory that is read or written, or a file (never used).
struct DataReader { void* table; void* file; char* at; std::uint32_t size, read; bool ownsMemory; };
struct DataWriter { void* table; void* file; char* memory; std::uint32_t size, room; };
struct FileMap { void* own; int unused[5]; void* head; int size; };  // from numbers to records and back; never used
struct NumberList { void* own; int unused[2]; void* first; void* last; void* end; };
struct PlayerFile { union { char all[0x70];
    void* table;         // one of the next two is there
    AT(0x4, DataReader*, reader);
    AT(0x8, DataWriter*, writer);
    AT(0xC, int, version);
    AT(0x10, FileMap, records);
    AT(0x30, FileMap, numbers);
    AT(0x50, NumberList, list);
    AT(0x68, int, nextRecord);
}; };
static_assert(sizeof(DataReader) == 0x18 && sizeof(DataWriter) == 0x14 && sizeof(PlayerFile) == 0x70 && sizeof(FileMap) == 0x20 && sizeof(NumberList) == 0x18);

inline std::uint32_t& g_buildNumber = *reinterpret_cast<std::uint32_t*>(0x7327D0);  // of the date the program was made: files of other builds are refused
inline void**(&g_picturesByNumber)[0x36F] = *reinterpret_cast<void** (*)[0x36F]>(0x725990);
inline char*& g_trailData = *reinterpret_cast<char**>(0x731CB4);                   // by kind, 56 bytes each
inline const char* const g_noLetters = reinterpret_cast<const char*>(0x6EB2E8);
inline const char* const g_levelFilePattern = reinterpret_cast<const char*>(0x6F12CC);    // without a folder, for the cloud
inline const char* const g_playerFilePattern = reinterpret_cast<const char*>(0x6F2D94);
inline const char* const g_playerCloudPattern = reinterpret_cast<const char*>(0x6F2DA8);
inline const char* const g_playersFolder = reinterpret_cast<const char*>(0x6EBCB4);
inline const char* const g_listFile = reinterpret_cast<const char*>(0x6F1320);
inline const char* const g_listCloudFile = reinterpret_cast<const char*>(0x6F2E60);
inline void* const g_readerTable = reinterpret_cast<void*>(0x6EE4F4);
inline void* const g_writerTable = reinterpret_cast<void*>(0x6EE538);
inline void* const g_playerFileTable = reinterpret_cast<void*>(0x6EE530);

ORIGINAL(0x63C200, void, Buffer_Construct, (SavedFile* file), REG(ecx, 0))
ORIGINAL(0x63C260, void, Buffer_Destruct, (SavedFile* file), REG(ecx, 0))
ORIGINAL(0x63CC10, int, Buffer_ReadLong, (SavedFile* file), REG(ecx, 0))
ORIGINAL(0x63C700, void, Buffer_WriteLong, (SavedFile* file, int number), STACK(1) REG(ecx, 0))
ORIGINAL(0x63CDF0, void, Buffer_ReadBytes, (SavedFile* file, void* to, int count), STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x63C840, void, Buffer_WriteBytes, (SavedFile* file, const void* from, int count), STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x63CE80, int, Buffer_GetLength, (SavedFile* file), REG(ecx, 0))
ORIGINAL(0x63CE30, char*, Buffer_GetData, (SavedFile* file), REG(ecx, 0))
ORIGINAL(0x5D3730, bool, App_WriteBuffer, (App* app, const Text* name, SavedFile* file), STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x5D3760, bool, App_ReadBuffer, (App* app, const Text* name, SavedFile* file, bool fromArchive), STACK(3) STACK(2) STACK(1) REG(ecx, 0))
bool Cloud_Write(const Text* name, const int* size, const void* data);
bool Cloud_Read(const Text* name, void* cloud);  // leaves the file on the disk
void App_AskCloudUpload(App* app);

inline bool& NoCloud(App* app) { return *reinterpret_cast<bool*>(reinterpret_cast<char*>(app) + 0xA14); }
inline void* CloudOf(App* app) { return reinterpret_cast<char*>(app) + 0x9E8; }
inline void* Storage() { return (*reinterpret_cast<void* (**)()>(0x6D548C))(); }  // Steam's files; none without Steam
// The storage's functions by their places
constexpr int kStorageWrite = 0x0, kStorageSize = 0x4, kStorageRead = 0x8, kStorageHas = 0xC, kStorageCount = 0x10, kStorageName = 0x14, kStorageRoom = 0x18;
inline bool CloudHasFiles() { return Storage() && CallVirtual<int>(Storage(), kStorageCount) > 0; }
inline bool UsesCloud(App* app) { return CloudHasFiles() && !NoCloud(app); }
inline void ReadyBuffer(SavedFile* file, bool reading) { Buffer_Construct(file); file->failed = false; file->reading = reading; }
}  // namespace pvzre
