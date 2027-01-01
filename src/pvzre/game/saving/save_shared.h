#pragma once
// Files of players and of saved levels (re/user_file.md, re/saved_level.md): what is written, byte by byte, and where it goes.
#include "layout.h"
#include "game_data.h"
#include "game/tables.h"
#include "replace.h"

namespace pvzre {
// A run of bits that grows; saved levels are written into one. The two flags behind it are the game's own.
struct SavedFile {
    char unknown0[0x1c];
    int bitsThere;                            // 0x1c
    int bitsRead;                             // 0x20
    char unknown24[0x4];
    bool failed;                              // 0x28
    bool reading;                             // 0x29: else it is written
};
static_assert(sizeof(SavedFile) == 0x2C);
constexpr std::uint32_t kLevelMark = 0xFEEDDEAD;
constexpr int kLevelVersion = 2;
struct LevelHeader { std::uint32_t mark; int version; std::uint32_t build; };

// The files of players: memory that is read or written, or a file (never used).
struct DataReader { void* table; void* file; char* at; std::uint32_t size, read; bool ownsMemory; };
struct DataWriter { void* table; void* file; char* memory; std::uint32_t size, room; };
struct FileMap { void* own; int unused[5]; void* head; int size; };  // from numbers to records and back; never used
struct NumberList { void* own; int unused[2]; void* first; void* last; void* end; };
struct PlayerFile {
    void* table;                              // 0x0: one of the next two is there
    DataReader* reader;                       // 0x4
    DataWriter* writer;                       // 0x8
    int version;                              // 0xc
    FileMap records;                          // 0x10
    FileMap numbers;                          // 0x30
    NumberList list;                          // 0x50
    int nextRecord;                           // 0x68
    char unknown6C[0x4];
};
static_assert(In32Bits(sizeof(DataReader) == 0x18 && sizeof(DataWriter) == 0x14 && sizeof(PlayerFile) == 0x70 && sizeof(FileMap) == 0x20 && sizeof(NumberList) == 0x18));

inline std::uint32_t& g_buildNumber = GameVariable<std::uint32_t>(0x7327D0);  // of the date the program was made: files of other builds are refused
inline void**(&g_picturesByNumber)[0x36F] = GameVariable<void**[0x36F]>(0x725990);
inline char*& g_trailData = GameVariable<char*>(0x731CB4);                   // by kind, 56 bytes each
inline constexpr GameTextAt g_noLetters{0x6EB2E8};
inline constexpr GameTextAt g_levelFilePattern{0x6F12CC};    // without a folder, for the cloud
inline constexpr GameTextAt g_playerFilePattern{0x6F2D94};
inline constexpr GameTextAt g_playerCloudPattern{0x6F2DA8};
inline constexpr GameTextAt g_playersFolder{0x6EBCB4};
inline constexpr GameTextAt g_listFile{0x6F1320};
inline constexpr GameTextAt g_listCloudFile{0x6F2E60};
inline constexpr GamePlace<void> g_readerTable{0x6EE4F4};
inline constexpr GamePlace<void> g_writerTable{0x6EE538};
inline constexpr GamePlace<void> g_playerFileTable{0x6EE530};

struct Buffer; Buffer* Buffer_Construct(Buffer* buffer);
inline void Buffer_Construct(SavedFile* file) { return Same<void>(static_cast<Buffer* (*)(Buffer*)>(pvzre::Buffer_Construct), file); }
struct Buffer; void Buffer_Destruct(Buffer* buffer);
inline void Buffer_Destruct(SavedFile* file) { return Same<void>(static_cast<void (*)(Buffer*)>(pvzre::Buffer_Destruct), file); }
struct Buffer; int Buffer_ReadLong(Buffer* buffer);
inline int Buffer_ReadLong(SavedFile* file) { return Same<int>(static_cast<int (*)(Buffer*)>(pvzre::Buffer_ReadLong), file); }
struct Buffer; void Buffer_WriteLong(Buffer* buffer, std::uint32_t value);
inline void Buffer_WriteLong(SavedFile* file, int number) { return Same<void>(static_cast<void (*)(Buffer*, std::uint32_t)>(pvzre::Buffer_WriteLong), file, number); }
struct Buffer; void Buffer_ReadBytes(Buffer* buffer, std::uint8_t* to, int count);
inline void Buffer_ReadBytes(SavedFile* file, void* to, int count) { return Same<void>(static_cast<void (*)(Buffer*, std::uint8_t*, int)>(pvzre::Buffer_ReadBytes), file, to, count); }
struct Buffer; void Buffer_WriteBytes(Buffer* buffer, const std::uint8_t* from, int count);
inline void Buffer_WriteBytes(SavedFile* file, const void* from, int count) { return Same<void>(static_cast<void (*)(Buffer*, const std::uint8_t*, int)>(pvzre::Buffer_WriteBytes), file, from, count); }
struct Buffer; int Buffer_GetLength(Buffer* buffer);
inline int Buffer_GetLength(SavedFile* file) { return Same<int>(static_cast<int (*)(Buffer*)>(pvzre::Buffer_GetLength), file); }
struct Buffer; std::uint8_t* Buffer_GetData(Buffer* buffer);
inline char* Buffer_GetData(SavedFile* file) { return Same<char*>(static_cast<std::uint8_t* (*)(Buffer*)>(pvzre::Buffer_GetData), file); }
struct Buffer; struct Program; struct Text; bool App_WriteBuffer(Program* program, const Text* path, Buffer* buffer);
inline bool App_WriteBuffer(App* app, const Text* name, SavedFile* file) { return Same<bool>(static_cast<bool (*)(Program*, const Text*, Buffer*)>(pvzre::App_WriteBuffer), app, name, file); }
struct Buffer; struct Program; struct Text; bool App_ReadBuffer(Program* program, const Text* path, Buffer* buffer, bool unrecorded);
inline bool App_ReadBuffer(App* app, const Text* name, SavedFile* file, bool fromArchive) { return Same<bool>(static_cast<bool (*)(Program*, const Text*, Buffer*, bool)>(pvzre::App_ReadBuffer), app, name, file, fromArchive); }
bool Cloud_Write(const Text* name, const int* size, const void* data);
bool Cloud_Read(const Text* name, void* cloud);  // leaves the file on the disk
void App_AskCloudUpload(App* app);

inline bool& NoCloud(App* app) { return *reinterpret_cast<bool*>(reinterpret_cast<char*>(app) + 0xA14); }
inline void* CloudOf(App* app) { return reinterpret_cast<char*>(app) + 0x9E8; }
inline void* Storage() { return (GameVariable<void* (*)()>(0x6D548C))(); }  // Steam's files; none without Steam
// The storage's functions by their places
constexpr int kStorageWrite = 0x0, kStorageSize = 0x4, kStorageRead = 0x8, kStorageHas = 0xC, kStorageCount = 0x10, kStorageName = 0x14, kStorageRoom = 0x18;
inline bool CloudHasFiles() { return Storage() && CallVirtual<int>(Storage(), kStorageCount) > 0; }
inline bool UsesCloud(App* app) { return CloudHasFiles() && !NoCloud(app); }
inline void ReadyBuffer(SavedFile* file, bool reading) { Buffer_Construct(file); file->failed = false; file->reading = reading; }
}  // namespace pvzre
