// The end of the program's record: asks whether the graphics card worked, then deletes all it holds (re/framework_app.md).
#include "framework/containers/container_functions.h"
#include "game_data.h"
#include "framework/app/program_shared.h"
#include "framework/library.h"

namespace pvzre {
using namespace misc;
using namespace windows;
void SexyAppBase_ShutDown(Program* program);
void SexyAppBase_WriteDemoBuffer(Program* program);
void SexyAppBase_WaitForLoadingThread(Program* program);
bool SexyAppBase_RegistryReadBoolean(Program* program, const Text* name, bool* value);
bool SexyAppBase_RegistryWriteBoolean(Program* program, const Text* name, bool value);
bool SexyAppBase_Is3DAccelerationRecommended(Program* program);
bool SexyAppBase_Is3D(Program* program);
void CriticalSection_Destruct(void* section);
namespace {
inline void Dialogs_Empty(void* map) { return Same<void>(containers::IntMap_Clear, map); }
inline void DialogRing_Empty(void* ring) { return Same<void>(containers::AddressList_ClearAgain, ring); }
inline void Shared_Erase(Tree<SharedNode>* map, void* result, void* owner, void* node) { pvzre::containers::SharedImageMap_Erase(reinterpret_cast<containers::SharedImageMap*>(map), reinterpret_cast<containers::SharedImageMap::Place*>(result), containers::PlaceAt<containers::SharedImageMap::Place>(owner, node)); }
inline void Lists_Clear(void* map) { return Same<void>(containers::StringArrayMap_FreeAll, map); }
inline void Reals_Clear(void* map) { return Same<void>(containers::StringDoubleMap_FreeAll, map); }
inline void Numbers_Destruct(void* map) { return Same<void>(containers::GameStringIntMap_Destruct, map); }
inline void Switches_Clear(void* map) { return Same<void>(containers::StringIntMap_FreeAll, map); }
inline void Texts_Clear(void* map) { return Same<void>(containers::WideStringMap_FreeAll, map); }
inline void Marks_Clear(void* ring) { return Same<void>(containers::StringNumberList_FreeAll, ring); }
inline void Files_Destruct(void* map) { return Same<void>(containers::GameNumberMap_Destruct, map); }
inline void LateDeletes_Clear(void* ring) { return Same<void>(containers::AddressList_FreeAll, ring); }
inline void SharedPictures_Clear(void* map) { return Same<void>(containers::SharedImageMap_FreeAll, map); }
inline void Pictures_Clear(void* map) { return Same<void>(containers::NumberSet_FreeAll, map); }
inline void Messages_Clear(void* ring) { return Same<void>(containers::MessageList_FreeAll, ring); }
inline void DialogRing_Clear(void* ring) { return Same<void>(containers::AddressList_FreeAllAgain, ring); }
inline void Dialogs_Clear(void* map) { return Same<void>(containers::IntMap_FreeAll, map); }
constexpr const char* kRegistryName = "Is3D";
constexpr std::uint32_t kListsAt = 0x714;

// A question with yes and no about the graphics card; the game's own texts may replace the two that are here.
int Ask(Program* program, std::uint32_t question, const char* questionName) {
    constexpr int kYesNoQuestion = 0x24;
    LocalText usualHeading("Hardware Acceleration Confirmation"), headingName("HARDWARE_ACCEL_CONFIRMATION"), usualText(GameText(question)), textName(questionName);
    LocalText heading([&](Text* t) { SexyAppBase_GetString(program, t, &headingName, &usualHeading); });
    LocalText maker([&](Text* t) { String_CopyForPath(t, &program->maker); });
    LocalText start([&](Text* t) { String_Concat(t, &maker, " "); });
    LocalText whole([&](Text* t) { String_ConcatText(t, &start, &heading); });
    LocalText text([&](Text* t) { SexyAppBase_GetString(program, t, &textName, &usualText); });
    return Call<int>(kMessageBox, 0, Letters(text), Letters(whole), kYesNoQuestion);
}

void ConfirmCard(Program* program) {
    enum Answer : int { kYes = 6, kNo = 7 };
    bool asked = false;
    if (program->changed3d) {
        bool writes = true, was = false, known;
        {
            LocalText name(kRegistryName);
            known = SexyAppBase_RegistryReadBoolean(program, &name, &was);
        }
        if (!known && !SexyAppBase_Is3DAccelerationRecommended(program)) {
            if (SexyAppBase_Is3D(program)) {
                asked = true;
                const int answer = Ask(program, 0x6FE2E8, "HARDWARE_ACCEL_SWITCHED_ON");
                program->device->is3d = answer == kYes;
                if (answer != kYes) writes = false;
            } else {
                writes = false;
            }
        }
        if (writes) {
            LocalText name(kRegistryName);
            SexyAppBase_RegistryWriteBoolean(program, &name, program->device->is3d);
        }
    }
    const bool endedBadly = GameVariable<const bool>(0x731CC8);
    if (asked || !endedBadly || SexyAppBase_IsScreenSaver(program)) return;
    if (Ask(program, 0x6FE3C0, "HARDWARE_ACCEL_NOT_WORKING") != kNo) return;
    LocalText name(kRegistryName);
    SexyAppBase_RegistryWriteBoolean(program, &name, false);
}

void EndWindow(void*& window) {
    constexpr int kOwnerOfWindow = -21;
    if (!window) return;
    void* const old = window;
    window = nullptr;
    Call<int>(kSetWindowValue, old, kOwnerOfWindow, 0);
    Call<int>(kDestroyWindow, old);
}

void DeleteDialogs(Program* program) {
    constexpr int kRemove = 0x10;
    for (auto* node = program->dialogs.end->left; node != program->dialogs.end; node = NodeBehind(node)) {
        CallVirtual<void>(program->windows, kRemove, node->value);
        Delete(node->value);
    }
    Dialogs_Empty(&program->dialogs);
    DialogRing_Empty(&program->dialogRing);
}
void DeletePictures(Program* program) {
    void*& numbers = GameVariable<void*>(0x731CF0);
    Delete(numbers);
    numbers = nullptr;
    auto& shared = program->sharedPictures;
    for (SharedNode* node = shared.end->left; node != shared.end;) {
        Delete(node->shared.picture);
        SharedNode* const gone = node;
        node = NodeBehind(node);
        struct { void* owner; void* node; } next;
        Shared_Erase(&shared, &next, &shared, gone);
    }
}

// A container of the library: first what it holds, then the block that knows its owner.
void End(void (*clear)(void*), void* container) {
    clear(container);
    Library_Delete(*static_cast<void**>(container));
}
void EndParts(Program* program) {
    End(Lists_Clear, program->all + kListsAt);
    End(Reals_Clear, &program->reals);
    Numbers_Destruct(&program->numbers);
    End(Switches_Clear, &program->switches);
    End(Texts_Clear, &program->texts);
    End(Marks_Clear, &program->marks);
    Files_Destruct(&program->files);
    Buffer_Destruct(&program->recording);
    String_Free(&program->recordingPath);
    String_Free(&program->recordingStart);
    End(LateDeletes_Clear, &program->lateDeletes);
    End(SharedPictures_Clear, &program->sharedPictures);
    End(Pictures_Clear, &program->pictures);
    for (Text* text : {&program->page, &program->version, &program->unknown3B0}) String_Free(text);
    End(Messages_Clear, &program->messages);
    End(DialogRing_Clear, &program->dialogRing);
    End(Dialogs_Clear, &program->dialogs);
    CriticalSection_Destruct(&program->section);
    for (Text* text : {&program->folder, &program->registryKey, &program->title, &program->product, &program->makerFolder, &program->maker}) String_Free(text);
}
}  // namespace

void SexyAppBase_Destruct(Program* program) {
    constexpr int kProgramTable = 0x6FF074, kListenerTable = 0x6FF204, kDeleteResources = 0x2C;
    *reinterpret_cast<int*>(program->all) = kProgramTable;
    *reinterpret_cast<int*>(program->all + 4) = kListenerTable;
    SexyAppBase_ShutDown(program);
    ConfirmCard(program);
    DeleteDialogs(program);
    EndWindow(program->otherWindow);
    Delete(program->windows);
    if (program->resources) CallVirtual<void*>(program->resources, kDeleteResources, 1);
    DeletePictures(program);
    Delete(program->device);
    Delete(program->music);
    Delete(program->sounds);
    EndWindow(program->window);
    SexyAppBase_WaitForLoadingThread(program);
    Call<int>(kDestroyCursor, program->handCursor);
    Call<int>(kDestroyCursor, program->dragCursor);
    GameVariable<Program*>(0x731CDC) = nullptr;
    SexyAppBase_WriteDemoBuffer(program);
    if (program->onlyOneLock) Call<int>(kCloseHandle, program->onlyOneLock);
    for (const std::uint32_t library : {0x731CE0, 0x731CE4, 0x731CE8}) Call<int>(kFreeLibrary, *reinterpret_cast<void**>(library));
    EndParts(program);
}
REPLACE_VOID(0x5CC3F0, 0, SexyAppBase_Destruct, ecx)
}  // namespace pvzre
