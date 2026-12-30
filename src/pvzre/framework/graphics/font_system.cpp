// Fonts of Windows itself: made, copied and measured here; drawing them stays the original's (re/framework_fonts.md).
#include "framework/graphics/graphics_shared.h"

namespace pvzre::graphics {
namespace {
struct SysFont : Font {
    void* handle;
    App* program;
    bool shadowed;
    bool twice;  // drawn again one pixel to the right: a bold look
};
static_assert(sizeof(SysFont) == 0x20);
void* const kSysFontTable = reinterpret_cast<void*>(0x6FDE8C);

// Functions of Windows, by the place where the program keeps their addresses.
enum Windows : std::uintptr_t {
    kGetDC = 0x6D52D0, kReleaseDC = 0x6D52C8, kGetDeviceCaps = 0x6D505C, kMulDiv = 0x6D50D8, kCreateFont = 0x6D5058, kCreateFontIndirect = 0x6D5060,
    kSelectObject = 0x6D5040, kGetTextMetrics = 0x6D5028, kGetObject = 0x6D5030, kDeleteObject = 0x6D503C, kDrawText = 0x6D52D4
};
template <class Result, class... Arguments> Result Call(Windows function, Arguments... arguments) { return CallLibrary<Result>(reinterpret_cast<void*>(function), 0, arguments...); }

// The window's drawing tools for a while, with the font chosen.
class WindowTools {
    static constexpr int kWindow = 0x374;  // of the program
    void* window;
    void* tools;
public:
    explicit WindowTools(App* program) : window(*reinterpret_cast<void**>(reinterpret_cast<char*>(program) + kWindow)), tools(Call<void*>(kGetDC, window)) {}
    ~WindowTools() { Call<int>(kReleaseDC, window, tools); }
    WindowTools(const WindowTools&) = delete;
    WindowTools& operator=(const WindowTools&) = delete;
    void* Get() const { return tools; }
    template <class Do> void With(void* font, Do act) const {
        void* before = Call<void*>(kSelectObject, tools, font);
        act();
        Call<void*>(kSelectObject, tools, before);
    }
};
}  // namespace

// The size in points for the screen's resolution, or for the usual one.
SysFont* SysFont_Init(SysFont* font, App* program, const Text* name, int points, int letterSet, bool bold, bool slanted, bool underlined, bool byScreen) {
    constexpr int kUsualDotsPerInch = 96, kPointsPerInch = 72, kDotsDown = 90, kBold = 700, kNormal = 400, kOutlinesFirst = 4, kSmoothed = 4;
    struct { int height, ascent, rest[12]; } metrics;
    font->program = program;
    {
        const WindowTools tools(program);
        const int dots = byScreen ? Call<int>(kGetDeviceCaps, tools.Get(), kDotsDown) : kUsualDotsPerInch;
        const int height = -Call<int>(kMulDiv, points, dots, kPointsPerInch);
        font->handle = Call<void*>(kCreateFont, height, 0, 0, 0, bold ? kBold : kNormal, static_cast<int>(slanted), static_cast<int>(underlined), 0, letterSet, kOutlinesFirst, 0, kSmoothed, 0, LettersOf(*name));
        tools.With(font->handle, [&] { Call<int>(kGetTextMetrics, tools.Get(), &metrics); });
    }
    font->height = metrics.height;
    font->ascent = metrics.ascent;
    font->shadowed = font->twice = false;
    return font;
}
REPLACE(0x5BAF70, 32, SysFont_Init, ecx, s0, s1, s2, s3, s4, s5, s6, s7)

SysFont* SysFont_Construct(SysFont* font, const Text* name, int points, bool bold, bool slanted, bool underlined) {
    Font_Construct(font);
    font->table = kSysFontTable;
    return SysFont_Init(font, g_newRecordsApp, name, points, 0, bold, slanted, underlined, false);
}
REPLACE(0x5BAEA0, 20, SysFont_Construct, ecx, s0, s1, s2, s3, s4)

SysFont* SysFont_ConstructForApp(SysFont* font, App* program, const Text* name, int points, int letterSet, bool bold, bool slanted, bool underlined) {
    Font_Construct(font);
    font->table = kSysFontTable;
    return SysFont_Init(font, program, name, points, letterSet, bold, slanted, underlined, true);
}
REPLACE(0x5BAF20, 28, SysFont_ConstructForApp, ecx, s0, s1, s2, s3, s4, s5, s6)

// How it is drawn is not copied.
SysFont* SysFont_ConstructCopy(SysFont* font, const SysFont* from) {
    char description[0x3C];
    Font_Construct(font);
    font->table = kSysFontTable;
    Call<int>(kGetObject, from->handle, static_cast<int>(sizeof description), description);
    font->handle = Call<void*>(kCreateFontIndirect, description);
    font->program = from->program;
    font->height = from->height;
    font->ascent = from->ascent;
    font->shadowed = font->twice = false;
    return font;
}
REPLACE(0x5BB090, 4, SysFont_ConstructCopy, ecx, s0)

void SysFont_Destruct(SysFont* font) {
    font->table = kSysFontTable;
    Call<int>(kDeleteObject, font->handle);
    Font_Destruct(font);
}
REPLACE_VOID(0x5BB120, 0, SysFont_Destruct, ecx)

SysFont* SysFont_Delete(SysFont* font, int how) { return DeleteWith(font, how, SysFont_Destruct); }
REPLACE(0x5BAEF0, 4, SysFont_Delete, ecx, s0)

SysFont* SysFont_Duplicate(const SysFont* font) { return SysFont_ConstructCopy(static_cast<SysFont*>(Widget_NewBlock(sizeof(SysFont))), font); }
REPLACE(0x5BBC90, 0, SysFont_Duplicate, ecx)

int SysFont_StringWidth(const SysFont* font, const Text* text) {
    constexpr int kOnlyMeasure = 0x400, kNoUnderlining = 0x800;
    struct { int left, top, right, bottom; } room = {};
    const WindowTools tools(font->program);
    tools.With(font->handle, [&] { Call<int>(kDrawText, tools.Get(), LettersOf(*text), static_cast<int>(text->size), &room, kOnlyMeasure | kNoUnderlining, 0); });
    return room.right;
}
REPLACE(0x5BB150, 4, SysFont_StringWidth, ecx, s0)
}  // namespace pvzre::graphics
