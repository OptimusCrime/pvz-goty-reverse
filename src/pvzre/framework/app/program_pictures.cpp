// Pictures the program keeps: all of them, the shared ones by name, and the switches of 3D and full screen (re/framework_app.md).
#include "framework/tables/picture_tables.h"
#include "framework/tables/program_table.h"
#include "framework/tables/sound_tables.h"
#include "framework/tables/widget_tables.h"
#include "framework/containers/container_functions.h"
#include "framework/graphics/graphics_functions.h"
#include "framework/misc/resource_files.h"
#include "framework/graphics/drawing.h"
#include "game_data.h"
#include "framework/app/program_shared.h"
#include "framework/library.h"
#include "framework/graphics/blit_surface.h"

namespace pvzre {  // written elsewhere
struct WidgetManager; void WidgetManager_Resize(WidgetManager* manager, const Rect* canvas, const Rect* window);
struct ScreenInterface; struct SurfacePicture; SurfacePicture* DDImage_Construct(SurfacePicture* picture, ScreenInterface* screen);
struct SurfacePicture; SurfacePicture* DDImage_ReadFromCache(const Text* path, const Text* name);
}  // namespace pvzre

namespace pvzre {
using namespace misc;
using namespace windows;
struct Graphics;
struct PictureRef { void* shared; void* own; bool ownsIt; };
struct Area { int x, y, width, height; };
Text* File_GetFullPath(Text* result, const Text* path);
bool SexyAppBase_Is3D(Program* program);
void SexyAppBase_Remove3DData(Program* program, void* picture);
namespace {
struct KeyAndPicture { PictureName name; SharedPicture shared; };
struct AddedShared { void* owner; SharedNode* node; bool isNew; };
struct AddedPicture { void* owner; PictureNode* node; bool isNew; };
struct PictureHere { void* owner; void* node; };
inline void Shared_Add(Tree<SharedNode>* map, AddedShared* result, const KeyAndPicture* pair) { return Same<void>(containers::SharedImageMap_Add, map, result, pair); }
inline void Shared_Erase(Tree<SharedNode>* map, PictureHere* result, void* owner, void* node) { pvzre::containers::SharedImageMap_Erase(reinterpret_cast<containers::SharedImageMap*>(map), reinterpret_cast<containers::SharedImageMap::Place*>(result), containers::PlaceAt<containers::SharedImageMap::Place>(owner, node)); }
inline void Pictures_Add(Tree<PictureNode>* set, AddedPicture* result, void* const* picture) { return Same<void>(containers::NumberSet_Add, set, result, picture); }
inline void Pictures_Find(Tree<PictureNode>* set, PictureHere* result, void* const* picture) { return Same<void>(containers::NumberSet_Find, set, result, picture); }
inline void Pictures_Erase(Tree<PictureNode>* set, PictureHere* result, void* owner, void* node) { pvzre::containers::NumberSet_Erase(reinterpret_cast<containers::NumberSet*>(set), reinterpret_cast<containers::NumberSet::Place*>(result), containers::PlaceAt<containers::NumberSet::Place>(owner, node)); }
inline void PictureRef_ConstructEmpty(PictureRef* ref) { return Same<void>(graphics::SharedImageRef_ConstructEmpty, ref); }
inline void PictureRef_AssignShared(PictureRef* ref, SharedPicture* shared) { return Same<void>(graphics::SharedImageRef_AssignShared, ref, shared); }
inline PictureRef* PictureRef_ConstructCopy(PictureRef* ref, const PictureRef* from) { return Same<PictureRef*>(graphics::SharedImageRef_ConstructCopy, ref, from); }
inline void PictureRef_Release(PictureRef* ref) { return Same<void>(graphics::SharedImageRef_Release, ref); }
inline void* CachedPicture(const Text* path, const Text* name) { return Same<void*>(DDImage_ReadFromCache, path, name); }
inline void* DrawnPicture_Construct(void* room, DrawDevice* device) { return Same<void*>(DDImage_Construct, room, device); }
inline void Image_CopyAttributes(void* picture, const void* from) { return Same<void>(static_cast<void (*)(graphics::Image*, const graphics::Image*)>(pvzre::graphics::Image_CopyAttributes), picture, from); }
inline int Device_Init(DrawDevice* device, void* window, bool inWindow) { return Same<int>(graphics::DDInterface_Init, device, window, inWindow); }
inline void* Device_ScreenPicture(DrawDevice* device) { return Same<void*>(graphics::DDInterface_GetScreenImage, device); }
inline void Device_SetVideoOnly(DrawDevice* device, bool on) { return Same<void>(graphics::DDInterface_SetVideoOnlyDraw, device, on); }
inline void Device_Remove3DData(DrawDevice* device, void* picture) { return Same<void>(graphics::DDInterface_Remove3DData, device, picture); }
inline bool Device_Redraw(DrawDevice* device, const void* clip) { return Same<bool>(graphics::DDInterface_Redraw, device, clip); }
inline Text* Device_ResultToText(Text* result, int answer) { return Same<Text*>(graphics::DDInterface_ResultToText, result, answer); }
inline bool CardCheck_IsGood(struct CardCheck* card) { return Same<bool>(graphics::D3DTester_HasNoErrorText, card); }
inline void WindowManager_Resize(WindowManager* windows, const void* mouse, const void* screen) { return Same<void>(WidgetManager_Resize, windows, mouse, screen); }

void ForEachPicture(const Program* program, Entry<void()> MemoryPictureTable::*entry) {
    for (PictureNode* at = program->pictures.end->left; at != program->pictures.end; at = NodeBehind(at)) CallVirtual(at->picture, entry);
}
void* NewDrawnPicture(Program* program) { return DrawnPicture_Construct(Library_New(sizeof(SurfacePicture)), program->device); }
void ShowNewScreen(Program* program) {
    program->windows->picture = Device_ScreenPicture(program->device);
    CallVirtual(program->windows, &ContainerTable::MarkAllDirty);
}

// The entry for a name and a variant, both in capitals, made if it is new.
struct SharedEntry : PictureRef {
    LocalText name, variant;
    bool isNew;
    SharedEntry(Program* program, const Text* given, const Text* givenVariant) : name([given](Text* t) { String_ToUpper(t, given); }), variant([givenVariant](Text* t) { String_ToUpper(t, givenVariant); }) {
        PictureRef_ConstructEmpty(this);
        const SectionLock lock(&program->device->section);
        AddedShared place;
        {
            LocalText keyName(static_cast<const Text*>(&name)), keyVariant(static_cast<const Text*>(&variant));
            KeyAndPicture pair;
            String_Copy(&pair.name.name, &keyName);
            String_Copy(&pair.name.variant, &keyVariant);
            pair.shared = {};
            Shared_Add(&program->sharedPictures, &place, &pair);
            String_Free(&pair.name.variant);
            String_Free(&pair.name.name);
            isNew = place.isNew;
        }
        PictureRef_AssignShared(this, &place.node->shared);
    }
    SharedEntry(const SharedEntry&) = delete; SharedEntry& operator=(const SharedEntry&) = delete;
    ~SharedEntry() { PictureRef_Release(this); }
    void Put(void* picture) { *static_cast<void**>(shared) = picture; }
};
}  // namespace

void SexyAppBase_AddMemoryImage(Program* program, void* picture) {
    const SectionLock lock(&program->device->section);
    AddedPicture place;
    Pictures_Add(&program->pictures, &place, &picture);
}
REPLACE_VOID(0x5E0C30, 4, SexyAppBase_AddMemoryImage, ecx, s0)
void SexyAppBase_RemoveMemoryImage(Program* program, void* picture) {
    const SectionLock lock(&program->device->section);
    PictureHere place, behind;
    Pictures_Find(&program->pictures, &place, &picture);
    if (place.node != program->pictures.end) Pictures_Erase(&program->pictures, &behind, place.owner, place.node);
    SexyAppBase_Remove3DData(program, picture);
}
REPLACE_VOID(0x5E0CC0, 4, SexyAppBase_RemoveMemoryImage, ecx, s0)
void SexyAppBase_Remove3DData(Program* program, void* picture) {
    if (program->device) Device_Remove3DData(program->device, picture);
}
REPLACE_VOID(0x5E0DD0, 4, SexyAppBase_Remove3DData, ecx, s0)
void SexyAppBase_DeleteNativeImageData(Program* program) { ForEachPicture(program, &MemoryPictureTable::DeleteNativeData); }
REPLACE_VOID(0x5DBD30, 0, SexyAppBase_DeleteNativeImageData, ecx)
void SexyAppBase_DeleteExtraImageData(Program* program) {
    const SectionLock lock(&program->device->section);
    ForEachPicture(program, &MemoryPictureTable::DeleteExtraBuffers);
}
REPLACE_VOID(0x5DBDD0, 0, SexyAppBase_DeleteExtraImageData, ecx)
void SexyAppBase_ReInitImages(Program* program) { ForEachPicture(program, &MemoryPictureTable::ReInit); }
REPLACE_VOID(0x5DBED0, 0, SexyAppBase_ReInitImages, ecx)

PictureRef* SexyAppBase_SetSharedImage(Program* program, PictureRef* result, const Text* name, const Text* variant, void* picture, bool* isNew) {
    SharedEntry entry(program, name, variant);
    if (isNew) *isNew = entry.isNew;
    if (entry.isNew) entry.Put(picture);
    return PictureRef_ConstructCopy(result, &entry);
}
REPLACE(0x5E1260, 20, SexyAppBase_SetSharedImage, ecx, s0, s1, s2, s3, s4)
void SexyAppBase_FreeSharedKey(PictureName* name) {
    String_Free(&name->variant);
    String_Free(&name->name);
}
REPLACE_VOID(0x5E14B0, 0, SexyAppBase_FreeSharedKey, ecx)
// A new one is read from its file; a name that begins with ! gives an empty picture.
PictureRef* SexyAppBase_GetSharedImage(Program* program, PictureRef* result, const Text* name, const Text* variant, bool* isNew) {
    SharedEntry entry(program, name, variant);
    if (isNew) *isNew = entry.isNew;
    if (entry.isNew) entry.Put(Length(*name) != 0 && Letters(*name)[0] == '!' ? NewDrawnPicture(program) : CallVirtual(program, &ProgramTable::GetImage, name, false));
    return PictureRef_ConstructCopy(result, &entry);
}
REPLACE(0x5E14D0, 16, SexyAppBase_GetSharedImage, ecx, s0, s1, s2, s3)
void SexyAppBase_CleanSharedImages(Program* program) {
    const SectionLock lock(&program->device->section);
    if (!program->dropsShared) return;
    Tree<SharedNode>& all = program->sharedPictures;
    for (SharedNode* at = all.end->left; at != all.end;) {
        SharedNode* const next = NodeBehind(at);
        if (at->shared.users == 0) {
            Delete(at->shared.picture);
            PictureHere behind;
            Shared_Erase(&all, &behind, all.owner, at);
        }
        at = next;
    }
    program->dropsShared = false;
}
REPLACE_VOID(0x5E17C0, 0, SexyAppBase_CleanSharedImages, ecx)

void* SexyAppBase_GetImage(Program* program, const Text* path, bool keepsBits) {
    constexpr const char* kName = "GetImage";
    void* cached;
    {
        LocalText name(kName);
        LocalText full([path](Text* t) { File_GetFullPath(t, path); });
        cached = CachedPicture(&full, &name);
    }
    if (cached) return cached;
    auto* const file = ImageLib_FindImage(path, true);
    if (!file) return nullptr;
    void* const made = NewDrawnPicture(program);
    Text* const madePath = reinterpret_cast<Text*>(static_cast<char*>(made) + 8);
    String_AssignString(madePath, path);
    CallVirtual(made, &MemoryPictureTable::SetBits, file->bits, file->width, file->height, keepsBits);
    String_AssignString(madePath, path);
    Delete(file);
    if (program->keepsPictures) {
        LocalText name(kName);
        LocalText full([path](Text* t) { File_GetFullPath(t, path); });
        CallVirtual(made, &SurfacePictureTable::WriteToCache, &full, &name);
    }
    return made;
}
REPLACE(0x5E04E0, 8, SexyAppBase_GetImage, ecx, s0, s1)
void* SexyAppBase_CopyImagePart(Program* program, void* picture, const Area* part) {
    void* const made = NewDrawnPicture(program);
    CallVirtual(made, &MemoryPictureTable::Create, part->width, part->height);
    LocalGraphics g;
    Graphics_Construct(&g, made);
    Graphics_DrawImage(&g, picture, -part->x, -part->y);
    Image_CopyAttributes(made, picture);
    Graphics_Destruct(&g);
    return made;
}
REPLACE(0x5E0720, 8, SexyAppBase_CopyImagePart, ecx, s0, s1)
void* SexyAppBase_CopyImage(Program* program, void* picture) {
    const Area whole{0, 0, Image_GetWidth(picture), Image_GetHeight(picture)};
    return SexyAppBase_CopyImagePart(program, picture, &whole);
}
REPLACE(0x5E0850, 4, SexyAppBase_CopyImage, ecx, s0)

// 3D and the way the program fills the screen.
bool SexyAppBase_Is3D(Program* program) { return program->device->is3d; }
REPLACE(0x5E0E00, 0, SexyAppBase_Is3D, ecx)
bool SexyAppBase_Is3DAccelerationSupported(Program* program) {
    constexpr int kFault = 0x78;  // the card's, as a text
    auto* const card = program->device->card;
    return card && Length(*reinterpret_cast<const Text*>(reinterpret_cast<const char*>(card) + kFault)) == 0;
}
REPLACE(0x5E0E20, 0, SexyAppBase_Is3DAccelerationSupported, ecx)
bool SexyAppBase_Is3DAccelerationRecommended(Program* program) { return program->device->card && CardCheck_IsGood(program->device->card); }
REPLACE(0x5E0E70, 0, SexyAppBase_Is3DAccelerationRecommended, ecx)
int SexyAppBase_InitDDInterface(Program* program) {
    DrawDevice* const device = program->device;
    CallVirtual(program, &ProgramTable::PreDirectDrawHook);
    CallVirtual(program, &ProgramTable::DeleteNativeImageData);
    const int answer = Device_Init(device, program->window, program->inWindow);
    SexyAppBase_DemoSyncRefreshRate(program);
    if (answer != 0) return answer;
    program->area[0] = program->centred ? (program->width - device->width) / 2 : 0;
    program->area[1] = program->centred ? (program->height - device->height) / 2 : 0;
    program->area[2] = device->width;
    program->area[3] = device->height;
    WindowManager_Resize(program->windows, program->area, &device->area);
    CallVirtual(program, &ProgramTable::PostDirectDrawHook);
    return answer;
}
REPLACE(0x5DD450, 0, SexyAppBase_InitDDInterface, ecx)
// Without 3D if the card fails; if that fails too, the program ends with a message.
void SexyAppBase_Set3DAcceleration(Program* program, bool is3d, bool atOnce) {
    if (program->device->is3d == is3d) return;
    program->changed3d = true;
    program->device->is3d = is3d;
    if (!atOnce) return;
    const int answer = SexyAppBase_InitDDInterface(program);
    if (is3d && answer != 0) {
        SexyAppBase_Set3DAcceleration(program, false, atOnce);
        return;
    }
    if (answer != 0) {
        {
            LocalText english("Failed to initialize DirectDraw: "), key("FAILED_INIT_DIRECTDRAW");
            LocalText kind([answer](Text* t) { Device_ResultToText(t, answer); });
            LocalText start([&](Text* t) { String_Concat(t, &kind, GameText(0x6EC86C)); });
            LocalText details([&](Text* t) { String_ConcatText(t, &start, &program->device->error); });
            LocalText shown([&](Text* t) { String_CopyForPath(t, &details); });
            LocalText named([&](Text* t) { SexyAppBase_GetString(program, t, &key, &english); });
            LocalText whole([&](Text* t) { String_ConcatText(t, &named, &shown); });
            CallVirtual(program, &ProgramTable::Popup, &whole);
        }
        SexyAppBase_ExitProgram(program, 1);
    }
    CallVirtual(program, &ProgramTable::ReInitImages);
    ShowNewScreen(program);
}
REPLACE_VOID(0x5E0F50, 8, SexyAppBase_Set3DAcceleration, ecx, s0, s1)
void SexyAppBase_SwitchScreenMode(Program* program, bool windowed, bool is3d, bool evenIfSame) {
    constexpr int kShown = 1, kWithoutFocus = 4;
    if (program->onlyFullScreen) windowed = false;
    if (program->windowed == windowed && !evenIfSame) {
        SexyAppBase_Set3DAcceleration(program, is3d, true);
        return;
    }
    SexyAppBase_Set3DAcceleration(program, is3d, false);
    program->windowed = windowed;
    CallVirtual(program, &ProgramTable::MakeWindow);
    if (program->opensPage) Call<int>(kShowWindow, program->window, kWithoutFocus);
    else {
        Call<int>(kShowWindow, program->window, kShown);
        Call<int>(kToFront, program->window);
    }
    if (program->soundOutput) CallVirtual(program->soundOutput, &SoundManagerTable::SetCooperativeWindow, program->window, program->windowed);
    program->lastDrawn = Call<std::uint32_t>(kTime);
}
REPLACE_VOID(0x5DC200, 12, SexyAppBase_SwitchScreenMode, ecx, s0, s1, s2)
void SexyAppBase_SwitchWindowed(Program* program, bool windowed) { CallVirtual(program, &ProgramTable::SwitchWindowMode, windowed, SexyAppBase_Is3D(program), false); }
REPLACE_VOID(0x5DC310, 4, SexyAppBase_SwitchWindowed, ecx, s0)
void SexyAppBase_SwitchScreenModeAgain(Program* program) { CallVirtual(program, &ProgramTable::SwitchWindowMode, program->windowed, SexyAppBase_Is3D(program), true); }
REPLACE_VOID(0x5DC340, 0, SexyAppBase_SwitchScreenModeAgain, ecx)
void SexyAppBase_SetAlphaDisabled(Program* program, bool off) {
    if (program->alphaOff == off) return;
    program->alphaOff = off;
    Device_SetVideoOnly(program->device, off);
    ShowNewScreen(program);
}
REPLACE_VOID(0x5DC380, 4, SexyAppBase_SetAlphaDisabled, ecx, s0)
void SexyAppBase_SetCursor(Program* program, int cursor) {
    program->cursor = cursor;
    CallVirtual(program, &ProgramTable::UpdatePointer);
}
REPLACE_VOID(0x5E0480, 4, SexyAppBase_SetCursor, ecx, s0)
void SexyAppBase_EnableCustomCursors(Program* program, bool on) {
    program->ownCursors = on;
    CallVirtual(program, &ProgramTable::UpdatePointer);
}
REPLACE_VOID(0x5E04B0, 4, SexyAppBase_EnableCustomCursors, ecx, s0)

// Shows the finished picture. If that fails, drawing is set up again, at most once a second.
void SexyAppBase_Redraw(Program* program, const void* clip) {
    constexpr int kWrongColors = 6, k3dFailed = 7, kIsMinimized = 2;
    constexpr std::uint32_t kPause = 1000;
    static bool& triedAlready = GameVariable<bool>(0x731CF4);
    static std::uint32_t& lastTry = GameVariable<std::uint32_t>(0x7E3E94);
    if (program->drawing || program->ended || GameVariable<const bool>(0x731CCB)) return;
    if (Device_Redraw(program->device, clip)) {
        if (triedAlready) {
            triedAlready = false;
            lastTry = 0;
        }
        ++program->drawn;
        return;
    }
    GameVariable<bool>(0x731CC8) = false;
    if (!triedAlready) triedAlready = true;
    struct { std::uint32_t size, flags, shown, rest[8]; } place{sizeof place};
    Call<int>(kWindowPlace, program->window, &place);
    const std::uint32_t now = Call<std::uint32_t>(kTime);
    const bool mayTry = program->active || (now - lastTry > kPause && program->inWindow);
    if (mayTry && place.shown != kIsMinimized && !program->minimized) {
        program->windows->picture = nullptr;
        lastTry = now;
        const int answer = SexyAppBase_InitDDInterface(program);
        if (program->windowed && answer == kWrongColors) {
            if (!program->active) return;
            CallVirtual(program, &ProgramTable::SwitchWindowed, false);
            program->onlyFullScreen = true;
            return;
        }
        if (answer == k3dFailed) {
            SexyAppBase_Set3DAcceleration(program, false, true);
            return;
        }
        if (answer != 0) return;
        CallVirtual(program, &ProgramTable::ReInitImages);
        ShowNewScreen(program);
        program->lastDrawn = Call<std::uint32_t>(kTime);
    }
    ++program->drawn;
}
REPLACE_VOID(0x5D4950, 4, SexyAppBase_Redraw, ecx, s0)
}  // namespace pvzre
