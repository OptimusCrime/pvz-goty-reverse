#pragma once
// The files of single players and the list of them (re/user_file.md, re/data_details.md): readers, writers and the sorted tree of records.
#include <cstring>

#include "game/app/app_originals.h"
#include "game/saving/save_shared.h"

namespace pvzre {
// The program's library
ORIGINAL(0x68EAD7, void*, Memory_NewArray, (std::uint32_t size), STACK(0))
ORIGINAL(0x6A00DB, void, Memory_Free, (void* block), STACK(0))
ORIGINAL(0x6A7576, void, Error_Throw, (void* error, std::uint32_t kind), STACK(1) STACK(0))
struct LibraryError { void* table; int rest[2]; };
ORIGINAL(0x6A134B, std::uint32_t, File_Read, (void* to, int size, int count, void* file), STACK(3) STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6A14CA, std::uint32_t, File_Write, (const void* from, int size, int count, void* file), STACK(3) STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6A0FA1, void*, File_Open, (const char* name, const char* way), STACK(1) STACK(0))
ORIGINAL(0x6A102F, int, File_Close, (void* file), STACK(0))
ORIGINAL(0x6A1671, int, File_Seek, (void* file, int to, int from), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6A1893, std::uint32_t, File_Place, (void* file), STACK(0))
ORIGINAL(0x6A1EC4, void, Program_End, (int code), STACK(0))
ORIGINAL(0x6A0E1B, int, Letters_ToNumber, (const char* letters), STACK(0))
ORIGINAL(0x6A0DB3, int, Letters_CompareAnyCase, (const char* first, const char* second), STACK(1) STACK(0))
ORIGINAL(0x421E90, Text*, String_JoinLetters, (Text* result, const Text* first, const char* second), STACK(1) REG(esi, 0) REG(edi, 2))
ORIGINAL(0x405F00, void, String_FromLetters, (Text* text, const char* letters), STACK(1) REG(ecx, 0))
ORIGINAL(0x607010, Text*, Text_FormatName, (Text* result, const char* pattern, const char* name), STACK(2) STACK(1) STACK(0))
// Files of the program
ORIGINAL(0x5D3390, bool, App_WriteBytes, (App* app, const Text* name, const void* bytes, int size), STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x606B90, void, File_MakeFolders, (const Text* name), STACK(0))
ORIGINAL(0x606B20, bool, File_Exists, (const Text* name, int unused), STACK(1) STACK(0))

ORIGINAL(0x523630, void, App_ErrorBox, (const char* words, const char* heading), STACK(1) STACK(0))
inline const char* const g_recoveredName = reinterpret_cast<const char*>(0x6F2E74);
inline const char* const g_copiesFolder = reinterpret_cast<const char*>(0x6F9568);
inline const char* const g_copyPattern = reinterpret_cast<const char*>(0x6F9578);
// What is said when something fails
inline const char* const g_readHeading = reinterpret_cast<const char*>(0x6F2D54);
inline const char* const g_tooShort = reinterpret_cast<const char*>(0x6F2D6C);
inline const char* const g_otherVersion = reinterpret_cast<const char*>(0x6F2D7C);
inline const char* const g_readFailed = reinterpret_cast<const char*>(0x6F2DB4);
inline const char* const g_writeHeading = reinterpret_cast<const char*>(0x6F2DC8);
inline const char* const g_notOpened = reinterpret_cast<const char*>(0x6F2DE0);
inline const char* const g_wrongSize = reinterpret_cast<const char*>(0x6F2DF8);
inline const char* const g_notTheSame = reinterpret_cast<const char*>(0x6F2E10);

// A message; the program ends after it.
inline void Fail(const char* words, const char* heading) {
    constexpr int kWarningSign = 0x30, kMainWindow = 0x374;
    void* window = g_newRecordsApp ? FieldAt<void*>(g_newRecordsApp, kMainWindow) : nullptr;
    if (!window) window = (*reinterpret_cast<void*(__stdcall**)()>(0x6D53DC))();
    (*reinterpret_cast<int(__stdcall**)(void*, const char*, const char*, int)>(0x6D52A4))(window, words, heading, kWarningSign);
    Program_End(0);
}

void DataReader_Read(DataReader* reader, void* to, int count);
void DataReader_ReadString(DataReader* reader, Text* text);
void DataReader_Destruct(DataReader* reader);
void DataWriter_Grow(DataWriter* writer, std::uint32_t size);
void DataWriter_WriteBytes(DataWriter* writer, const void* bytes, int count);  // ours, shared by those below
void DataWriter_WriteNumber(DataWriter* writer, int number);
void DataWriter_WriteShort(DataWriter* writer, int number);
void DataWriter_WriteString(DataWriter* writer, const Text* text);
void FileWriter_Destruct(DataWriter* writer);
PlayerFile* DataWriter_ConstructRead(PlayerFile* file, DataReader* reader);
PlayerFile* DataWriter_ConstructWrite(PlayerFile* file, DataWriter* writer);
void DataWriter_Destruct(PlayerFile* file);
void Player_Reset(Player* player);
void Player_Sync(Player* player, PlayerFile* file);
void Player_SyncSummary(Player* player, PlayerFile* file);
void Player_Load(Player* player, const Text* inCloud);
void Player_DeleteFiles(const Player* player);
Player* Player_CopyFrom(Player* player, const Player* from);
Player* Player_Assign(Player* player, const Player* from);

// A buffer of the framework, a reader of its bytes, a writer into new memory; each is given back at its end.
struct OwnBuffer : SavedFile { OwnBuffer() { Buffer_Construct(this); } ~OwnBuffer() { Buffer_Destruct(this); } };
struct BufferReader : DataReader {
    explicit BufferReader(SavedFile* buffer) : DataReader{g_readerTable, nullptr, nullptr, 0, 0, false} {
        const int length = Buffer_GetLength(buffer);
        at = Buffer_GetData(buffer);
        size = length;
    }
    ~BufferReader() { DataReader_Destruct(this); }
};
struct MemoryWriter : DataWriter {
    static constexpr int kFirstRoom = 32;
    MemoryWriter() : DataWriter{g_writerTable, nullptr, nullptr, 0, 0} {
        Memory_Free(nullptr);
        memory = static_cast<char*>(Memory_NewArray(kFirstRoom));
        room = kFirstRoom;
    }
    ~MemoryWriter() { FileWriter_Destruct(this); }
};
struct OwnPlayerFile : PlayerFile {
    explicit OwnPlayerFile(DataReader* source) { DataWriter_ConstructRead(this, source); }
    explicit OwnPlayerFile(DataWriter* target) { DataWriter_ConstructWrite(this, target); }
    ~OwnPlayerFile() { DataWriter_Destruct(this); }
};
// A place in the folder of the program's own data.
struct DataPath : MadeText {
    explicit DataPath(const char* name) {
        MadeText folder;
        AppData_GetFolder(&folder);
        String_JoinLetters(this, &folder, name);
    }
    DataPath(const char* pattern, int number) {
        MadeText name;
        Text_FormatNumber(&name, pattern, number);
        MadeText folder;
        AppData_GetFolder(&folder);
        String_Join(this, &folder, &name);
    }
};
inline void MakePlayersFolder() {
    MadeText folder;
    AppData_GetFolder(&folder);
    MadeText players;
    String_JoinLetters(&players, &folder, g_playersFolder);
    File_MakeFolders(&players);
}
inline void EraseFile(App* app, const Text* name) { App_EraseFile(app, const_cast<Text*>(name)); }

struct CloudRoom { void* request; int files, room, free; Text folder; };  // the service as the program knows it
inline void WriteToCloud(const Text* name, const DataWriter* writer) {
    const int size = writer->size;
    Cloud_Write(name, &size, writer->memory);
}

// The list: a sorted tree of whole records, by name without looking at case.
enum class NodeColour : std::uint8_t { Red = 0, Black = 1 };
struct PlayerNode { union { char all[0x64C0];
    PlayerNode* left;
    AT(0x4, PlayerNode*, parent);
    AT(0x8, PlayerNode*, right);
    AT(0x10, Text, name);          // the record itself lies at 0x30: PlayerOf
    AT(0x64B8, NodeColour, colour);
    AT(0x64B9, bool, end);
}; };
static_assert(sizeof(PlayerNode) == 0x64C0);
inline Player* PlayerOf(PlayerNode* node) { return reinterpret_cast<Player*>(node->all + 0x30); }
struct PlayerMap { void* own; int unused[5]; PlayerNode* head; std::uint32_t size; };  // head: left the first, right the last, parent the top
struct PlayerPlace { void* own; PlayerNode* node; };                              // a place in it, as the original's library hands it on
struct PlayerPut { PlayerPlace place; bool isNew; };
struct PlayerPair { union { char all[0x64A8];
    Text name;
    AT(0x20, Text, playersName);   // begins the record
}; };
struct PlayerList { void* table; PlayerMap map; int nextNumber, nextUse; };
struct NewPlayer : Player {  // without a name
    NewPlayer() { Name()->capacity = 15; Name()->size = 0; Name()->inside[0] = 0; Player_Reset(this); }
    ~NewPlayer() { if (Name()->capacity >= 16) FreeBlock(Name()->elsewhere); }
    Text* Name() { return reinterpret_cast<Text*>(this); }
};
static_assert(sizeof(PlayerMap) == 0x20 && sizeof(PlayerList) == 0x2C);
inline void* const g_playerListTable = reinterpret_cast<void*>(0x6F2E84);

ORIGINAL(0x473CD0, PlayerMap*, PlayerMap_Construct, (PlayerMap* map), STACK(0))
ORIGINAL(0x4742E0, PlayerPlace*, PlayerMap_EraseRange, (PlayerMap* map, PlayerPlace* after, void* own, PlayerNode* from, void* sameOwn, PlayerNode* to), STACK(5) STACK(4) STACK(3) STACK(2) STACK(1) REG(eax, 0))
ORIGINAL(0x4743C0, PlayerNode*, PlayerMap_LowerBound, (PlayerMap* map, const Text* name), STACK(1) REG(eax, 0))
ORIGINAL(0x4744D0, void, PlayerMap_Next, (PlayerPlace* place), REG(esi, 0))
ORIGINAL(0x473A20, PlayerPair*, PlayerPair_Construct, (PlayerPair* pair, const Text* name, const Player* player), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x473490, PlayerPut*, PlayerMap_Put, (PlayerMap* map, PlayerPut* result, const PlayerPair* pair), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x473D50, PlayerPlace*, PlayerMap_PutNear, (PlayerMap* map, PlayerPlace* result, const PlayerPair* pair, void* own, PlayerNode* guess), STACK(4) STACK(3) STACK(2) STACK(1) REG(ebx, 0))
ORIGINAL(0x474240, void, PlayerTree_RotateRight, (PlayerNode* node, PlayerMap* map), STACK(1) REG(ecx, 0))
ORIGINAL(0x4746C0, bool, String_LessNoCase, (const Text* first, const Text* second), REG(ecx, 0) REG(eax, 1))
void PlayerTree_EraseSubtree(PlayerMap* map, PlayerNode* node);
void PlayerTree_RotateLeft(PlayerNode* node, PlayerMap* map);
void PlayerMap_Free(PlayerMap* map);
void PlayerEntry_Free(PlayerPair* pair);
PlayerPlace* PlayerList_EraseNode(PlayerMap* map, PlayerPlace* after, void* own, PlayerNode* node);
PlayerPlace* PlayerList_Find(PlayerMap* map, PlayerPlace* result, const Text* name);
Player* PlayerList_FindOrAdd(PlayerMap* map, const Text* name);
void PlayerList_Sync(PlayerList* list, PlayerFile* file);
PlayerList* PlayerList_Construct(PlayerList* list);
void PlayerList_Load(PlayerList* list, bool fromDisk);
void PlayerList_SaveToCloud(PlayerList* list);
Player* PlayerList_Nth(PlayerList* list, int number);
Player* PlayerList_First(PlayerList* list);
void PlayerList_Insert(PlayerList* list, const Text* name, const Player* player, const int* number);
void Player_SaveToCloud(Player* player);
void App_AskCloudConflict(App* app);
void PlayerList_Clear471df0(PlayerList* list);
void PlayerList_DropOldest(PlayerList* list);
}  // namespace pvzre
