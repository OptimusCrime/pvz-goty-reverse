// The loudness of the computer through the mixer of Windows, and making and deleting the players of music (re/framework_app.md).
#include "framework/sound/sound_library_calls.h"

namespace pvzre {
namespace {
// Where the original keeps the addresses of the mixer's functions.
void* const g_mixerCalls = reinterpret_cast<void*>(0x6D5410);
enum MixerCall : int { kOpen = 0, kControls = 4, kRead = 8, kLine = 0xC, kClose = 0x10, kAbilities = 0x18, kWrite = 0x1C };
constexpr std::uint32_t kWaveLine = 0x1008, kLoudness = 0x50030001;  // the line of the program's sound, the kind of control
constexpr int kLineByKind = 3, kOneControlByKind = 2;
constexpr double kFullLoudness = 65535;

// The records of the mixer, as Windows wants them.
struct Line { std::uint32_t size, unused[2], id, unused2[2], kind, unused3[35]; };
static_assert(sizeof(Line) == 0xA8);
struct Control { std::uint32_t size, id, unused[35]; };
static_assert(sizeof(Control) == 0x94);
struct Controls { std::uint32_t size, line, kind, count, controlSize; Control* controls; };
struct Details { std::uint32_t size, control, channels, items, itemSize; std::uint32_t* values; };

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

void* const kPlayerTable = reinterpret_cast<void*>(0x702CA4);
void* const kBassPlayerTable = reinterpret_cast<void*>(0x702CFC);
void* const kFmodPlayerTable = reinterpret_cast<void*>(0x702D54);
constexpr int kSamplesPerSecond = 44100, kBufferSetting = 0, kBufferLength = 2000, kUsualDevice = 1, kAnyDevice = -1;
constexpr int kLoudest = 40, kLoudestFmod = 100;
constexpr int kRepeat = 4, kRamping = 0x200;
}  // namespace

ORIGINAL(0x6307E0, void, Pieces_Construct, (PieceTree* pieces, void* order, void* memory), STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x619870, void, FmodPieces_Construct, (PieceTree* pieces, void* order, void* memory), STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x62DC90, MusicLibrary*, FMod_Load, (MusicLibrary* fmod, const char* file), STACK(1) REG(ecx, 0))
ORIGINAL(0x6308E0, void, Pieces_Destruct, (PieceTree* pieces), REG(ecx, 0))
ORIGINAL(0x630D50, void, FmodPieces_Destruct, (PieceTree* pieces), REG(ecx, 0))
ORIGINAL(0x62BAB0, MusicLibrary*, Bass_Load, (MusicLibrary* bass, const char* file), STACK(1) REG(ecx, 0))
ORIGINAL(0x6A1EC4, void, Program_End, (int result), STACK(0))

double DSoundManager_GetMasterVolume(SoundManager*) {
    Mixer mixer;
    mixer.Read();
    mixer.Close();
    return mixer.value / kFullLoudness;
}
REPLACE_VOID(0x62B110, 0, DSoundManager_GetMasterVolume, ecx)

void DSoundManager_SetMasterVolume(SoundManager*, double volume) {
    Mixer mixer;
    mixer.value = static_cast<std::uint32_t>(static_cast<std::int64_t>(kFullLoudness * volume));
    mixer.Write();
    mixer.Close();
}
REPLACE_VOID(0x62B240, 8, DSoundManager_SetMasterVolume, ecx, s0, s1)

MusicPlayer* MusicInterface_Construct(MusicPlayer* player) {
    player->table = kPlayerTable;
    return player;
}
REPLACE(0x62FC70, 0, MusicInterface_Construct, ecx)

void MusicInterface_Destruct(MusicPlayer* player) { player->table = kPlayerTable; }
REPLACE_VOID(0x62FCC0, 0, MusicInterface_Destruct, ecx)

MusicPlayer* MusicInterface_Delete(MusicPlayer* player, int how) {
    MusicInterface_Destruct(player);
    if (how & 1) Widget_FreeBlock(player);
    return player;
}
REPLACE(0x62FC90, 4, MusicInterface_Delete, ecx, s0)

// Loads a library for the first that needs it; without it the program ends.
namespace {
using Load = MusicLibrary* (*)(MusicLibrary* library, const char* file);
void Take(void*& library, int users, int size, Load load, int file, int complaint) {
    void* const countUp = reinterpret_cast<void*>(0x6D5164);
    constexpr int kStopSign = 0x10;
    CallLibrary<int>(countUp, 0, reinterpret_cast<int*>(users));
    if (library) return;
    void* block = Widget_NewBlock(size);
    library = block ? load(static_cast<MusicLibrary*>(block), reinterpret_cast<const char*>(file)) : nullptr;
    if (static_cast<MusicLibrary*>(library)->library) return;
    ShowError(reinterpret_cast<const char*>(complaint), reinterpret_cast<const char*>(0x6EE648), kStopSign);
    Program_End(0);
}
}  // namespace

void Bass_AddReference() { Take(g_scorePlayer, 0x731D88, 0xD4, Bass_Load, 0x702560, 0x70256C); }
REPLACE_VOID(0x62C510, 0, Bass_AddReference, ecx)

void FMod_AddReference() { Take(g_fmod, 0x731D90, 0x80, FMod_Load, 0x702B64, 0x702B70); }
REPLACE_VOID(0x62E250, 0, FMod_AddReference, ecx)

FmodPlayer* FModMusicInterface_Construct(FmodPlayer* player, void*) {
    MusicInterface_Construct(player);
    player->table = kFmodPlayerTable;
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
    player->table = kBassPlayerTable;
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
    Widget_FreeBlock(pieces->owner);
}
REPLACE_VOID(0x62C8B0, 0, BassMusicInterface_FreeMap, ecx)

void BassMusicInterface_Destruct(BassPlayer* player) {
    player->table = kBassPlayerTable;
    CallBass(kBassHaltAll);
    CallBass(kBassClose);
    Bass_ReleaseReference();
    BassMusicInterface_FreeMap(&player->pieces);
    MusicInterface_Destruct(player);
}
REPLACE_VOID(0x62C910, 0, BassMusicInterface_Destruct, ecx)

BassPlayer* BassMusicInterface_Delete(BassPlayer* player, int how) {
    BassMusicInterface_Destruct(player);
    if (how & 1) Widget_FreeBlock(player);
    return player;
}
REPLACE(0x62C880, 4, BassMusicInterface_Delete, ecx, s0)

void FModMusicInterface_FreeMap(PieceTree* pieces) {
    FmodPieces_Destruct(pieces);
    Widget_FreeBlock(pieces->owner);
}
REPLACE_VOID(0x62E460, 0, FModMusicInterface_FreeMap, ecx)

void FModMusicInterface_Destruct(FmodPlayer* player) {
    player->table = kFmodPlayerTable;
    FMod_ReleaseReference();
    FModMusicInterface_FreeMap(&player->pieces);
    MusicInterface_Destruct(player);
}
REPLACE_VOID(0x62E4D0, 0, FModMusicInterface_Destruct, ecx)

FmodPlayer* FModMusicInterface_Delete(FmodPlayer* player, int how) {
    FModMusicInterface_Destruct(player);
    if (how & 1) Widget_FreeBlock(player);
    return player;
}
REPLACE(0x62E430, 4, FModMusicInterface_Delete, ecx, s0)
}  // namespace pvzre
