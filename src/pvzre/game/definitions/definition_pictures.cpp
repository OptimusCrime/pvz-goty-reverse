// The pictures and fonts that definitions name: from the list, or else a file that is found by the beginning of its name (re/resources.md, "Pictures outside the list").
#include "framework/texts.h"
#include "game_data.h"
#include "game/definitions/group_shared.h"

namespace pvzre {  // written elsewhere
struct PictureRef; struct ResourceManager; PictureRef* ResourceManager_GetImage(ResourceManager* manager, PictureRef* result, const Text* id);
struct ResourceManager; void* ResourceManager_GetOrLoadFont(ResourceManager* manager, const Text* id);
}  // namespace pvzre

namespace pvzre {
namespace definitions {
inline void* ResourceManager_GetOrLoadFont(ResourceManager* manager, const Text* name) { return pvzre::ResourceManager_GetOrLoadFont(reinterpret_cast<pvzre::ResourceManager*>(manager), name); }
inline SharedPicture* ResourceManager_GetImage(ResourceManager* manager, SharedPicture* result, const Text* name) { return Same<SharedPicture*>(static_cast<PictureRef* (*)(pvzre::ResourceManager*, PictureRef*, const Text*)>(pvzre::ResourceManager_GetImage), manager, result, name); }

namespace {
struct PictureFolder { const char* start; const char* folder; };
inline const auto& g_pictureFolders = GameVariable<const PictureFolder[4]>(0x729218);
constexpr int kAppLoadPicture = 0x10C;

// The folder and what follows the beginning of the name. As many letters go as the beginning has; whether they are the same is not asked.
void PathIn(const PictureFolder& place, const Text& name, int startLength, Text* path) {
    struct Room { ~Room() { FreeLetters(text); } Text text; } rest;
    String_Part(&rest.text, &name, startLength, static_cast<int>(name.size) - startLength);
    const OwnText folder(place.folder);
    String_ConcatText(path, &folder, &rest.text);
}
void LoadFile(const Text& path, PictureHold* picture) {
    const OwnText noOther(names::emptyText);
    CallVirtual<void*>(&TheApp(), kAppLoadPicture, &picture->shared, &path, &noOther, 0);
}
struct TextOwner {  // a text given by value belongs to the one that gets it
    ~TextOwner() { FreeLetters(text); }
    const Text& text;
};
}  // namespace

// A picture from a file is entered into the list, so that the next one to name it finds it there.
bool Definition_LoadImage(void** picture, Text name) {
    const TextOwner owner{name};
    if (name.size == 0) {
        *picture = nullptr;
        return true;
    }
    PictureHold listed;
    ResourceManager_GetImage(Resources(), &listed.shared, &name);
    if (listed.Get()) {
        *picture = listed.Get();
        return true;
    }
    for (const PictureFolder& place : g_pictureFolders) {
        const int startLength = static_cast<int>(std::strlen(place.start));
        if (startLength >= static_cast<int>(name.size)) continue;
        struct Room { ~Room() { FreeLetters(text); } Text text; } path;
        PathIn(place, name, startLength, &path.text);
        PictureHold loaded;
        LoadFile(path.text, &loaded);
        if (!loaded.Get()) continue;
        Resources_EnterPicture(Resources(), &name, &loaded.shared);
        loaded.Get()->flags |= kNamedByDefinition;
        *picture = loaded.Get();
        return true;
    }
    *picture = nullptr;
    return false;
}
REPLACE(0x4481C0, 0, Definition_LoadImage, s0, s1, s2, s3, s4, s5, s6, s7)

bool Definition_LoadFont(void** font, Text name) {
    const TextOwner owner{name};
    *font = ResourceManager_GetOrLoadFont(Resources(), &name);
    return *font != nullptr;
}
REPLACE(0x448550, 0, Definition_LoadFont, s0, s1, s2, s3, s4, s5, s6, s7)

// A window of the system's, in front of the game's if it has one.
}  // namespace definitions
}  // namespace pvzre
