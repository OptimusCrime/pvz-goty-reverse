// Small pictures with numbers for those who made the game: pictures a second, the place of the pointer, the time left of a recording (re/framework_app.md).
#include "framework/tables/picture_tables.h"
#include "layout.h"
#include "framework/graphics/graphics_functions.h"
#include "framework/graphics/drawing.h"
#include "game_data.h"
#include "framework/app/program_shared.h"
#include "framework/library.h"
#include "framework/misc/text_print.h"

namespace pvzre {  // written elsewhere
struct App; namespace graphics { struct SysFont; SysFont* SysFont_ConstructForApp(SysFont* font, App* program, const Text* name, int points, int letterSet, bool bold, bool slanted, bool underlined); }
struct Stopwatch; double PerfTimer_GetDuration(Stopwatch* watch);
struct Stopwatch; void PerfTimer_Stop(Stopwatch* watch);
struct Stopwatch; void PerfTimer_Start(Stopwatch* watch);
struct ScreenInterface; struct SurfacePicture; SurfacePicture* DDImage_Construct(SurfacePicture* picture, ScreenInterface* screen);
}  // namespace pvzre

namespace pvzre {
using namespace misc;
using namespace windows;
namespace {
struct NumberPicture {
    char unknown0[0x3c];
    int changes;                              // 0x3c
    char unknown40[0x14];
    bool hasTransparent;                      // 0x54
    char unknown55[0x23];
    bool keepsBits;                           // 0x78
    char unknown79[0x73];
};
static_assert(In32Bits(sizeof(NumberPicture) == 0xec));
struct SystemFont {
    char unknown0[0xc];
    int height;                               // 0xc
    char unknown10[0x10];
};
static_assert(In32Bits(sizeof(SystemFont) == 0x20));
inline void SystemFont_Construct(SystemFont* font, Program* program, const Text* face, int points, int script, bool bold, bool italic, bool underlined) { return Same<void>(graphics::SysFont_ConstructForApp, font, program, face, points, script, bold, italic, underlined); }
inline void SystemFont_Destruct(SystemFont* font) { return Same<void>(graphics::SysFont_Destruct, font); }
inline int Font_GetAscent(SystemFont* font) { return Same<int>(static_cast<int (*)(const graphics::Font*)>(pvzre::graphics::Font_GetAscent), font); }
inline NumberPicture* DrawnPicture_Construct(void* room, DrawDevice* device) { return Same<NumberPicture*>(DDImage_Construct, room, device); }
inline void Colour_FromNumber(Colour* colour, int number) { return Same<void>(graphics::Color_ConstructFromInt, colour, number); }
inline void Timer_Start(void* timer) { return Same<void>(PerfTimer_Start, timer); }
inline void Timer_Stop(void* timer) { return Same<void>(PerfTimer_Stop, timer); }
inline double Timer_Duration(void* timer) { return Same<double>(PerfTimer_GetDuration, timer); }
constexpr int kBlack = 0, kWhite = 0xFFFFFF, kGreen = 0x00FF00, kRed = 0xFF0000;

template <std::uintptr_t Font> void EndSmallFont() { SystemFont_Destruct(reinterpret_cast<SystemFont*>(Font)); }
// Each of the three functions has a font of its own, made when it is first called.
template <std::uintptr_t Font, std::uintptr_t Made, std::uintptr_t AtEnd> SystemFont* SmallFont() {
    constexpr int kPoints = 8, kDefaultScript = 0;
    SystemFont* const font = reinterpret_cast<SystemFont*>(Font);
    std::uint32_t& made = *reinterpret_cast<std::uint32_t*>(Made);
    if (!(made & 1)) {
        made |= 1;
        {
            LocalText face("Tahoma");
            SystemFont_Construct(font, TheProgram(), &face, kPoints, kDefaultScript, false, false, false);
        }
        Library_AtEnd(PLACE_OF(AtEnd, EndSmallFont<Font>));
    }
    return font;
}

NumberPicture* PictureFor(NumberPicture*& kept, SystemFont* font) {
    constexpr int kWidth = 50, kRoomAround = 4;
    if (kept) return kept;
    void* const room = Library_New(sizeof(NumberPicture));
    kept = room ? DrawnPicture_Construct(room, TheProgram()->device) : nullptr;
    CallVirtual(kept, &MemoryPictureTable::Create, kWidth, font->height + kRoomAround);
    CallVirtual(kept, &MemoryPictureTable::SetImageMode, false, false);
    CallVirtual(kept, &MemoryPictureTable::SetVolatile, true);
    kept->hasTransparent = false;
    kept->keepsBits = true;
    CallVirtual<void*>(kept, &MemoryPictureTable::PurgeBits);
    return kept;
}

struct Drawing : LocalGraphics {
    explicit Drawing(NumberPicture* picture) { Graphics_Construct(this, picture); }
    Drawing(const Drawing&) = delete; Drawing& operator=(const Drawing&) = delete;
    ~Drawing() { Graphics_Destruct(this); }
    void Use(int number) {
        Colour colour;
        Colour_FromNumber(&colour, number);
        Graphics_SetColor(this, &colour);
    }
};

// White on black.
void WriteNumbers(NumberPicture* picture, SystemFont* font, const char* pattern, int one, int two = 0, int three = 0) {
    constexpr int kLeft = 2;
    Drawing g(picture);
    Graphics_SetFont(&g, font);
    LocalText words([&](Text* t) { Text_Format(t, pattern, one, two, three); });
    g.Use(kBlack);
    Graphics_FillRect(&g, 0, 0, Image_GetWidth(picture), Image_GetHeight(picture));
    g.Use(kWhite);
    Graphics_DrawString(&g, &words, kLeft, Font_GetAscent(font));
    ++picture->changes;
}

NumberPicture*& PictureOfRate() { return GameVariable<NumberPicture*>(0x731CF0); }  // shared by the rate and the pointer
NumberPicture*& PictureOfTime() { return GameVariable<NumberPicture*>(0x731CF8); }

// A line below the number changes its colour with every picture; half of it when the program leaves time to others.
void DrawBar(NumberPicture* picture, bool odd) {
    constexpr int kThick = 2;
    Drawing g(picture);
    const int width = Image_GetWidth(picture), top = Image_GetHeight(picture) - kThick;
    g.Use(odd ? kRed : kGreen);
    if (TheProgram()->yields) {
        Graphics_FillRect(&g, 0, top, width / 2, kThick);
        g.Use(kBlack);
        Graphics_FillRect(&g, width / 2, top, width / 2, kThick);
    } else {
        Graphics_FillRect(&g, 0, top, width, kThick);
    }
}
}  // namespace

void SexyAppBase_MakeFPSImage() {
    constexpr int kMillisecondsInSecond = 1000;
    int& pictures = GameVariable<int>(0x731318);
    int& rate = GameVariable<int>(0x73131C);
    bool& startsAgain = GameVariable<bool>(0x731CF5);
    void* const timer = GameAddress(0x7E2CE8);
    ++pictures;
    SystemFont* const font = SmallFont<0x7E4FA4, 0x7E4FC4, 0x6D4B20>();
    NumberPicture* const picture = PictureFor(PictureOfRate(), font);
    if (Timer_Duration(timer) >= kMillisecondsInSecond || startsAgain) {
        Timer_Stop(timer);
        if (startsAgain) {
            startsAgain = false;
            rate = 0;
        } else {
            const double all = pictures * kMillisecondsInSecond;
            rate = static_cast<int>(all / Timer_Duration(timer) + 0.5);
        }
        Timer_Start(timer);
        pictures = 0;
        WriteNumbers(picture, font, "FPS: %d", rate);
    }
    DrawBar(picture, pictures % 2 != 0);
}
REPLACE_VOID(0x5D4B60, 0, SexyAppBase_MakeFPSImage, ecx)

void SexyAppBase_MakeMousePosImage(int x, int y) {
    SystemFont* const font = SmallFont<0x7E4F80, 0x7E4FA0, 0x6D4B30>();
    WriteNumbers(PictureFor(PictureOfRate(), font), font, "%d,%d", x, y);
}
REPLACE_VOID(0x5D5000, 0, SexyAppBase_MakeMousePosImage, s0, s1)

void SexyAppBase_MakeDemoTimeImage() {
    constexpr double kEvery = 1000.0;
    constexpr int kMillisecondsInSecond = 1000, kInMinute = 60, kInHour = 3600;
    std::uint32_t& last = GameVariable<std::uint32_t>(0x7E3E98);
    SystemFont* const font = SmallFont<0x7E4F5C, 0x7E4F7C, 0x6D4B40>();
    NumberPicture* const picture = PictureFor(PictureOfTime(), font);
    const std::uint32_t now = Call<std::uint32_t>(kTickCount);
    const Program* const program = TheProgram();
    if (kEvery / program->speed > static_cast<double>(now - last)) return;
    last = now;
    const int seconds = (program->recordedLength - program->updates) * program->stepTime / kMillisecondsInSecond;
    WriteNumbers(picture, font, "%02d:%02d:%02d", seconds / kInHour, seconds / kInMinute % kInMinute, seconds % kInMinute);
}
REPLACE_VOID(0x5D52C0, 0, SexyAppBase_MakeDemoTimeImage, ecx)
}  // namespace pvzre
