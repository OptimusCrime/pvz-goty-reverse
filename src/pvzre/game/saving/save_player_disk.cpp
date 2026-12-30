// A player's file on the disk or in the service's cloud (re/user_file.md).
#include "game/saving/save_players.h"

namespace pvzre {
void SavedLevel_Upload(const Text* name, const Text* inCloud);

namespace {
constexpr int kSavedModes = 0x4A;  // levels are saved by mode
enum class SeekFrom : int { Start = 0, End = 2 };

// The file is read again and compared: anything else than what was written ends the program.
void CheckWritten(const Text* path, const DataWriter* writer) {
    static constexpr char kReadBytes[] = "rb";
    void* const file = File_Open(Letters(path), kReadBytes);
    if (!file) Fail(g_notOpened, g_writeHeading);
    File_Seek(file, 0, static_cast<int>(SeekFrom::End));
    const std::uint32_t size = File_Place(file);
    File_Seek(file, 0, static_cast<int>(SeekFrom::Start));
    if (size != writer->size) Fail(g_wrongSize, g_writeHeading);
    void* const read = Memory_NewArray(size);
    File_Read(read, 1, size, file);
    File_Close(file);
    if (std::memcmp(read, writer->memory, size) != 0) Fail(g_notTheSame, g_writeHeading);
    Memory_Free(read);
}
}  // namespace

// The name in the cloud may be another than the number says; empty: the number counts.
void Player_Load(Player* player, const Text* inCloud) {
    OwnBuffer buffer;
    DataPath path(g_playerFilePattern, player->number);
    OwnText cloudName(g_noLetters);
    if (String_Compare(inCloud, 0, inCloud->size, g_noLetters, 0) != 0) {
        String_AssignPart(&cloudName, inCloud, 0, -1);
    } else {
        MadeText made;
        String_AssignPart(&cloudName, Text_FormatNumber(&made, g_playerCloudPattern, player->number), 0, -1);
    }
    App* const app = g_newRecordsApp;
    const bool fromCloud = UsesCloud(app);
    if (fromCloud) Cloud_Read(&cloudName, CloudOf(app));
    if (!App_ReadBuffer(g_newRecordsApp, &path, &buffer, false)) return;
    try {
        BufferReader reader(&buffer);
        OwnPlayerFile file(&reader);
        Player_Sync(player, &file);
    } catch (...) {
        App_ErrorBox(g_readFailed, g_readHeading);
        if (fromCloud) EraseFile(app, &path);
        Program_End(0);
    }
    if (fromCloud) EraseFile(app, &path);  // it was only there for a moment
}
REPLACE_VOID(0x470120, 4, Player_Load, s0, ecx)

void Player_Save(Player* player) {
    MemoryWriter writer;
    OwnPlayerFile file(&writer);
    Player_Sync(player, &file);
    MadeText cloudName;
    Text_FormatNumber(&cloudName, g_playerCloudPattern, player->number);
    App* const app = g_newRecordsApp;
    if (UsesCloud(app)) return WriteToCloud(&cloudName, &writer);
    MakePlayersFolder();
    const DataPath path(g_playerFilePattern, player->number);
    App_WriteBytes(g_newRecordsApp, &path, writer.memory, writer.size);
    CheckWritten(&path, &writer);
    if (!NoCloud(app)) App_AskCloudUpload(app);
}
REPLACE_VOID(0x470430, 4, Player_Save, s0)

// With all saved levels.
void Player_DeleteFiles(const Player* player) {
    const DataPath path(g_playerFilePattern, player->number);
    EraseFile(g_newRecordsApp, &path);
    for (int mode = 0; mode < kSavedModes; ++mode) {
        MadeText level;
        App_SavedLevelName(&level, player->number, static_cast<Mode>(mode));
        EraseFile(g_newRecordsApp, &level);
    }
}
REPLACE_VOID(0x470860, 0, Player_DeleteFiles, edi)

// The player and all saved levels move there; nobody looks whether they arrived.
void Player_SaveToCloud(Player* player) {
    MemoryWriter writer;
    OwnPlayerFile file(&writer);
    Player_Sync(player, &file);
    MadeText name;
    Text_FormatNumber(&name, g_playerCloudPattern, player->number);
    WriteToCloud(&name, &writer);
    for (int mode = 0; mode < kSavedModes; ++mode) {
        MadeText level;
        App_SavedLevelName(&level, player->number, static_cast<Mode>(mode));
        MadeText levelInCloud;
        Text_FormatNumbers(&levelInCloud, g_levelFilePattern, player->number, mode);
        SavedLevel_Upload(&level, &levelInCloud);
    }
    Player_DeleteFiles(player);
}
REPLACE_VOID(0x470CD0, 0, Player_SaveToCloud, ecx)

// A plant for the garden, not yet on a place.
void PottedPlant_New(PottedPlant* plant, PlantKind type) {
    std::memset(plant, 0, sizeof(PottedPlant));
    plant->type = type;
    plant->facing = RandomBelow(2);
    plant->wateringsWanted = 3 + RandomBelow(3);
}
REPLACE_VOID(0x470EB0, 4, PottedPlant_New, esi, s0)
}  // namespace pvzre
