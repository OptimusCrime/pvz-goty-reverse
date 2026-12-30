// What F8 shows: whether the card draws, how many pictures and sounds there are, and what they take of its memory (re/framework_widgets.md).
#include "framework/app/program_shared.h"
#include "framework/containers/game_maps.h"

namespace pvzre {
using namespace misc;
using namespace windows;
Text* String_WithThousands(Text* result, int number);
bool SexyAppBase_Is3D(Program* program);
bool SexyAppBase_Is3DAccelerationRecommended(Program* program);
bool SexyAppBase_Is3DAccelerationSupported(Program* program);
namespace {
ORIGINAL(0x607010, Text*, Text_FormatNumber, (Text* result, const char* pattern, int number), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x607010, Text*, Text_FormatWord, (Text* result, const char* pattern, const char* word), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x607010, Text*, Text_FormatWords, (Text* result, const char* pattern, const char* first, const char* second), STACK(3) STACK(2) STACK(1) STACK(0))
ORIGINAL(0x607010, Text*, Text_FormatCount, (Text* result, const char* pattern, int number, const char* word), STACK(3) STACK(2) STACK(1) STACK(0))
constexpr int kInKilobytes = 1024;

struct Texture { union { char all[0x48];
    AT(0x38, int, bytes);  AT(0x44, int, layout);
}; };
struct KnownPicture { union { char all[0x44];
    AT(0x40, Texture*, texture);
}; };
struct LayoutSum { int count, bytes; };
struct CardMemory { std::uint32_t all = 0, free = 0; };

CardMemory AskForMemory(void* directDraw) {
    constexpr std::uint32_t kInCard = 0x4000;
    constexpr int kAvailable = 0x5C;
    CardMemory memory;
    if (directDraw) {
        std::uint32_t kind[4]{kInCard};
        CallLibrary<int>(*static_cast<void**>(directDraw), kAvailable, directDraw, &kind[0], &memory.all, &memory.free);
    }
    return memory;
}

// How many textures there are of each layout, and how large they are together.
class Textures {
public:
    Textures() { layouts_.Construct(); }
    Textures(const Textures&) = delete; Textures& operator=(const Textures&) = delete;
    ~Textures() { layouts_.Destruct(); }
    void Add(const Texture& texture) {
        bytes_ += texture.bytes;
        LayoutSum& sum = Sum(texture.layout);
        ++sum.count;
        sum.bytes += texture.bytes;
    }
    int Bytes() const { return bytes_; }
    LayoutSum& Sum(int layout) { return *static_cast<LayoutSum*>(layouts_.FindOrAdd(layout)); }
private:
    containers::SizeMap layouts_;
    int bytes_ = 0;
};

template <class Make> void AddLine(Text* words, Make make) {
    LocalText line(make);
    String_AppendString(words, &line);
}
void AddLayout(Text* words, Textures* textures, int layout, const char* pattern) {
    const LayoutSum sum = textures->Sum(layout);
    LocalText kilobytes([&](Text* t) { String_WithThousands(t, sum.bytes / kInKilobytes); }), copy([&](Text* t) { String_CopyForPath(t, &kilobytes); });
    AddLine(words, [&](Text* t) { Text_FormatCount(t, pattern, sum.count, Letters(copy)); });
}
void AddCard(Text* words, Program* program) {
    const char* const card = SexyAppBase_Is3DAccelerationRecommended(program) ? "Recommended" : SexyAppBase_Is3DAccelerationSupported(program) ? "Supported" : "Unsupported";
    const char* const isOn = SexyAppBase_Is3D(program) ? "On" : "Off";
    AddLine(words, [&](Text* t) { Text_FormatWords(t, "3D-Mode is %s (3D is %s on this system)\r\n\r\n", isOn, card); });
}
void AddMemory(Text* words, const CardMemory& memory) {
    LocalText all([&](Text* t) { String_WithThousands(t, memory.all / kInKilobytes); }), allCopy([&](Text* t) { String_CopyForPath(t, &all); });
    LocalText used([&](Text* t) { String_WithThousands(t, (memory.all - memory.free) / kInKilobytes); }), usedCopy([&](Text* t) { String_CopyForPath(t, &used); });
    AddLine(words, [&](Text* t) { Text_FormatWords(t, "Video Memory: %s/%s KB\r\n", Letters(usedCopy), Letters(allCopy)); });
}
}  // namespace

void SexyAppBase_ShowDisplayInfo(Program* program) {
    constexpr int kCountSounds = 0x44, kMessage = 0x78;
    enum Layout : int { Alpha8 = 1, Alpha4 = 2, NoAlpha = 4, Colours256 = 8 };
    const CardMemory memory = AskForMemory(program->device->directDraw);
    auto& pictures = reinterpret_cast<containers::NumberSet&>(program->pictures);
    auto place = pictures.Begin();
    Textures textures;
    for (; !place.IsAt(pictures.End()); place.Next())
        if (const Texture* const texture = reinterpret_cast<const KnownPicture*>(*place.Get())->texture) textures.Add(*texture);
    LocalText words;
    AddCard(&words, program);
    AddLine(&words, [&](Text* t) { Text_FormatNumber(t, "Num Images: %d\r\n", program->pictures.count); });
    const int sounds = CallVirtual<int>(program->sounds, kCountSounds);
    AddLine(&words, [&](Text* t) { Text_FormatNumber(t, "Num Sounds: %d\r\n", sounds); });
    AddMemory(&words, memory);
    {
        LocalText kilobytes([&](Text* t) { String_WithThousands(t, textures.Bytes() / kInKilobytes); });
        AddLine(&words, [&](Text* t) { Text_FormatWord(t, "Texture Memory: %s KB\r\n", Letters(kilobytes)); });
    }
    AddLayout(&words, &textures, Alpha8, "A8R8G8B8: %d - %s KB\r\n");
    AddLayout(&words, &textures, Alpha4, "A4R4G4B4: %d - %s KB\r\n");
    AddLayout(&words, &textures, NoAlpha, "R5G6B5: %d - %s KB\r\n");
    AddLayout(&words, &textures, Colours256, "Palette8: %d - %s KB\r\n");
    {
        LocalText heading("Video Stats");
        CallVirtual<int>(program, kMessage, static_cast<Text*>(&words), static_cast<Text*>(&heading), 0);
    }
    program->lastDrawn = Call<std::uint32_t>(kTime);
}
REPLACE_VOID(0x5D8FE0, 0, SexyAppBase_ShowDisplayInfo, ecx)
}  // namespace pvzre
