// Fonts of Windows itself: made, copied, measured and drawn (re/framework_fonts.md).
#include <algorithm>
#include <cstring>

#include "layout.h"
#include "game_data.h"
#include "framework/graphics/direct3d_shared.h"
#include "framework/library.h"

namespace pvzre {  // written elsewhere
struct MemoryPicture; MemoryPicture* MemoryImage_ConstructForThisApp(MemoryPicture* picture);
void MemoryImage_Destruct(MemoryPicture* picture);
void MemoryImage_Create(MemoryPicture* picture, int width, int height);
std::uint32_t* MemoryImage_GetBits(MemoryPicture* picture);
struct SurfacePicture; void DDImage_DeleteAllNonSurfaceData(SurfacePicture* picture);
struct SurfacePicture; void* DDImage_GetSurface(SurfacePicture* picture);
}  // namespace pvzre

namespace pvzre::graphics {
struct SysFont : Font {
    void* handle;
    App* program;
    bool shadowed;
    bool twice;  // drawn again one pixel to the right: a bold look
};
static_assert(In32Bits(sizeof(SysFont) == 0x20));

void D3DInterface_EndDraw(D3DInterface* card);
void Graphics_DrawImage(Graphics* g, Image* image, int x, int y);

namespace {
constexpr GamePlace<void> kSysFontTable{0x6FDE8C};

// Functions of Windows, by the place where the program keeps their addresses.
enum Windows : std::uintptr_t {
    kGetDC = 0x6D52D0, kReleaseDC = 0x6D52C8, kGetDeviceCaps = 0x6D505C, kMulDiv = 0x6D50D8, kCreateFont = 0x6D5058, kCreateFontIndirect = 0x6D5060,
    kSelectObject = 0x6D5040, kGetTextMetrics = 0x6D5028, kGetObject = 0x6D5030, kDeleteObject = 0x6D503C, kDrawText = 0x6D52D4,
    kCreateCompatibleDC = 0x6D5020, kDeleteDC = 0x6D5050, kSetBkMode = 0x6D5024, kSetTextColor = 0x6D504C, kTextOut = 0x6D5038, kIntersectClipRect = 0x6D502C, kCreateDIBSection = 0x6D5054, kGetStockObject = 0x6D5034, kFillRect = 0x6D52E0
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

SysFont* SysFont_Duplicate(const SysFont* font) { return SysFont_ConstructCopy(static_cast<SysFont*>(Library_New(sizeof(SysFont))), font); }
REPLACE(0x5BBC90, 0, SysFont_Duplicate, ecx)

int SysFont_StringWidth(const SysFont* font, const Text* text) {
    constexpr int kOnlyMeasure = 0x400, kNoUnderlining = 0x800;
    struct { int left, top, right, bottom; } room = {};
    const WindowTools tools(font->program);
    tools.With(font->handle, [&] { Call<int>(kDrawText, tools.Get(), LettersOf(*text), static_cast<int>(text->size), &room, kOnlyMeasure | kNoUnderlining, 0); });
    return room.right;
}
REPLACE(0x5BB150, 4, SysFont_StringWidth, ecx, s0)

namespace {
// A picture that lies in a surface of DirectDraw.
struct SurfaceImage {
    void* table;                              // 0x0
    char unknown4[0x6c];
    void* surface;                            // 0x70
    char unknown74[0x8];
    int locks;                                // 0x7c
    SurfaceDescription locked;                // 0x80
};
static_assert(In32Bits(sizeof(SurfaceImage) == 0xfc));
enum SurfaceToolsCall : int { kSurfaceGetTools = 0x44, kSurfaceGiveToolsBack = 0x68 };

inline void* DDImage_GetSurface(SurfaceImage* image) { return Same<void*>(static_cast<void* (*)(SurfacePicture*)>(pvzre::DDImage_GetSurface), image); }
inline void DDImage_DeleteAllNonSurfaceData(SurfaceImage* image) { return Same<void>(static_cast<void (*)(SurfacePicture*)>(pvzre::DDImage_DeleteAllNonSurfaceData), image); }
inline pvzre::MemoryPicture* InMemory(void* image) { return static_cast<pvzre::MemoryPicture*>(image); }

struct MemoryPicture {  // given back at the end of its block of code
    alignas(8) char room[0x74];
    MemoryPicture(int width, int height) {
        MemoryImage_ConstructForThisApp(InMemory(room));
        MemoryImage_Create(InMemory(room), width, height);
    }
    ~MemoryPicture() { MemoryImage_Destruct(InMemory(room)); }
    MemoryPicture(const MemoryPicture&) = delete;
    MemoryPicture& operator=(const MemoryPicture&) = delete;
    Image* AsImage() { return reinterpret_cast<Image*>(room); }
};

int WindowsColour(const Colour& colour) { return (colour.red & 0xFF) | (colour.green & 0xFF) << 8 | (colour.blue & 0xFF) << 16; }
void WriteWithoutGround(void* tools) { Call<int>(kSetBkMode, tools, 1); }

// The shadow lies one pixel down and to the right; a bold look is the text once more, a pixel to the right.
template <class Write> void WriteText(const SysFont* font, void* tools, const Colour* colour, Write write) {
    constexpr int kBlack = 0;
    if (font->shadowed) {
        Call<int>(kSetTextColor, tools, kBlack);
        write(1, 1);
        if (font->twice) write(2, 1);
    }
    Call<int>(kSetTextColor, tools, WindowsColour(*colour));
    write(0, 0);
    if (font->twice) write(1, 0);
}

// The surface is not locked while Windows draws into it.
void WriteIntoSurface(const SysFont* font, const Graphics* g, SurfaceImage* target, int x, int y, const Text* text, const Colour* colour, const Rect* clip) {
    void* const surface = DDImage_GetSurface(target);
    if (!surface) return;
    if (target->locks > 0) CallDirectX(target->surface, kSurfaceUnlock, 0);
    constexpr int kWidgets = 0x320, kImageOfWidgets = 0x70, kDrawing = 0x3A0;  // of the program
    char* const program = reinterpret_cast<char*>(g_newRecordsApp);
    const Image* const screen = *reinterpret_cast<Image**>(*reinterpret_cast<char**>(program + kWidgets) + kImageOfWidgets);
    if (g->now.target == screen && Program_DrawsByCard(g_newRecordsApp)) D3DInterface_EndDraw((*reinterpret_cast<DDInterface**>(program + kDrawing))->card);
    void* tools;
    if (CallDirectX(surface, kSurfaceGetTools, &tools) == 0) {
        void* const before = Call<void*>(kSelectObject, tools, font->handle);
        WriteWithoutGround(tools);
        Call<int>(kIntersectClipRect, tools, clip->x, clip->y, clip->x + clip->width, clip->y + clip->height);
        const int top = y - font->ascent + 1;
        WriteText(font, tools, colour, [&](int right, int down) {
            const int toX = static_cast<int>(static_cast<double>(x) + g->now.x + right), toY = static_cast<int>(static_cast<double>(top) + g->now.y + down);
            Call<int>(kTextOut, tools, toX, toY, LettersOf(*text), static_cast<int>(text->size));
        });
        Call<void*>(kSelectObject, tools, before);
        CallDirectX(surface, kSurfaceGiveToolsBack, tools);
        DDImage_DeleteAllNonSurfaceData(target);
    }
    if (target->locks > 0) CallDirectX(target->surface, kSurfaceLock, 0, &target->locked, 1, 0);
}

// How much of a pixel the text covers, from what it looks like on white and on black.
std::uint32_t WithCover(std::uint32_t onWhite, std::uint32_t onBlack) {
    constexpr std::uint32_t kColour = 0xFFFFFF, kFull = 0xFF;
    if (onWhite == onBlack) return onWhite | kFull << 24;
    if ((onWhite & kColour) == kColour && (onBlack & kColour) == 0) return 0;
    std::uint32_t mixed = 0;
    int least = 2 * kFull;
    for (const int shift : {0, 8, 16}) {
        const std::uint32_t light = onBlack >> shift & kFull, cover = light + kFull - (onWhite >> shift & kFull);
        mixed |= light * kFull / cover << shift;
        least = std::min(least, static_cast<int>(cover));
    }
    return mixed | static_cast<std::uint32_t>(least) << 24;
}

// Written twice, on white and on black, and drawn as a picture.
void WriteAsPicture(const SysFont* font, Graphics* g, int x, int y, const Text* text, const Colour* colour) {
    void* const tools = Call<void*>(kCreateCompatibleDC, nullptr);
    void* const fontBefore = Call<void*>(kSelectObject, tools, font->handle);
    const int width = CallVirtual<int>(const_cast<SysFont*>(font), kFontStringWidth, text), height = font->height;
    struct { int size, width, height; short planes, bits; int unused[6]; } const description{sizeof description, width, -height, 1, 32, {}};  // from the top down
    const struct { int left, top, right, bottom; } whole{0, 0, width, height};
    enum StockBrush : int { kWhite = 0, kBlack = 4 };
    struct Side { StockBrush ground; void* picture; std::uint32_t* pixels; } sides[] = {{kWhite, nullptr, nullptr}, {kBlack, nullptr, nullptr}};
    for (Side& side : sides) side.picture = Call<void*>(kCreateDIBSection, tools, &description, 0, &side.pixels, 0, 0);
    for (const Side& side : sides) {
        void* const before = Call<void*>(kSelectObject, tools, side.picture);
        Call<int>(kFillRect, tools, &whole, Call<void*>(kGetStockObject, side.ground));
        WriteWithoutGround(tools);
        WriteText(font, tools, colour, [&](int right, int down) { Call<int>(kTextOut, tools, right, down, LettersOf(*text), static_cast<int>(text->size)); });
        Call<void*>(kSelectObject, tools, before);
    }
    Call<void*>(kSelectObject, tools, fontBefore);

    MemoryPicture picture(width, height);
    std::uint32_t* const pixels = sides[0].pixels;
    for (int i = 0; i < width * height; ++i) pixels[i] = WithCover(pixels[i], sides[1].pixels[i]);
    std::memcpy(MemoryImage_GetBits(InMemory(picture.room)), pixels, width * height * sizeof *pixels);
    Graphics_DrawImage(g, picture.AsImage(), x, y - font->ascent);
    for (const Side& side : sides) Call<int>(kDeleteObject, side.picture);
    Call<int>(kDeleteDC, tools);
}
}  // namespace

void SysFont_DrawString(const SysFont* font, Graphics* g, int x, int y, const Text* text, const Colour* colour, const Rect* clip) {
    if (Image* const target = AsCardImage(g->now.target)) WriteIntoSurface(font, g, reinterpret_cast<SurfaceImage*>(target), x, y, text, colour, clip);
    else if (g->now.target != &g_noImage) WriteAsPicture(font, g, x, y, text, colour);
}
REPLACE_VOID(0x5BB210, 24, SysFont_DrawString, ecx, s0, s1, s2, s3, s4, s5)
}  // namespace pvzre::graphics
