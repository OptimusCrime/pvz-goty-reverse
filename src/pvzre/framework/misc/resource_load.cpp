// Loading what the list of resources names: pictures with their transparency, sounds, fonts (re/resources.md).
#include "framework/containers/container_functions.h"
#include "framework/graphics/graphics_functions.h"
#include "framework/misc/resource_files.h"
#include "game_data.h"
#include "framework/library.h"
#include "framework/misc/resource_shared.h"

namespace pvzre {  // written elsewhere
struct SurfacePicture; SurfacePicture* DDImage_ReadFromCache(const Text* path, const Text* name);
}  // namespace pvzre

namespace pvzre {
using namespace misc;
Text* File_GetFullPath(Text* result, const Text* path);
bool Windows_IsWindows9x();
struct MemoryPicture {                                                                 // as the program draws with it
    void* table; int unused[8]; int width, height; int rows, columns; void* animation; std::uint32_t* bits;
    int more[2]; std::uint32_t options; int more2[2]; char flags[8];
};
bool ResourceManager_LoadAlphaImage(ResourceManager* manager, const PictureResource* resource, MemoryPicture* picture);
bool ResourceManager_LoadAlphaGrid(ResourceManager* manager, const PictureResource* resource, MemoryPicture* picture);
namespace {
constexpr std::uint32_t kPictureFailed = 0x701C9C, kGridSizeWrong = 0x701CB8, kAlphaSizeWrong = 0x701CE8, kCacheName = 0x701D14, kNoSoundPlace = 0x701D1C, kSoundFailed = 0x701D34,
                        kFontNotFound = 0x701D58, kFontFailed = 0x701D70, kBetweenTags = 0x701D88;
constexpr std::uint32_t kWhite = 0xFFFFFF;
constexpr int kSounds = 0x514, kLooksForAlpha = 0x574;                                 // in the program
namespace program { constexpr int ReadPicture = 0x104, SetShared = 0x108, GetShared = 0x10C; }
namespace picture { constexpr int DropBits = 0x50, BitsChanged = 0x64, Finish = 0x68, MakePalette = 0x88, Store = 0xC8; }
namespace sound { constexpr int Load = 0xC, SetVolume = 0x18, SetPan = 0x1C, FreePlace = 0x40; }
namespace font { constexpr int Copy = 0x2C, AddTag = 0x48, Update = 0x58, Store = 0x5C; }
inline void* CachedPicture(const Text* path, const Text* name) { return Same<void*>(DDImage_ReadFromCache, path, name); }
inline void* CachedFont(const Text* path, const Text* name) { return Same<void*>(graphics::ImageFont_ReadFromCache, path, name); }
inline void* Animation_ConstructCopy(void* animation, const void* from) { return Same<void*>(graphics::AnimInfo_Copy, animation, from); }
inline void* WindowsFont_Construct(void* font, const Text* name, int size, bool bold, bool italic, bool underlined) { return Same<void*>(graphics::SysFont_Construct, font, name, size, bold, italic, underlined); }
inline void* PictureFont_Construct(void* font, void* program, const Text* path) { return Same<void*>(graphics::ImageFont_ConstructFromFile, font, program, path); }
inline void* PictureFont_ConstructOld(void* font, void* picture, const Text* path) { return Same<void*>(graphics::ImageFont_ConstructLegacy, font, picture, path); }
inline void LoadedGroups_Add(void* set, void* result, const Text* name) { return Same<void>(containers::GameStringSet_Add, set, result, name); }

template <class T> T& At(void* object, int offset) { return *reinterpret_cast<T*>(static_cast<std::uint8_t*>(object) + offset); }
std::uint8_t* TheProgram() { return GameVariable<std::uint8_t*>(0x731CDC); }

struct LocalPicture : PictureRef {
    LocalPicture() = default;
    LocalPicture(const LocalPicture&) = delete; LocalPicture& operator=(const LocalPicture&) = delete;
    ~LocalPicture() { PictureRef_Release(this); }
};
// A picture from a file, let go of at the end.
struct LocalFilePicture {
    FilePicture* picture;
    explicit LocalFilePicture(const Text* path) : picture(ImageLib_FindImage(path, true)) {}
    LocalFilePicture(const LocalFilePicture&) = delete; LocalFilePicture& operator=(const LocalFilePicture&) = delete;
    ~LocalFilePicture() { Delete(picture); }
};
std::uint32_t WithAlpha(std::uint32_t color, std::uint32_t alpha) { return (color & kWhite) | alpha << 24; }
}  // namespace

// The lowest byte of a second picture as the transparency: the same for every cell of the picture, or for the whole.
bool ResourceManager_LoadAlphaGrid(ResourceManager* manager, const PictureResource* resource, MemoryPicture* picture) {
    const LocalFilePicture file(&resource->alphaGridPath);
    const FilePicture* const alpha = file.picture;
    if (!alpha) return FailWith(manager, kPictureFailed, Letters(resource->alphaGridPath));
    const int rows = resource->rows, columns = resource->columns, width = picture->width / columns, height = picture->height / rows;
    if (alpha->width != width || alpha->height != height) return FailWith(manager, kGridSizeWrong, Letters(resource->path), Letters(resource->alphaGridPath));
    for (int row = 0; row < rows; ++row)
        for (int column = 0; column < columns; ++column) {
            std::uint32_t* line = picture->bits + row * height * picture->width + column * width;
            const std::uint32_t* from = alpha->bits;
            for (int y = 0; y < height; ++y, line += picture->width)
                for (int x = 0; x < width; ++x) line[x] = WithAlpha(line[x], *from++);
        }
    CallVirtual<void>(picture, picture::BitsChanged);
    return true;
}
REPLACE(0x60DA20, 8, ResourceManager_LoadAlphaGrid, ecx, s0, s1)
bool ResourceManager_LoadAlphaImage(ResourceManager* manager, const PictureResource* resource, MemoryPicture* picture) {
    const LocalFilePicture file(&resource->alphaPath);
    const FilePicture* const alpha = file.picture;
    if (!alpha) return FailWith(manager, kPictureFailed, Letters(resource->alphaPath));
    if (alpha->width != picture->width || alpha->height != picture->height) return FailWith(manager, kAlphaSizeWrong, Letters(resource->path), Letters(resource->alphaPath));
    for (int i = 0; i < picture->width * picture->height; ++i) picture->bits[i] = WithAlpha(picture->bits[i], alpha->bits[i]);
    CallVirtual<void>(picture, picture::BitsChanged);
    return true;
}
REPLACE(0x60DD70, 8, ResourceManager_LoadAlphaImage, ecx, s0, s1)

namespace {
enum PictureFlag : int { kOnCard = 0x52, kDropsBits = 0x54, kWantsPalette = 0x55, kKeepsSurface = 0x78, kPalette = 0x70 };  // places in the picture
enum PictureOption : std::uint32_t { kDivides = 1, kBits4444 = 4, kBits8888 = 8 };
// What the list asks for, put on the picture.
void Apply(const PictureResource& resource, MemoryPicture* picture) {
    At<bool>(picture, kDropsBits) = resource.dropsBits;
    if (resource.onCard) {
        CallVirtual<void>(picture, picture::Finish);
        if (!At<bool>(picture, kOnCard)) At<bool>(picture, kKeepsSurface) = At<bool>(picture, kDropsBits) = true;
    }
    if (resource.palette) {
        if (!At<void*>(picture, kPalette)) CallVirtual<bool>(picture, picture::MakePalette);
        else At<bool>(picture, kWantsPalette) = true;
    }
    if (resource.bits4444) picture->options |= kBits4444;
    if (resource.bits8888) picture->options |= kBits8888;
    if (resource.divides) picture->options |= kDivides;
    if (resource.animation[0] != 0) {
        constexpr int kAnimationSize = 0x40;
        picture->animation = Animation_ConstructCopy(Library_New(kAnimationSize), resource.animation);
    }
    picture->rows = resource.rows;
    picture->columns = resource.columns;
    if (At<bool>(picture, kDropsBits)) CallVirtual<void>(picture, picture::DropBits);
}
}  // namespace
bool ResourceManager_LoadImage(ResourceManager* manager, PictureResource* resource) {
    void* cached;
    {
        LocalText name(GameText(kCacheName));
        LocalText path([&](Text* t) { File_GetFullPath(t, &resource->path); });
        cached = CachedPicture(&path, &name);
    }
    if (cached) {
        LocalPicture shared;
        CallVirtual<void*>(TheProgram(), program::SetShared, static_cast<PictureRef*>(&shared), &resource->path, &resource->variant, cached, 0);
        PictureRef_Assign(&resource->picture, &shared);
        CallVirtual<void>(manager, manage::Loaded, resource);
        return true;
    }
    // Slip of the original: whether transparency is looked for beside the file is worked out from the list and then not used; it never is.
    LocalPicture shared;
    std::uint32_t& alphaColor = GameVariable<std::uint32_t>(0x7230DC);
    alphaColor = resource->alphaColor;
    bool& looks = At<bool>(TheProgram(), kLooksForAlpha);
    const bool before = looks;
    looks = false;
    bool isNew;
    CallVirtual<void*>(TheProgram(), program::GetShared, static_cast<PictureRef*>(&shared), &resource->path, &resource->variant, &isNew);
    At<bool>(TheProgram(), kLooksForAlpha) = before;
    alphaColor = kWhite;
    auto* const picture = static_cast<MemoryPicture*>(PictureOf(shared));
    if (!picture) return FailWith(manager, kPictureFailed, Letters(resource->path));
    if (isNew) {
        if (Length(resource->alphaPath) != 0 && !ResourceManager_LoadAlphaImage(manager, resource, picture)) return false;
        if (Length(resource->alphaGridPath) != 0 && !ResourceManager_LoadAlphaGrid(manager, resource, picture)) return false;
    }
    CallVirtual<void>(picture, picture::Finish);
    PictureRef_Assign(&resource->picture, &shared);
    Apply(*resource, picture);
    {
        LocalText name(GameText(kCacheName));
        LocalText path([&](Text* t) { File_GetFullPath(t, &resource->path); });
        CallVirtual<void>(picture, picture::Store, static_cast<Text*>(&path), static_cast<Text*>(&name));
    }
    CallVirtual<void>(manager, manage::Loaded, resource);
    return true;
}
REPLACE(0x60DFE0, 4, ResourceManager_LoadImage, ecx, s0)

bool ResourceManager_LoadSound(ResourceManager* manager, SoundResource* resource) {
    const auto sounds = [&] { return At<void*>(manager->program, kSounds); };
    const int place = CallVirtual<int>(sounds(), sound::FreePlace);
    if (place < 0) return Fail(manager, kNoSoundPlace);
    if (!CallVirtual<bool>(sounds(), sound::Load, place, &resource->path)) return FailWith(manager, kSoundFailed, Letters(resource->path));
    if (resource->volume >= 0) CallVirtual<void>(sounds(), sound::SetVolume, place, resource->volume);
    if (resource->pan != 0) CallVirtual<void>(sounds(), sound::SetPan, place, resource->pan);
    resource->sound = place;
    CallVirtual<void>(manager, manage::Loaded, resource);
    return true;
}
REPLACE(0x60E690, 4, ResourceManager_LoadSound, ecx, s0)

namespace {
constexpr int kPictureFontSize = 0x68, kWindowsFontSize = 0x20;
void* MakeWindowsFont(const FontResource& resource) {
    bool bold = resource.bold, twice = false;  // on old versions of Windows bold letters are drawn twice instead
    if (Windows_IsWindows9x()) {
        twice = bold;
        bold = false;
    }
    void* const made = WindowsFont_Construct(Library_New(kWindowsFontSize), &resource.path, resource.size, bold, resource.italic, resource.underlined);
    constexpr int kShadow = 0x1C, kTwice = 0x1D;
    At<bool>(made, kShadow) = resource.shadow;
    At<bool>(made, kTwice) = twice;
    return made;
}
void AddTags(void* made, const Text& tags) {
    char letters[0x400];
    int length = 0;
    while ((letters[length] = Letters(tags)[length])) ++length;
    const auto between = [](char letter) { for (const char* at = GameText(kBetweenTags); *at; ++at) if (*at == letter) return true; return false; };
    for (char* at = letters;;) {
        while (*at && between(*at)) ++at;
        if (!*at) break;
        char* end = at;
        while (*end && !between(*end)) ++end;
        const bool last = !*end;
        *end = 0;
        LocalText tag(at);
        CallVirtual<bool>(made, font::AddTag, static_cast<Text*>(&tag));
        if (last) break;
        at = end + 1;
    }
    CallVirtual<void>(made, font::Update);
}
}  // namespace
bool ResourceManager_LoadFont(ResourceManager* manager, FontResource* resource) {
    void* made;
    if (resource->ofWindows) made = MakeWindowsFont(*resource);
    else if (Length(resource->picturePath) != 0) {
        void* const picture = CallVirtual<void*>(manager->program, program::ReadPicture, &resource->picturePath, 1);
        if (!picture) return FailWith(manager, kPictureFailed, Letters(resource->picturePath));
        resource->picture = picture;
        made = PictureFont_ConstructOld(Library_New(kPictureFontSize), picture, &resource->path);
    } else if (StartsWith(resource->path, "!ref:")) {  // another font of the list with other tags
        constexpr int kLetters = 5;
        LocalText name([&](Text* t) { String_Part(t, &resource->path, kLetters, kWhole); });
        void* const other = ResourceManager_GetFont(manager, &name);
        if (!other) {
            LocalText error([&](Text* t) { String_ConcatLetters(t, GameText(kFontNotFound), &name); });
            return ResourceManager_Fail(manager, &error);
        }
        made = CallVirtual<void*>(other, font::Copy);
    } else {
        {
            LocalText name(GameText(kCacheName));
            LocalText path([&](Text* t) { File_GetFullPath(t, &resource->path); });
            made = CachedFont(&path, &name);
        }
        if (made) {
            resource->font = made;
            CallVirtual<void>(manager, manage::Loaded, resource);
            return true;
        }
        made = PictureFont_Construct(Library_New(kPictureFontSize), manager->program, &resource->path);
        LocalText name(GameText(kCacheName));
        LocalText path([&](Text* t) { File_GetFullPath(t, &resource->path); });
        CallVirtual<void>(made, font::Store, static_cast<Text*>(&path), static_cast<Text*>(&name));
    }
    const void* const kFont = GameAddress(0x72D370);
    const void* const kPictureFont = GameAddress(0x72D2F0);
    if (void* const withPicture = Library_CastTo(made, 0, kFont, kPictureFont, false)) {
        constexpr int kData = 0x14, kIsReady = 0x88;
        void* const data = At<void*>(withPicture, kData);
        if (!data || !At<bool>(data, kIsReady)) {
            Delete(made);
            return FailWith(manager, kFontFailed, Letters(resource->path));
        }
        if (Length(resource->tags) != 0) AddTags(withPicture, resource->tags);
    }
    resource->font = made;
    CallVirtual<void>(manager, manage::Loaded, resource);
    return true;
}
REPLACE(0x60E870, 4, ResourceManager_LoadFont, ecx, s0)

// One more of the group. False when nothing is left or something is missing.
bool ResourceManager_LoadNext(ResourceManager* manager) {
    if (ResourceManager_HadError(manager) || !manager->list) return false;
    while (manager->next.node != manager->list->end) {
        Resource* const resource = manager->next.node->resource;
        manager->next.node = manager->next.node->next;
        if (resource->madeByProgram) continue;
        switch (resource->kind) {
            case ResourceKind::Picture:
                if (!PictureOf(static_cast<PictureResource*>(resource)->picture)) return CallVirtual<bool>(manager, manage::LoadPicture, resource);
                break;
            case ResourceKind::Sound:
                if (static_cast<SoundResource*>(resource)->sound == kNoSound) return CallVirtual<bool>(manager, manage::LoadSound, resource);
                break;
            case ResourceKind::Font:
                if (!static_cast<FontResource*>(resource)->font) return CallVirtual<bool>(manager, manage::LoadFont, resource);
                break;
        }
    }
    return false;
}
REPLACE(0x60EFF0, 0, ResourceManager_LoadNext, ecx)
void ResourceManager_StartLoading(ResourceManager* manager, const Text* group) {
    String_AssignC(&manager->error, "");
    manager->failed = false;
    String_AssignString(&manager->group, group);
    manager->list = Groups_Named(manager->groups, group);
    manager->next = {manager->list->owner, manager->list->end->next};
}
REPLACE_VOID(0x60F130, 4, ResourceManager_StartLoading, ecx, s0)
bool ResourceManager_LoadResources(ResourceManager* manager, const Text* group) {
    String_AssignC(&manager->error, "");
    manager->failed = false;
    CallVirtual<void>(manager, manage::Start, group);
    while (CallVirtual<bool>(manager, manage::LoadNext)) {}
    if (ResourceManager_HadError(manager)) return false;
    int place[4];
    LoadedGroups_Add(manager->loadedGroups, place, group);
    return true;
}
REPLACE(0x60F1F0, 4, ResourceManager_LoadResources, ecx, s0)
}  // namespace pvzre
