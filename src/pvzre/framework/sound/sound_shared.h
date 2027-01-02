#pragma once
// Sounds and music of the framework: the managers' fields and how their libraries are called (re/framework_sound.md).
// DirectSound, the mixer of Windows, BASS and FMOD stay calls: nothing of them is rewritten.
#include <cstdint>

#include "layout.h"
#include "game_data.h"
#include "game/records.h"
#include "game/tables.h"
#include "framework/widgets/widget_shared.h"  // new and free of the original
#include "replace.h"

namespace pvzre {
struct SoundManager;

constexpr int kSounds = 256, kVoices = 32;

// Objects of DirectSound: a table of functions that take the object as their first argument.
template <class Result, class... Arguments> Result CallSound(void* object, int place, Arguments... arguments) {
    return CallLibrary<Result>(*static_cast<void**>(object), place, object, arguments...);
}
enum SoundDeviceCall : int { kDeviceCopy = 0x14, kDeviceShare = 0x18 };
enum BufferCall : int { kBufferRelease = 8, kBufferRate = 0x20, kBufferState = 0x24, kBufferPlay = 0x30, kBufferPlace = 0x34, kBufferVolume = 0x3C, kBufferPan = 0x40, kBufferSetRate = 0x44, kBufferStop = 0x48 };

// One playing copy of a sound.
struct Voice {
    void* table;
    SoundManager* manager;
    void* source;           // the buffer it was copied from
    void* buffer;           // its own; none: it is silent and never plays
    bool endsItself;        // is given up once it has played out
    bool played, givenUp;
    int basePan;            // of the list of sounds
    Real baseVolume;
    int pan;
    Real volume;
    std::uint32_t rate;     // samples a second
};
static_assert(In32Bits(sizeof(Voice) == 0x38));
struct SoundManager {
    void* table;
    void* sounds[kSounds];      // buffers with the loaded files
    Text names[kSounds];
    void* mainBuffer;
    int fileTimes[kSounds];
    Real baseVolumes[kSounds];
    int basePans[kSounds];
    Voice* voices[kVoices];
    Real volume;
    std::uint32_t lastCleared;  // when voices no longer needed were removed
    void* device;               // DirectSound; none: no sound
    bool hasFmod;
};
static_assert(In32Bits(offsetof(SoundManager, names) == 0x404 && offsetof(SoundManager, mainBuffer) == 0x2004 && offsetof(SoundManager, baseVolumes) == 0x2408));
static_assert(In32Bits(offsetof(SoundManager, voices) == 0x3008 && offsetof(SoundManager, volume) == 0x3088 && offsetof(SoundManager, device) == 0x3094));

// A piece of music of either library.
struct Piece {
    std::uint32_t module, stream;
    Real volume, change, highest;  // change: added at each update
    bool stopsWhenSilent;
    bool repeats;                    // only with FMOD
    std::uint32_t Handle() const { return module ? module : stream; }
};
static_assert(sizeof(Piece) == 0x28);

// The pieces by number: a sorted tree, whose head stands for the end.
struct PieceNode {
    PieceNode* left; PieceNode* up; PieceNode* right;
    alignas(8) int number;
    int unused;
    Piece piece;
    bool red, isHead;
};
static_assert(In32Bits(offsetof(PieceNode, piece) == 0x18 && offsetof(PieceNode, isHead) == 0x41));
struct PieceTree { void* owner; int unused[5]; PieceNode* head; int count; };
static_assert(In32Bits(sizeof(PieceTree) == 0x20));
struct PiecePlace { void* owner; PieceNode* node; };

struct MusicPlayer { void* table; PieceTree pieces; };
struct BassPlayer : MusicPlayer { int loudest; int moduleFlags; };
struct FmodPlayer : MusicPlayer { int unused; Real volume; int loudestStream, loudestModule; };
static_assert(In32Bits(sizeof(BassPlayer) == 0x2C && offsetof(FmodPlayer, volume) == 0x28 && offsetof(FmodPlayer, loudestModule) == 0x34));

PieceNode* FindPiece(PieceTree& pieces, int number);  // the head if there is none
PieceNode* NextPiece(PieceNode* node);
template <class Work> void ForEachPiece(PieceTree& pieces, Work work) {
    for (PieceNode* node = pieces.head->left; node != pieces.head; node = NextPiece(node)) work(*node);
}

// The two libraries: a record with the addresses of their functions.
inline void*& g_fmod = GameVariable<void*>(0x731D8C);
struct MusicLibrary { void* table; void* library; bool isNew; };  // isNew: BASS 2.2 and later
inline bool HasNewBass() { return static_cast<MusicLibrary*>(g_scorePlayer)->isNew; }
template <class... Arguments> int CallBass(int place, Arguments... arguments) { return CallLibrary<int>(g_scorePlayer, place, arguments...); }
template <class... Arguments> int CallFmod(int place, Arguments... arguments) { return CallLibrary<int>(g_fmod, place, arguments...); }

// Where the original keeps the addresses of functions of Windows.
inline constexpr WindowsPlace g_messageBox{0x6D52A4};
inline void ShowError(const char* words, const char* heading, int look) { CallLibrary<int>(g_messageBox, 0, static_cast<void*>(nullptr), words, heading, look); }

int DSoundManager_VolumeToDecibel(SoundManager* manager, Real volume);
void DSoundInstance_RehupVolume(Voice* voice);
void DSoundManager_ReleaseFreeChannels(SoundManager* manager);
void DSoundManager_ReleaseChannels(SoundManager* manager);
void DSoundManager_ReleaseSounds(SoundManager* manager);
Voice* DSoundInstance_Construct(Voice* voice, SoundManager* manager, void* source);
void FMod_ReleaseReference();
// For a score in memory: BASS finds its end by itself and is told none, as in the original; the portable program's player has to know it (src/portable/music.cpp).
inline int ScoreLength([[maybe_unused]] int bytes) {
#ifdef PVZRE_PORTABLE
    return bytes;
#else
    return 0;
#endif
}
}  // namespace pvzre
