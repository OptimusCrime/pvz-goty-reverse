// The loudness of the computer through the mixer of Windows, and making and deleting the players of music (re/framework_app.md).
#include "framework/containers/container_functions.h"
#include "game_data.h"
#include "framework/library.h"
#include "framework/sound/sound_library_calls.h"
#include "framework/tables/our_sound_tables.h"

namespace pvzre {
namespace {
// Where the original keeps the addresses of the mixer's functions.
constexpr GamePlace<void> g_mixerCalls{0x6D5410};
enum MixerCall : int { kOpen = 0, kControls = 4, kRead = 8, kLine = 0xC, kClose = 0x10, kAbilities = 0x18, kWrite = 0x1C };
constexpr std::uint32_t kWaveLine = 0x1008, kLoudness = 0x50030001;  // the line of the program's sound, the kind of control
constexpr int kLineByKind = 3, kOneControlByKind = 2;
constexpr Real kFullLoudness = 65535;

// The records of the mixer, as Windows wants them: without room between the fields, also in 64 bits.
#pragma pack(push, 1)
struct Line { std::uint32_t size, unused[2], id, state; void* user; std::uint32_t kind, unused3[35]; };
static_assert(In32Bits(sizeof(Line) == 0xA8));
struct Control { std::uint32_t size, id, unused[35]; };
static_assert(sizeof(Control) == 0x94);
struct Controls { std::uint32_t size, line, kind, count, controlSize; Control* controls; };
struct Details { std::uint32_t size, control, channels; std::uintptr_t items; std::uint32_t itemSize; std::uint32_t* values; };
#pragma pack(pop)

// The control for the loudness of what the program plays.
struct Mixer {
    void* handle;
    std::uint32_t value = 0;
    Details details;
    Mixer() {
        std::uint32_t abilities[12];
        Line line{};
        Control control{};
        CallLibrary<int>(g_mixerCalls, kOpen, &handle, 0, 0, 0, 0);
        CallLibrary<int>(g_mixerCalls, kAbilities, 0, abilities, static_cast<int>(sizeof abilities));
        line.size = sizeof line;
        line.kind = kWaveLine;
        CallLibrary<int>(g_mixerCalls, kLine, handle, &line, kLineByKind);
        Controls controls{sizeof(Controls), line.id, kLoudness, 1, sizeof control, &control};  // the original leaves the count unset
        CallLibrary<int>(g_mixerCalls, kControls, handle, &controls, kOneControlByKind);
        details = {sizeof(Details), control.id, 1, 0, sizeof value, &value};
    }
    void Read() { CallLibrary<int>(g_mixerCalls, kRead, handle, &details, 0); }
    void Write() { CallLibrary<int>(g_mixerCalls, kWrite, handle, &details, 0); }
    void Close() { CallLibrary<int>(g_mixerCalls, kClose, handle); }
};

constexpr int kSamplesPerSecond = 44100, kBufferSetting = 0, kBufferLength = 2000, kUsualDevice = 1, kAnyDevice = -1;
constexpr int kLoudest = 40, kLoudestFmod = 100;
constexpr int kRepeat = 4, kRamping = 0x200;
}  // namespace

inline void Pieces_Construct(PieceTree* pieces, void* order, void* memory) { return Same<void>(containers::BassMusicMap_Construct, pieces, order, memory); }
inline void FmodPieces_Construct(PieceTree* pieces, void* order, void* memory) { return Same<void>(containers::MusicMap_Construct, pieces, order, memory); }
MusicLibrary* FMod_LoadLibrary(MusicLibrary* fmod, const char* file);
inline void Pieces_Destruct(PieceTree* pieces) { return Same<void>(containers::BassMusicMap_FreeAll, pieces); }
inline void FmodPieces_Destruct(PieceTree* pieces) { return Same<void>(containers::FmodMusicMap_FreeAll, pieces); }
MusicLibrary* Bass_LoadLibrary(MusicLibrary* bass, const char* file);

Real DSoundManager_GetMasterVolume(SoundManager*) {
    Mixer mixer;
    mixer.Read();
    mixer.Close();
    return mixer.value / kFullLoudness;
}
REPLACE_VOID(0x62B110, 0, DSoundManager_GetMasterVolume, ecx)

void DSoundManager_SetMasterVolume(SoundManager*, Real volume) {
    Mixer mixer;
    mixer.value = static_cast<std::uint32_t>(static_cast<std::int64_t>(kFullLoudness * volume));
    mixer.Write();
    mixer.Close();
}
REPLACE_VOID(0x62B240, 8, DSoundManager_SetMasterVolume, ecx, s0, s1)

MusicPlayer* MusicInterface_Construct(MusicPlayer* player) {
    player->table = kBareMusicTable;
    return player;
}
REPLACE(0x62FC70, 0, MusicInterface_Construct, ecx)

void MusicInterface_Destruct(MusicPlayer* player) { player->table = kBareMusicTable; }
REPLACE_VOID(0x62FCC0, 0, MusicInterface_Destruct, ecx)

MusicPlayer* MusicInterface_Delete(MusicPlayer* player, int how) {
    MusicInterface_Destruct(player);
    if (how & 1) Library_Delete(player);
    return player;
}
REPLACE(0x62FC90, 4, MusicInterface_Delete, ecx, s0)

// Loads a library for the first that needs it; without it the program ends.
namespace {
using Load = MusicLibrary* (*)(MusicLibrary* library, const char* file);
void Take(void*& library, std::uintptr_t users, int size, Load load, int file, int complaint) {
    void* const countUp = WindowsFunction(0x6D5164);
    constexpr int kStopSign = 0x10;
    CallLibrary<int>(countUp, 0, &GameVariable<int>(users));
    if (library) return;
    void* block = Library_New(size / kOldAddress * sizeof(void*));  // almost all of it addresses of functions
    library = block ? load(static_cast<MusicLibrary*>(block), GameText(file)) : nullptr;
    if (static_cast<MusicLibrary*>(library)->library) return;
    ShowError(GameText(complaint), GameText(0x6EE648), kStopSign);
    Library_Exit(0);
}
}  // namespace

void Bass_AddReference() { Take(g_scorePlayer, 0x731D88, 0xD4, Bass_LoadLibrary, 0x702560, 0x70256C); }
REPLACE_VOID(0x62C510, 0, Bass_AddReference, ecx)

void FMod_AddReference() { Take(g_fmod, 0x731D90, 0x80, FMod_LoadLibrary, 0x702B64, 0x702B70); }
REPLACE_VOID(0x62E250, 0, FMod_AddReference, ecx)

FmodPlayer* FModMusicInterface_Construct(FmodPlayer* player, void*) {
    MusicInterface_Construct(player);
    player->table = kFmodMusicTable;
    char order, memory;
    FmodPieces_Construct(&player->pieces, &order, &memory);
    FMod_AddReference();
    player->volume = 1;
    player->loudestStream = player->loudestModule = kLoudestFmod;
    return player;
}
REPLACE(0x62E390, 4, FModMusicInterface_Construct, ecx, s0)

// Opening the library changes the computer's loudness: it is read before and put back.
BassPlayer* BassMusicInterface_Construct(BassPlayer* player, void* window) {
    MusicInterface_Construct(player);
    player->table = kBassMusicTable;
    char order, memory;
    Pieces_Construct(&player->pieces, &order, &memory);
    Bass_AddReference();
    Mixer mixer;
    mixer.Read();
    if (HasNewBass()) {
        CallBass(kBassOpenNew, kUsualDevice, kSamplesPerSecond, 0, window, 0);
        CallBass(kBassSetting, kBufferSetting, kBufferLength);
    } else {
        CallBass(kBassOpen, kAnyDevice, kSamplesPerSecond, 0, window);
    }
    mixer.Write();
    CallBass(kBassStart);
    mixer.Close();
    player->loudest = kLoudest;
    player->moduleFlags = HasNewBass() ? kRamping | kRepeat : kRepeat;
    return player;
}
REPLACE(0x62C640, 4, BassMusicInterface_Construct, ecx, s0)

void BassMusicInterface_FreeMap(PieceTree* pieces) {
    Pieces_Destruct(pieces);
    Library_Delete(pieces->owner);
}
REPLACE_VOID(0x62C8B0, 0, BassMusicInterface_FreeMap, ecx)

void BassMusicInterface_Destruct(BassPlayer* player) {
    player->table = kBassMusicTable;
    CallBass(kBassHaltAll);
    CallBass(kBassClose);
    Bass_ReleaseReference();
    BassMusicInterface_FreeMap(&player->pieces);
    MusicInterface_Destruct(player);
}
REPLACE_VOID(0x62C910, 0, BassMusicInterface_Destruct, ecx)

BassPlayer* BassMusicInterface_Delete(BassPlayer* player, int how) {
    BassMusicInterface_Destruct(player);
    if (how & 1) Library_Delete(player);
    return player;
}
REPLACE(0x62C880, 4, BassMusicInterface_Delete, ecx, s0)

void FModMusicInterface_FreeMap(PieceTree* pieces) {
    FmodPieces_Destruct(pieces);
    Library_Delete(pieces->owner);
}
REPLACE_VOID(0x62E460, 0, FModMusicInterface_FreeMap, ecx)

void FModMusicInterface_Destruct(FmodPlayer* player) {
    player->table = kFmodMusicTable;
    FMod_ReleaseReference();
    FModMusicInterface_FreeMap(&player->pieces);
    MusicInterface_Destruct(player);
}
REPLACE_VOID(0x62E4D0, 0, FModMusicInterface_Destruct, ecx)

FmodPlayer* FModMusicInterface_Delete(FmodPlayer* player, int how) {
    FModMusicInterface_Destruct(player);
    if (how & 1) Library_Delete(player);
    return player;
}
REPLACE(0x62E430, 4, FModMusicInterface_Delete, ecx, s0)
}  // namespace pvzre
