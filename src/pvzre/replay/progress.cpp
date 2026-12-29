// See progress.h.
#include "replay/progress.h"

#include <windows.h>
#include <detours.h>
#include <algorithm>
#include <cstdio>
#include <vector>

namespace pvzre {
namespace {
double(__thiscall* g_progress)(void*) = reinterpret_cast<double(__thiscall*)(void*)>(kProgressAt);
FILE* g_noted = nullptr;
bool g_follow = false;
std::vector<double> g_list; size_t g_next = 0;

double __fastcall ProgressInTime(void* app) {
    constexpr unsigned kUpdates = 0x4E4;
    if (!g_follow) { const double real = g_progress(app); if (g_noted) { fwrite(&real, sizeof real, 1, g_noted); fflush(g_noted); } return real; }
    if (g_list.empty()) return (std::min)(1.0, *reinterpret_cast<const int*>(static_cast<const char*>(app) + kUpdates) / 200.0);
    const double answer = g_list[g_next]; if (g_next + 1 < g_list.size()) ++g_next;
    return answer;
}
}  // namespace

bool Progress_Note(const std::wstring& file) { return !_wfopen_s(&g_noted, file.c_str(), L"wb") && g_noted; }
int Progress_Follow(const std::wstring& file) {
    g_follow = true; FILE* f = nullptr;
    if (_wfopen_s(&f, file.c_str(), L"rb") || !f) return -1;
    for (double answer; fread(&answer, sizeof answer, 1, f) == 1;) g_list.push_back(answer);
    fclose(f); return static_cast<int>(g_list.size());
}
void Progress_Attach() { DetourAttach(reinterpret_cast<void**>(&g_progress), reinterpret_cast<void*>(ProgressInTime)); }
}  // namespace pvzre
