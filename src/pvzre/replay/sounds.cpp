// See sounds.h.
#include "replay/hook.h"
#include "replay/sounds.h"
#include "game_data.h"
#include "replay/seams.h"

#include <windows.h>
#include <cstdint>
#include <cstdio>
#include <map>
#include <set>
#include <tuple>
#include "game/tables.h"

namespace pvzre {
struct Voice; struct SoundManager;
bool DSoundInstance_IsPlaying(Voice* voice);
bool DSoundInstance_IsReleased(Voice* voice);
Voice* DSoundManager_GetSoundInstance(SoundManager* manager, unsigned sound);

namespace {
// A channel that stays silent, in the order of the game's own table: for a sound that had one while recording and gets none now.
struct Silent {
    virtual void* Delete(int) { return this; }
    virtual void Release() {}
    virtual void SetBaseVolume(Real) {}
    virtual void SetBasePan(int) {}
    virtual void AdjustPitch(Real) {}
    virtual void SetVolume(Real) {}
    virtual void SetPan(int) {}
    virtual bool Play(bool, bool) { return true; }
    virtual void Stop() {}
    virtual bool IsPlaying() { return Plays(this, true); }
    virtual bool IsReleased() { return false; }
    virtual Real GetVolume() { return 0; }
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
    return g_newRecordsApp ? static_cast<std::uint32_t>(g_newRecordsApp->updates) : 0;
}
Answer Question(What what) {
    const std::uint32_t now = Now();
    if (now != g_update) { g_update = now; g_question = 0; }
    return {now, g_question++, what};
}
void Note(const Answer& a) {
    const std::uint32_t row[] = {std::get<0>(a), std::get<1>(a), std::get<2>(a)}; fwrite(row, sizeof row, 1, g_noted); fflush(g_noted);
}
// Asked by the game's list of sounds: by the original's code, or by ours, which says so.
bool ByTheList(const void* from, unsigned original) {
    const bool ours = g_soundListAsks; g_soundListAsks = false;
    return ours || reinterpret_cast<std::uintptr_t>(from) == original;
}
bool Silent::Plays(void* channel, bool really) {
    const Answer ended = Question(kEnded);
    if (g_noted && !really) Note(ended);
    if (!g_follow) return really;
    return g_haveList ? !g_list.count(ended) : Now() - g_begun[channel] < kUsualLength;
}
int g_ownQuestion = 0;  // the sound asks itself whether it has played out: not a question of the game's list
using Released = Step<kSoundReleasedAt, DSoundInstance_IsReleased>;
bool ReleasedAsAlways(Voice* channel) { ++g_ownQuestion; const bool released = Released::GoOn(channel); --g_ownQuestion; return released; }
using Plays = Step<kSoundPlaysAt, DSoundInstance_IsPlaying>;
bool PlaysInTime(Voice* channel) {
    const bool asked = ByTheList(Plays::caller, kAskedForEnd) && !g_ownQuestion, really = Plays::GoOn(channel);
    return asked ? Silent::Plays(channel, really) : really;
}
using GetChannel = Step<kGetChannelAt, DSoundManager_GetSoundInstance>;
Voice* GetChannelInTime(SoundManager* manager, unsigned sound) {
    const bool asked = ByTheList(GetChannel::caller, kAskedForChannel); Voice* got = GetChannel::GoOn(manager, sound);
    if (!asked) return got;
    const Answer refused = Question(kRefused);
    if (g_noted && !got) Note(refused);
    if (!g_follow) return got;
    if (g_haveList && g_list.count(refused)) { if (got) reinterpret_cast<Silent*>(got)->Release(); return nullptr; }
    if (!got) got = reinterpret_cast<Voice*>(&g_silent[g_nextSilent++ % 256]);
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
    Released::In(ReleasedAsAlways);
    Plays::In(PlaysInTime);
    GetChannel::In(GetChannelInTime);
}
}  // namespace pvzre
