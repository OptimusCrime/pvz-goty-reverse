#pragma once
// The files of single players and the list of them (re/user_file.md, re/data_details.md): readers, writers and the sorted tree of records.
#include <cstring>

#include "layout.h"
#include "framework/app/recorded.h"
#include "framework/containers/container_functions.h"
#include "framework/texts.h"
#include "game_data.h"
#include "framework/library.h"
#include "framework/misc/text_print.h"
#include "game/app/app_originals.h"
#include "game/saving/save_shared.h"

namespace pvzre {
// The program's library
struct LibraryError { void* table; int rest[2]; };
// Files of the program
void File_MakeFolders(const Text* name);
struct Text; bool File_Exists(const Text* path, bool* maybeIsFolder);

void App_ErrorBox(const char* words, const char* heading);
inline constexpr GameTextAt g_recoveredName{0x6F2E74};
inline constexpr GameTextAt g_copiesFolder{0x6F9568};
inline constexpr GameTextAt g_copyPattern{0x6F9578};
// What is said when something fails
inline constexpr GameTextAt g_readHeading{0x6F2D54};
inline constexpr GameTextAt g_tooShort{0x6F2D6C};
inline constexpr GameTextAt g_otherVersion{0x6F2D7C};
inline constexpr GameTextAt g_readFailed{0x6F2DB4};
inline constexpr GameTextAt g_writeHeading{0x6F2DC8};
inline constexpr GameTextAt g_notOpened{0x6F2DE0};
inline constexpr GameTextAt g_wrongSize{0x6F2DF8};
inline constexpr GameTextAt g_notTheSame{0x6F2E10};

// A message; the program ends after it.
inline void Fail(const char* words, const char* heading) {
    constexpr int kWarningSign = 0x30, kMainWindow = 0x374;
    void* window = g_newRecordsApp ? FieldAt<void*>(g_newRecordsApp, kMainWindow) : nullptr;
    if (!window) window = (GameVariable<void*(__stdcall*)()>(0x6D53DC))();
    (GameVariable<int(__stdcall*)(void*, const char*, const char*, int)>(0x6D52A4))(window, words, heading, kWarningSign);
    Library_Exit(0);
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
        Library_DeleteArray(nullptr);
        memory = static_cast<char*>(Library_NewArray(kFirstRoom));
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
        String_Concat(this, &folder, name);
    }
    DataPath(const char* pattern, int number) {
        MadeText name;
        Text_Format(&name, pattern, number);
        MadeText folder;
        AppData_GetFolder(&folder);
        String_ConcatText(this, &folder, &name);
    }
};
inline void MakePlayersFolder() {
    MadeText folder;
    AppData_GetFolder(&folder);
    MadeText players;
    String_Concat(&players, &folder, g_playersFolder);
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
struct PlayerNode {
    PlayerNode* left;                         // 0x0
    PlayerNode* parent;                       // 0x4
    PlayerNode* right;                        // 0x8
    char unknownC[0x4];
    Text name;                                // 0x10: the record itself lies at 0x30: PlayerOf
    char unknown2C[0x4];
    char record[0x6488];                      // 0x30: a Player
    NodeColour colour;                        // 0x64b8
    bool end;                                 // 0x64b9
    char unknown64BA[0x6];
};
static_assert(In32Bits(sizeof(PlayerNode) == 0x64C0));
inline Player* PlayerOf(PlayerNode* node) { return reinterpret_cast<Player*>(node->record); }
struct PlayerMap { void* own; int unused[5]; PlayerNode* head; std::uint32_t size; };  // head: left the first, right the last, parent the top
struct PlayerPlace { void* own; PlayerNode* node; };                              // a place in it, as the original's library hands it on
struct PlayerPut { PlayerPlace place; bool isNew; };
struct PlayerPair {
    Text name;                                // 0x0
    char unknown1C[0x4];
    Text playersName;                         // 0x20: begins the record
    char unknown3C[0x646c];
};
static_assert(In32Bits(sizeof(PlayerPair) == 0x64a8));
struct PlayerList { void* table; PlayerMap map; int nextNumber, nextUse; };
struct NewPlayer : Player {  // without a name
    NewPlayer() { Name()->capacity = 15; Name()->size = 0; Name()->inside[0] = 0; Player_Reset(this); }
    ~NewPlayer() { if (Name()->capacity >= 16) Library_Delete(Name()->elsewhere); }
    Text* Name() { return reinterpret_cast<Text*>(this); }
};
static_assert(In32Bits(sizeof(PlayerMap) == 0x20 && sizeof(PlayerList) == 0x2C));
inline constexpr GamePlace<void> g_playerListTable{0x6F2E84};

inline PlayerMap* PlayerMap_Construct(PlayerMap* map) { return Same<PlayerMap*>(containers::GamePlayerMap_Construct, map); }
inline PlayerPlace* PlayerMap_EraseRange(PlayerMap* map, PlayerPlace* after, void* own, PlayerNode* from, void* sameOwn, PlayerNode* to) { return reinterpret_cast<PlayerPlace*>(pvzre::containers::GamePlayerMap_EraseRange(reinterpret_cast<containers::PlayerMap*>(map), reinterpret_cast<containers::PlayerMap::Place*>(after), containers::PlaceAt<containers::PlayerMap::Place>(own, from), containers::PlaceAt<containers::PlayerMap::Place>(sameOwn, to))); }
inline PlayerNode* PlayerMap_LowerBound(PlayerMap* map, const Text* name) { return Same<PlayerNode*>(containers::GamePlayerMap_LowerBound, map, name); }
inline void PlayerMap_Next(PlayerPlace* place) { return Same<void>(containers::GamePlayerMap_Next, place); }
inline PlayerPair* PlayerPair_Construct(PlayerPair* pair, const Text* name, const Player* player) { return Same<PlayerPair*>(pvzre::containers::PlayerEntry_Make, pair, name, player); }
inline PlayerPut* PlayerMap_Put(PlayerMap* map, PlayerPut* result, const PlayerPair* pair) { return Same<PlayerPut*>(containers::GamePlayerMap_Add, map, result, pair); }
inline PlayerPlace* PlayerMap_PutNear(PlayerMap* map, PlayerPlace* result, const PlayerPair* pair, void* own, PlayerNode* guess) { return reinterpret_cast<PlayerPlace*>(pvzre::containers::GamePlayerMap_AddNear(reinterpret_cast<containers::PlayerMap*>(map), reinterpret_cast<containers::PlayerMap::Place*>(result), containers::PlaceAt<containers::PlayerMap::Place>(own, guess), reinterpret_cast<const containers::PlayerMap::Value*>(pair))); }
inline void PlayerTree_RotateRight(PlayerNode* node, PlayerMap* map) { return Same<void>(containers::GamePlayerMap_RotateRight, map, node); }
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
