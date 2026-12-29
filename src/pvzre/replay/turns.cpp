// See turns.h. Layout of the entries: tools/recording.py.
#include "replay/turns.h"

#include <cstddef>

namespace pvzre {
#pragma pack(push, 1)
struct BitBuffer { std::uint32_t unknown0[4]; const std::uint8_t* bytes; const std::uint8_t* bytesEnd; std::uint32_t unknown18; std::int32_t bitCount; volatile std::int32_t readAt; };
struct Player {
    void* const* functions; std::uint8_t unknown4[0x4E4 - 4]; std::int32_t updates;
    std::uint8_t unknown4E8[0x56A - 0x4E8]; volatile bool threadEnded; bool loadingDone, isLoading; std::uint8_t unknown56D[0x5BC - 0x56D]; BitBuffer entries;
    std::uint8_t unknown5E0[0x5F0 - 0x5E0]; std::int32_t entryTime;
    volatile bool headWanted; bool isShort; std::uint8_t unknown5F6[2]; std::int32_t kind;
    std::uint8_t unknown5FC[0x604 - 0x5FC]; bool loadedMet;
};
#pragma pack(pop)
static_assert(offsetof(Player, threadEnded) == 0x56A && offsetof(Player, entries) == 0x5BC && offsetof(Player, entryTime) == 0x5F0 && offsetof(Player, headWanted) == 0x5F4 && offsetof(Player, kind) == 0x5F8 && offsetof(Player, loadedMet) == 0x604);

enum Turn { kNobody, kOffered, kGiven };
extern "C" __declspec(dllexport) volatile Turn pvzre_turn = kNobody;  // seen by tools/check_playing.py

extern "C" __declspec(dllexport) volatile bool pvzre_kept = false;     // an entry is kept back for the game

namespace {
volatile bool& g_kept = pvzre_kept;
enum Kind { kRegistryRead = 11, kRegistryWritten, kRegistryErased, kFileThere, kFileRead, kFileWritten, kInternet, kData };
volatile Turn& g_turn = pvzre_turn;
std::int32_t g_end = 0;   // where the entry that was offered ends, in bits

// Looks ahead without moving the original's place.
struct Ahead {
    const BitBuffer& buffer; std::int32_t at;
    std::uint32_t Bits(int n) {
        std::uint32_t v = 0;
        for (int i = 0; i < n && at < buffer.bitCount; ++i, ++at) v |= static_cast<std::uint32_t>(buffer.bytes[at >> 3] >> (at & 7) & 1) << i;
        return v;
    }
    void SkipBytes() { const std::int32_t n = static_cast<std::int32_t>(Bits(32)); if (n > 0) at += 8 * n; }
};
std::int32_t EndOf(const Player& app) {
    Ahead a{app.entries, app.entries.readAt};
    switch (app.kind) {
        case kRegistryRead: if (a.Bits(1)) { a.Bits(32); a.SkipBytes(); } break;
        case kFileRead: if (a.Bits(1)) a.SkipBytes(); break;
        case kData: a.SkipBytes(); break;
        case kRegistryErased: break;
        default: a.Bits(1);
    }
    return a.at;
}
constexpr int kLoadingCompleted = 0x40 / 4;  // place in the table of functions
void CompleteLoading(Player* app, OrdinaryPriority ordinaryPriority) {
    app->loadingDone = true;
    if (ordinaryPriority) ordinaryPriority();
    app->isLoading = false;
    reinterpret_cast<void(__thiscall*)(Player*)>(app->functions[kLoadingCompleted])(app);
}
bool IsForLoading(const Player& app) { return !app.isShort && app.kind >= kRegistryRead && app.kind <= kData && app.kind != kInternet; }
}  // namespace

bool Turns_LoadingMayTake(Player* app) {
    if (app->loadedMet) return true;  // loading is over: nothing to share any more
    if (g_turn != kOffered) return false;
    g_turn = kGiven;
    return true;
}

bool Turns_NextForPlayer(Player* app, PrepareCommand prepare, Wait wait, OrdinaryPriority ordinaryPriority) {
    while (prepare(app, false)) {
        if (!IsForLoading(*app)) return true;
        if (app->loadedMet) { g_kept = true; --app->entryTime; return false; }
        g_end = EndOf(*app);
        g_turn = kOffered;
        bool mine = false;
        while (!(g_turn == kGiven && app->headWanted && app->entries.readAt >= g_end)) {
            if (g_turn == kOffered && app->threadEnded) { mine = true; break; }
            if (!wait()) { g_turn = kNobody; return true; }
        }
        g_turn = kNobody;
        if (mine) {
            if (app->loadingDone) return true;
            CompleteLoading(app, ordinaryPriority);  // reads this entry and what follows of it
        }
    }
    return false;
}

void Turns_GameAsks(Player* app) {
    if (!g_kept) return;
    g_kept = false; ++app->entryTime;
}
void Turns_Player(Player* app, ProcessDemo player, PrepareCommand prepare) {
    // The game has taken an entry since, in an update that is over: the next one is not due by the original's own count, so it would never be looked at.
    if (app->loadedMet && app->headWanted && !g_kept && app->entryTime < app->updates && app->entries.readAt < app->entries.bitCount) prepare(app, false);
    player(app);
}
}  // namespace pvzre
