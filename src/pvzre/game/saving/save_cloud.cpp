// The files that the service keeps, and the move of all players there or back (re/user_file.md, re/screens.md).
#include "framework/tables/program_table.h"
#include "framework/tables/widget_tables.h"
#include "framework/library.h"
#include "framework/misc/text_print.h"
#include "game/saving/save_players.h"

namespace pvzre {
struct Buffer; void Buffer_SetData(Buffer* buffer, const std::uint8_t* from, int count);
inline void Buffer_SetData(SavedFile* file, const void* data, int size) { return Same<void>(static_cast<void (*)(Buffer*, const std::uint8_t*, int)>(pvzre::Buffer_SetData), file, data, size); }
bool Windows_IsVistaOrLater();
Text* File_GetFolder(Text* result, const Text* path, bool withSlash);
Text* String_CopyForPath(Text* result, const Text* from);

namespace {
struct LettersCopy : Text {
    explicit LettersCopy(const char* letters) { String_FromC(this, letters); }
    ~LettersCopy() { if (capacity >= 16) Library_Delete(elsewhere); }
};
void EraseList(App* app) {
    const DataPath path(g_listFile);
    EraseFile(app, &path);
}
}  // namespace

// A copy stays in a folder of its own, whether the service took the file or not.
bool Cloud_Write(const Text* name, const int* size, const void* data) {
    const bool taken = Storage() && CallForeign<bool>(Storage(), kStorageWrite, Letters(name), data, *size);
    {
        MadeText folder;
        AppData_GetFolder(&folder);
        MadeText copies;
        String_Concat(&copies, &folder, g_copiesFolder);
        File_MakeFolders(&copies);
    }
    MadeText path;
    {
        MadeText copy;
        Text_Format(&copy, g_copyPattern, Letters(name));
        MadeText folder;
        AppData_GetFolder(&folder);
        String_ConcatText(&path, &folder, &copy);
    }
    App_WriteBytes(g_newRecordsApp, &path, data, *size);
    return taken;
}
REPLACE(0x498440, 12, Cloud_Write, s0, s1, s2)

// Puts a file of the cloud on the disk under the same name.
bool Cloud_Read(const Text* name, void* cloud) {
    if (!Storage() || !CallForeign<bool>(Storage(), kStorageHas, Letters(name))) return false;
    const int size = CallForeign<int>(Storage(), kStorageSize, Letters(name));
    void* const data = Library_NewArray(size);
    const bool read = CallForeign<int>(Storage(), kStorageRead, Letters(name), data, size) != 0;
    if (read) {
        OwnBuffer buffer;
        Buffer_SetData(&buffer, data, size);
        MadeText path;
        String_ConcatText(&path, &static_cast<CloudRoom*>(cloud)->folder, name);
        if (!Windows_IsVistaOrLater()) {
            MadeText unused;
            File_GetFolder(&unused, &path, false);
        }
        const LettersCopy copy(Letters(&path));
        App_WriteBuffer(g_newRecordsApp, &copy, &buffer);
    }
    Library_DeleteArray(data);
    return read;
}
REPLACE(0x498620, 4, Cloud_Read, edi, s0)

// The name of the file with this number; empty without the service.
Text* Cloud_FileName(Text* result, const int* number) {
    int size = 0;
    if (!Storage()) {
        String_FromC(result, g_noLetters);
        return result;
    }
    const LettersCopy name(CallForeign<const char*>(Storage(), kStorageName, *number, &size));
    MadeText copy;
    String_CopyForPath(&copy, &name);
    String_FromC(result, Letters(&copy));
    return result;
}
REPLACE(0x4987E0, 4, Cloud_FileName, edi, s0)

int PlayerList_CloudRoom(CloudRoom* cloud) {
    cloud->room = cloud->free = 0;
    cloud->files = CallForeign<int>(Storage(), kStorageCount);
    CallForeign<bool>(Storage(), kStorageRoom, &cloud->room, &cloud->free);
    return cloud->files;
}
REPLACE(0x471BB0, 0, PlayerList_CloudRoom, esi)

void App_MoveUsersToCloud(App* app) {
    constexpr int kCloudUpload = 56;
    PlayerList_SaveToCloud(app->players);
    const int count = app->players->map.size;
    for (int i = 0; i < count; ++i)
        if (Player* const player = PlayerList_Nth(app->players, i)) Player_SaveToCloud(player);
    const DataPath path(g_listFile);
    EraseFile(app, &path);
    CloseDialog(app, kCloudUpload);
}
REPLACE_VOID(0x455160, 0, App_MoveUsersToCloud, ebx)

// The players of the cloud count; the files on the disk go.
void App_KeepCloudUsers(App* app) {
    PlayerList_Load(app->players, true);
    const int count = app->players->map.size;
    for (int i = 0; i < count; ++i)
        if (const Player* const player = PlayerList_Nth(app->players, i)) Player_DeleteFiles(player);
    EraseList(app);
}
REPLACE_VOID(0x455260, 0, App_KeepCloudUsers, ebx)

// Files on both sides: which shall stay? Until that is answered with one of them the cloud is not used.
void App_AskCloudConflict(App* app) {
    constexpr int kCloudConflict = 57, kThreeButtons = 3, kKeepDisk = 1000, kKeepCloud = 1001;
    NoCloud(app) = true;
    void* dialog;
    {
        const OwnText foot(g_noLetters);
        MadeText words, heading;
        Text_Translate(&words, "[STEAM_CLOUD_CONFLICT_MESSAGE]");
        Text_Translate(&heading, "[STEAM_CLOUD_UPLOAD_HEADER]");
        dialog = CallVirtual(app, &ProgramTable::ShowDialogText, kCloudConflict, true, &heading, &words, &foot, kThreeButtons);
    }
    struct Named { ButtonWidget* BaseDialog::*button; const char* name; };
    for (const auto& [button, name] : {Named{&BaseDialog::left, "[STEAM_CLOUD_CONFLICT_LOCAL_BUTTON]"}, Named{&BaseDialog::right, "[STEAM_CLOUD_CONFLICT_CLOUD_BUTTON]"}, Named{&BaseDialog::last, "[STEAM_CLOUD_CONFLICT_CANCEL_BUTTON]"}}) {
        MadeText words;
        Text_Translate(&words, name);
        String_AssignPart(&(static_cast<BaseDialog*>(dialog)->*button)->label, &words, 0, -1);
    }
    const int answer = CallVirtual(dialog, &DialogTable::WaitForResult, true);
    if (answer == kKeepDisk) {
        PlayerList_Load(app->players, true);
        App_MoveUsersToCloud(app);
    } else if (answer == kKeepCloud) {
        App_KeepCloudUsers(app);
    } else {
        return;
    }
    NoCloud(app) = false;
}
REPLACE_VOID(0x458C00, 4, App_AskCloudConflict, s0)
}  // namespace pvzre
