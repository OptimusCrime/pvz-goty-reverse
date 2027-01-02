// See turns.h. Layout of the entries: tools/recording.py.
#include "replay/turns.h"

#include "framework/app/program_record.h"
#include "framework/tables/program_table.h"

namespace pvzre {
#ifdef _WIN32
#define PVZRE_SHOWN __declspec(dllexport)
#else
#define PVZRE_SHOWN
#endif
enum Turn { kNobody, kOffered, kGiven };
extern "C" PVZRE_SHOWN volatile Turn pvzre_turn = kNobody;  // seen by tools/check_playing.py

extern "C" PVZRE_SHOWN volatile bool pvzre_kept = false;     // an entry is kept back for the game

namespace {
volatile bool& g_kept = pvzre_kept;
enum Kind { kRegistryRead = 11, kRegistryWritten, kRegistryErased, kFileThere, kFileRead, kFileWritten, kInternet, kData };
volatile Turn& g_turn = pvzre_turn;
std::int32_t g_end = 0;   // where the entry that was offered ends, in bits

// The loading thread changes what is read with this meanwhile.
template <class T> T Fresh(const T& value) { return *const_cast<const volatile T*>(&value); }

// Looks ahead without moving the original's place.
struct Ahead {
    const Buffer& buffer; std::int32_t at;
    std::uint32_t Bits(int n) {
        std::uint32_t v = 0;
        for (int i = 0; i < n && at < buffer.bits; ++i, ++at) v |= static_cast<std::uint32_t>(buffer.bytes.first[at >> 3] >> (at & 7) & 1) << i;
        return v;
    }
    void SkipBytes() { const std::int32_t n = static_cast<std::int32_t>(Bits(32)); if (n > 0) at += 8 * n; }
};
std::int32_t EndOf(const Program& app) {
    Ahead a{app.recording, Fresh(app.recording.readAt)};
    switch (app.command) {
        case kRegistryRead: if (a.Bits(1)) { a.Bits(32); a.SkipBytes(); } break;
        case kFileRead: if (a.Bits(1)) a.SkipBytes(); break;
        case kData: a.SkipBytes(); break;
        case kRegistryErased: break;
        default: a.Bits(1);
    }
    return a.at;
}
void CompleteLoading(Program* app, OrdinaryPriority ordinaryPriority) {
    app->loaded = true;
    if (ordinaryPriority) ordinaryPriority();
    app->yields = false;
    CallVirtual(app, &ProgramTable::LoadingCompleted);
}
bool IsForLoading(const Program& app) { return !app.isShort && app.command >= kRegistryRead && app.command <= kData && app.command != kInternet; }
}  // namespace

bool Turns_LoadingMayTake(Program* app) {
    if (app->recordedLoaded) return true;  // loading is over: nothing to share any more
    if (g_turn != kOffered) return false;
    g_turn = kGiven;
    return true;
}

bool Turns_NextForPlayer(Program* app, PrepareCommand prepare, Wait wait, OrdinaryPriority ordinaryPriority) {
    while (prepare(app, false)) {
        if (!IsForLoading(*app)) return true;
        if (app->recordedLoaded) { g_kept = true; --app->recordedUpdates; return false; }
        g_end = EndOf(*app);
        g_turn = kOffered;
        bool mine = false;
        while (!(g_turn == kGiven && Fresh(app->wantsCommand) && Fresh(app->recording.readAt) >= g_end)) {
            if (g_turn == kOffered && Fresh(app->loadingEnded)) { mine = true; break; }
            if (!wait()) { g_turn = kNobody; return true; }
        }
        g_turn = kNobody;
        if (mine) {
            if (app->loaded) return true;
            CompleteLoading(app, ordinaryPriority);  // reads this entry and what follows of it
        }
    }
    return false;
}

void Turns_GameAsks(Program* app) {
    if (!g_kept) return;
    g_kept = false; ++app->recordedUpdates;
}
void Turns_Player(Program* app, ProcessDemo player, PrepareCommand prepare) {
    // The game has taken an entry since, in an update that is over: the next one is not due by the original's own count, so it would never be looked at.
    if (app->recordedLoaded && app->wantsCommand && !g_kept && app->recordedUpdates < app->updates && app->recording.readAt < app->recording.bits) prepare(app, false);
    player(app);
}
}  // namespace pvzre
