// The global objects of the game (docs/own_program.md, step 4). Compared with the original's list by tools/check_globals.py.
//
// Not built here: the HTTP transfer and the crash report, which are not rewritten; the list of lost memory, which only a report at the end reads; the library's record of the
// player's language (0x7E3848), which goes away together with the original's C library; the numbers of the licence client, which nobody looked at.
// The original also notes for each object how it ends. A program that closes gives its memory and its files back without that.
#include "game_data.h"
#include "framework/app/start_globals.h"
#include "framework/misc/text_shared.h"

namespace pvzre {
using namespace misc;
struct Stopwatch;
struct SharedCache;
void* CriticalSection_Construct(void* section);
Stopwatch* PerfTimer_Construct(Stopwatch* watch);
SharedCache* SharedCache_Construct(SharedCache* cache);
ORIGINAL(0x5E24F0, WideText*, WideString_FromC, (WideText* text, const char16_t* from), STACK(1) REG(ecx, 0))
ORIGINAL(0x5A1030, void*, Global_Picture, (void* picture), REG(ecx, 0))
ORIGINAL(0x5FD550, void*, Global_Random, (void* random), REG(ecx, 0))
ORIGINAL(0x63F900, void*, Global_Archives, (void* archives), REG(ecx, 0))
ORIGINAL(0x619870, void*, Global_Measurements, (void* map, const void* order, const void* room), STACK(2) STACK(1) REG(ecx, 0))  // order and room are records without content
ORIGINAL(0x614EC0, void*, Global_Marks, (void* list), REG(ecx, 0))
ORIGINAL(0x48E240, void*, Global_NumbersByText, (void* map), REG(esi, 0))

namespace {
template <class T> T* At(std::uint32_t place) { return static_cast<T*>(GameAddress(place)); }
struct WordAt { std::uint32_t place, words; };
}  // namespace

void BuildGlobals() {
    struct Colour { int red, green, blue, alpha; };
    constexpr int kFull = 0xFF;
    for (const WordAt& text : {WordAt{0x7AAC3C, 0x6FBF4C}, {0x7AAC04, 0x6FBF50}, {0x7AABE8, 0x6EDB54}, {0x7AAC20, 0x6FBF54},  // the words on buttons
                               {0x7E3988, 0x6EB2E8}, {0x7E39A4, 0x6FEF40}, {0x7E39DC, 0x702DDC}}) String_FromC(At<Text>(text.place), At<const char>(text.words));
    for (const WordAt& text : {WordAt{0x7E2DAC, 0x6FF4E8}, {0x7E386C, 0x6FF530}, {0x7E2D90, 0x6FF5CC}}) WideString_FromC(At<WideText>(text.place), At<const char16_t>(text.words));
    for (const std::uint32_t place : {0x7E2CC8, 0x7E382C, 0x7E2DE4, 0x7E2DC8, 0x7E3850, 0x7E37C4, 0x7E39F8, 0x7E39C0}) String_ConstructEmpty(At<Text>(place));
    *At<Colour>(0x7AACB8) = {0, 0, 0, kFull};
    *At<Colour>(0x7AACA8) = {kFull, kFull, kFull, kFull};

    // The letters waiting to be drawn (framework/graphics/font_draw.cpp): only their colour has a beginning.
    constexpr std::uint32_t kDrawings = 0x7AACC8, kDrawingSize = 0x38, kColourOfDrawing = 0x20;
    constexpr int kMostDrawings = 0x1000;
    for (int i = 0; i < kMostDrawings; ++i) *At<Colour>(kDrawings + kDrawingSize * i + kColourOfDrawing) = {0, 0, 0, kFull};

    Global_Picture(At<void>(0x7AAC70));
    CriticalSection_Construct(At<void>(0x7AAC58));
    PerfTimer_Construct(At<Stopwatch>(0x7E2CE8));
    for (const std::uint32_t place : {0x7E4FC8, 0x7E4FD0, 0x7E4FCC}) *At<int>(place) = 0;
    const char nothing = 0;
    Global_Measurements(At<void>(0x7E2D18), &nothing, &nothing);
    Global_Marks(At<void>(0x7E2D00));
    Global_Random(At<void>(0x7E2E00));
    Global_NumbersByText(At<void>(0x7E2D38));
    SharedCache_Construct(At<SharedCache>(0x7E37E0));
    Global_Archives(At<void>(0x7E3A18));
}
}  // namespace pvzre
