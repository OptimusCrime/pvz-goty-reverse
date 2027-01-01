// Other programs' windows, which a change of the screen's size pushes aside, and what another copy of this program sends (re/framework_app.md, re/framework_base.md).
#include <cstdlib>

#include "game_data.h"
#include "framework/app/program_shared.h"
#include "framework/containers/game_maps.h"
#include "framework/library.h"

namespace pvzre {
using namespace misc;
using namespace windows;
namespace {
ORIGINAL(0x5C1E10, void, WideString_AssignLetters, (WideText* text, const char16_t* letters, std::uint32_t count), STACK(2) STACK(1) REG(ecx, 0))
constexpr std::uint32_t kIsSmall = 0x6D538C, kIsVisible = 0x6D5304;
struct Edges { int left, top, right, bottom; };

containers::WindowMap& g_windows = GameVariable<containers::WindowMap>(0x7E4F34);  // where each one stood
std::uint32_t& g_windowsMade = GameVariable<std::uint32_t>(0x7E4F54);

void EndWindows() { g_windows.Destruct(); }
void MakeWindowsOnce() {
    constexpr std::uint32_t kMade = 1;
    if (g_windowsMade & kMade) return;
    g_windowsMade |= kMade;
    g_windows.Construct();
    Library_AtEnd(PLACE_OF(0x6D4AC0, EndWindows));
}
}  // namespace

// Windows calls it for every window: first to note the places, later to put them back. One that is known already goes back the first time, too.
int SexyAppBase_EnumWindowsForMove(std::uint32_t window, int putsBack) {
    constexpr int kDraws = 1, kGoesOn = 1;
    MakeWindowsOnce();
    containers::WindowMap::Place place;
    const bool isKnown = !g_windows.Find(&place, window)->IsAt(g_windows.End());
    if (isKnown) {
        const Edges& was = reinterpret_cast<const Edges&>(place.Get()->value);
        Call<int>(kMoveWindow, window, was.left, was.top, std::abs(was.right - was.left), std::abs(was.bottom - was.top), kDraws);
    } else if (!putsBack) {
        Edges now;
        if (!Call<int>(kIsSmall, window) && Call<int>(kIsVisible, window) && Call<int>(kWindowArea, window, &now)) *static_cast<Edges*>(g_windows.FindOrAdd(window)) = now;
    }
    return kGoesOn;
}
REPLACE(0x5CD2B0, 8, SexyAppBase_EnumWindowsForMove, s0, s1)

struct SentWords { std::uint32_t kind, bytes; const char16_t* letters; };
bool SexyApp_HandleCopyData(Program* program, void*, std::uint32_t message, std::uint32_t, const SentWords* sent, int* answer) {
    constexpr std::uint32_t kWordsSent = 0x4A;
    constexpr int kTakesWords = 0x1A4;
    if (message != kWordsSent) return false;
    if (sent->kind == program->alreadyRunning) {
        LocalWideText words;
        WideString_AssignLetters(&words, sent->letters, sent->bytes / sizeof(char16_t));
        CallVirtual<int>(program, kTakesWords, static_cast<WideText*>(&words));
    }
    *answer = 1;
    return true;
}
REPLACE(0x63BE30, 20, SexyApp_HandleCopyData, ecx, s0, s1, s2, s3, s4)
}  // namespace pvzre
