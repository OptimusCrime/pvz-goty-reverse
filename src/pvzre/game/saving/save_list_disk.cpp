// The list of players on the disk and in the cloud (re/user_file.md, re/app_life.md).
#include "framework/tables/virtual_call.h"
#include "framework/library.h"
#include "framework/misc/text_print.h"
#include "game/saving/save_players.h"

namespace pvzre {
int PlayerList_CloudRoom(CloudRoom* cloud);
Text* Cloud_FileName(Text* result, const int* number);

namespace {
constexpr int kListNameLength = 9;
struct ListName : Text {  // the list's file in the cloud
    ListName() { capacity = 15; size = 0; inside[0] = 0; String_AssignLetters(this, g_listCloudFile, kListNameLength); }
    ~ListName() { if (capacity >= 16) Library_Delete(elsewhere); }
};

// Players' files but no list: every file whose name begins like a player's becomes a player with a made-up name.
void RebuildInCloud(App* app) {
    static constexpr char kPlayerFile[] = "user";
    constexpr int kPlayerFileLength = sizeof(kPlayerFile) - 1;
    void* const room = Library_New(sizeof(PlayerList));
    PlayerList* const list = room ? PlayerList_Construct(static_cast<PlayerList*>(room)) : nullptr;
    const int files = PlayerList_CloudRoom(static_cast<CloudRoom*>(CloudOf(app)));
    for (int i = 0; i < files; ++i) {
        MadeText file;
        Cloud_FileName(&file, &i);
        if (String_IndexOf(&file, kPlayerFile, kPlayerFileLength, 0) == -1 || String_Compare(&file, 0, file.size, g_listCloudFile, kListNameLength) == 0) continue;
        MadeText digits;
        String_Part(&digits, &file, kPlayerFileLength, String_IndexOf(&file, ".", 1, 0) - kPlayerFileLength);
        const int number = Library_ToNumber(Letters(&digits));
        NewPlayer player;
        Player_Load(&player, &file);
        MadeText name;
        Text_Format(&name, g_recoveredName, number);
        PlayerList_Insert(list, &name, &player, &number);
    }
    PlayerList_SaveToCloud(list);
    if (list) CallVirtual(list, &DeletableTable::Delete, 1);
}
// Fetches the list into the folder of the disk. True if it is there only for a moment.
bool FetchFromCloud(App* app, const Text* path) {
    const ListName name;
    if (!CloudHasFiles()) return false;
    bool momentary = false;
    if (File_Exists(path, nullptr)) App_AskCloudConflict(app);
    else momentary = true;
    if (NoCloud(app)) return momentary;
    if (!Storage() || !CallForeign<bool>(Storage(), kStorageHas, Letters(&name))) RebuildInCloud(app);
    Cloud_Read(&name, CloudOf(app));
    return true;
}
}  // namespace

void PlayerList_Load(PlayerList* list, bool fromDisk) {
    OwnBuffer buffer;
    const DataPath path(g_listFile);
    App* const app = g_newRecordsApp;
    const bool momentary = !fromDisk && FetchFromCloud(app, &path);
    if (!App_ReadBuffer(g_newRecordsApp, &path, &buffer, false)) return;
    try {
        BufferReader reader(&buffer);
        OwnPlayerFile file(&reader);
        PlayerList_Sync(list, &file);
    } catch (...) {
        PlayerList_Clear471df0(list);
        if (momentary) EraseFile(app, &path);  // and once more below, as the original does
    }
    if (momentary) EraseFile(app, &path);
}
REPLACE_VOID(0x472260, 4, PlayerList_Load, ecx, s0)

void PlayerList_SaveToCloud(PlayerList* list) {
    MemoryWriter writer;
    OwnPlayerFile file(&writer);
    PlayerList_Sync(list, &file);
    const ListName name;
    WriteToCloud(&name, &writer);
}
REPLACE_VOID(0x4726B0, 4, PlayerList_SaveToCloud, s0)

// Unlike a player's file it is not read again.
void PlayerList_Save(PlayerList* list) {
    MemoryWriter writer;
    OwnPlayerFile file(&writer);
    PlayerList_Sync(list, &file);
    const ListName name;
    App* const app = g_newRecordsApp;
    if (UsesCloud(app)) return WriteToCloud(&name, &writer);
    MakePlayersFolder();
    const DataPath path(g_listFile);
    App_WriteBytes(g_newRecordsApp, &path, writer.memory, writer.size);
    if (!NoCloud(app)) App_AskCloudUpload(app);
}
REPLACE_VOID(0x472800, 4, PlayerList_Save, s0)
}  // namespace pvzre
