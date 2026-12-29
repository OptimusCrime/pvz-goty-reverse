// See turns.h. Layout of the entries: tools/recording.py.
#include "replay/turns.h"

#include <cstddef>

namespace pvzre {
#pragma pack(push, 1)
struct BitBuffer { std::uint32_t unknown0[4]; const std::uint8_t* bytes; const std::uint8_t* bytesEnd; std::uint32_t unknown18; std::int32_t bitCount; volatile std::int32_t readAt; };
struct Player {
    std::uint8_t unknown0[0x4E4]; std::int32_t updates;
    std::uint8_t unknown4E8[0x5BC - 0x4E8]; BitBuffer entries;
    std::uint8_t unknown5E0[0x5F0 - 0x5E0]; std::int32_t entryTime;
    volatile bool headWanted; bool isShort; std::uint8_t unknown5F6[2]; std::int32_t kind;
    std::uint8_t unknown5FC[0x604 - 0x5FC]; bool loadedMet;
};
#pragma pack(pop)
static_assert(offsetof(Player, entries) == 0x5BC && offsetof(Player, entryTime) == 0x5F0 && offsetof(Player, headWanted) == 0x5F4 && offsetof(Player, kind) == 0x5F8 && offsetof(Player, loadedMet) == 0x604);

enum Turn { kNobody, kOffered, kGiven };
extern "C" __declspec(dllexport) volatile Turn pvzre_turn = kNobody;  // seen by tools/check_playing.py

namespace {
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
bool IsForLoading(const Player& app) { return !app.isShort && app.kind >= kRegistryRead && app.kind <= kData && app.kind != kInternet; }
}  // namespace

bool Turns_LoadingMayTake(Player* app) {
    if (app->loadedMet) return true;  // loading is over: nothing to share any more
    if (g_turn != kOffered) return false;
    g_turn = kGiven;
    return true;
}

bool Turns_NextForPlayer(Player* app, PrepareCommand prepare, Wait wait) {
    while (prepare(app, false)) {
        if (app->loadedMet || !IsForLoading(*app)) return true;
        g_end = EndOf(*app);
        g_turn = kOffered;
        while (!(g_turn == kGiven && app->headWanted && app->entries.readAt >= g_end))
            if (!wait()) { g_turn = kNobody; return true; }
        g_turn = kNobody;
    }
    return false;
}
}  // namespace pvzre
