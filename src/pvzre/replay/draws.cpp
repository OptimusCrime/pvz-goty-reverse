// See draws.h.
#include "replay/hook.h"
#include "replay/draws.h"

#include <windows.h>
#include <detours.h>
#include <cstdint>
#include <cstdio>
#include <map>

namespace pvzre {
namespace {
using Draw = bool(__thiscall*)(unsigned char*);
Draw g_draw = reinterpret_cast<Draw>(kDrawAt);
enum { kUpdates = 0x4E4, kLoadingDone = 0x56B, kNothingToDraw = 0x4B9, kShallDraw = 0x4BA };  // places in the app
FILE* g_noted = nullptr;
bool g_follow = false, g_haveList = false;
std::map<std::uint32_t, int> g_list;  // update, number of pictures after it
std::uint32_t g_update = 0; int g_drawn = 0;  // the last update that was looked at, and its pictures so far

std::uint32_t UpdateOf(const unsigned char* app) { return *reinterpret_cast<const std::uint32_t*>(app + kUpdates); }
int StillToDraw(const unsigned char* app) {
    const std::uint32_t now = UpdateOf(app);
    if (now != g_update) { g_update = now; g_drawn = 0; }
    if (!g_haveList) return 1 - g_drawn;
    const auto found = g_list.find(now); return (found == g_list.end() ? 0 : found->second) - g_drawn;
}
bool __fastcall DrawInTime(unsigned char* app) {
    if (g_noted) { const std::uint32_t now = UpdateOf(app); fwrite(&now, sizeof now, 1, g_noted); if (now % 100 == 0) fflush(g_noted); }
    if (!g_follow || !app[kLoadingDone]) return g_draw(app);  // while loading nothing depends on it
    if (StillToDraw(app) <= 0) { app[kShallDraw] = 0; app[kNothingToDraw] = 1; return false; }  // as the original leaves it when nothing is to be drawn (0x5d5bd2)
    ++g_drawn; return g_draw(app);
}
}  // namespace

bool Draws_Note(const std::wstring& file) { return !_wfopen_s(&g_noted, file.c_str(), L"wb") && g_noted; }
int Draws_Follow(const std::wstring& file) {
    g_follow = true; FILE* f = nullptr;
    if (_wfopen_s(&f, file.c_str(), L"rb") || !f) return -1;
    int count = 0; g_haveList = true;
    for (std::uint32_t update; fread(&update, sizeof update, 1, f) == 1; ++count) ++g_list[update];
    fclose(f); return count;
}
void Draws_Attach() { Hook(reinterpret_cast<void**>(&g_draw), reinterpret_cast<void*>(DrawInTime)); }
void Draws_BeforeUpdate(void* any) {
    auto* app = static_cast<unsigned char*>(any);
    if (!g_follow || !app[kLoadingDone]) return;
    while (StillToDraw(app) > 0) { ++g_drawn; g_draw(app); }
}
}  // namespace pvzre
