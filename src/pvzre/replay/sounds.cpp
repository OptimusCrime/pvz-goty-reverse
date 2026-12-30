// See sounds.h.
#include "replay/hook.h"
#include "replay/sounds.h"

#include <windows.h>
#include <detours.h>
#include <intrin.h>
#include <cstdint>
#include <cstdio>
#include <map>
#include <set>
#include <tuple>

namespace pvzre {
namespace {
// A channel that stays silent, in the order of the game's own table: for a sound that had one while recording and gets none now.
struct Silent {
    virtual void* Delete(int) { return this; }
    virtual void Release() {}
    virtual void SetBaseVolume(double) {}
    virtual void SetBasePan(int) {}
    virtual void AdjustPitch(double) {}
    virtual void SetVolume(double) {}
    virtual void SetPan(int) {}
    virtual bool Play(bool, bool) { return true; }
    virtual void Stop() {}
    virtual bool IsPlaying() { return Plays(this, true); }
    virtual bool IsReleased() { return false; }
    virtual double GetVolume() { return 0; }
    static bool Plays(void* channel, bool really);
};
Silent g_silent[256]; unsigned g_nextSilent = 0;

enum What : std::uint32_t { kEnded = 1, kRefused = 2 };
using Answer = std::tuple<std::uint32_t, std::uint32_t, std::uint32_t>;  // update, how many questions before it in that update, what
constexpr std::uint32_t kUsualLength = 150;  // updates
FILE* g_noted = nullptr;
bool g_follow = false, g_haveList = false;
std::set<Answer> g_list;
std::map<void*, std::uint32_t> g_begun;  // without a list
std::uint32_t g_update = 0, g_question = 0;

std::uint32_t Now() {
    constexpr unsigned kGame = 0x731CDC, kUpdates = 0x4E4;
    const auto* app = *reinterpret_cast<const unsigned char* const*>(kGame);
    return app ? *reinterpret_cast<const std::uint32_t*>(app + kUpdates) : 0;
}
Answer Question(What what) {
    const std::uint32_t now = Now();
    if (now != g_update) { g_update = now; g_question = 0; }
    return {now, g_question++, what};
}
void Note(const Answer& a) {
    const std::uint32_t row[] = {std::get<0>(a), std::get<1>(a), std::get<2>(a)}; fwrite(row, sizeof row, 1, g_noted); fflush(g_noted);
}
// Asked by the game's list of sounds: by the original's code, or by ours in this DLL.
bool ByTheList(const void* from, unsigned original) {
    static const void* const own = [] { MEMORY_BASIC_INFORMATION m{}; VirtualQuery(&g_silent, &m, sizeof m); return m.AllocationBase; }();
    if (reinterpret_cast<std::uintptr_t>(from) == original) return true;
    MEMORY_BASIC_INFORMATION m{}; VirtualQuery(from, &m, sizeof m); return m.AllocationBase == own;
}
bool Silent::Plays(void* channel, bool really) {
    const Answer ended = Question(kEnded);
    if (g_noted && !really) Note(ended);
    if (!g_follow) return really;
    return g_haveList ? !g_list.count(ended) : Now() - g_begun[channel] < kUsualLength;
}
int g_ownQuestion = 0;  // the sound asks itself whether it has played out: not a question of the game's list
bool(__fastcall* g_released)(void*) = reinterpret_cast<bool(__fastcall*)(void*)>(kSoundReleasedAt);
bool __fastcall ReleasedAsAlways(void* channel) { ++g_ownQuestion; const bool released = g_released(channel); --g_ownQuestion; return released; }
bool(__fastcall* g_plays)(void*) = reinterpret_cast<bool(__fastcall*)(void*)>(kSoundPlaysAt);
bool __fastcall PlaysInTime(void* channel) {
    const bool asked = !g_ownQuestion && ByTheList(_ReturnAddress(), kAskedForEnd), really = g_plays(channel);
    return asked ? Silent::Plays(channel, really) : really;
}
Silent*(__thiscall* g_getChannel)(void*, unsigned) = reinterpret_cast<Silent*(__thiscall*)(void*, unsigned)>(kGetChannelAt);
Silent* __fastcall GetChannelInTime(void* manager, void*, unsigned sound) {
    const bool asked = ByTheList(_ReturnAddress(), kAskedForChannel); Silent* got = g_getChannel(manager, sound);
    if (!asked) return got;
    const Answer refused = Question(kRefused);
    if (g_noted && !got) Note(refused);
    if (!g_follow) return got;
    if (g_haveList && g_list.count(refused)) { if (got) got->Release(); return nullptr; }
    if (!got) got = &g_silent[g_nextSilent++ % 256];
    g_begun[got] = Now(); return got;
}
}  // namespace

bool Sounds_Note(const std::wstring& file) { return !_wfopen_s(&g_noted, file.c_str(), L"wb") && g_noted; }
int Sounds_Follow(const std::wstring& file) {
    g_follow = true; FILE* f = nullptr;
    if (_wfopen_s(&f, file.c_str(), L"rb") || !f) return -1;
    g_haveList = true;
    for (std::uint32_t row[3]; fread(row, sizeof row, 1, f) == 1;) g_list.insert({row[0], row[1], row[2]});
    fclose(f); return static_cast<int>(g_list.size());
}
void Sounds_Attach() {
    Hook(reinterpret_cast<void**>(&g_released), reinterpret_cast<void*>(ReleasedAsAlways));
    Hook(reinterpret_cast<void**>(&g_plays), reinterpret_cast<void*>(PlaysInTime));
    Hook(reinterpret_cast<void**>(&g_getChannel), reinterpret_cast<void*>(GetChannelInTime));
}
}  // namespace pvzre
