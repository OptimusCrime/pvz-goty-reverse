// Music through FMOD, which this edition never uses: the same as sound_music.cpp with another library (re/framework_sound.md).
#include "framework/sound/sound_library_calls.h"

namespace pvzre {
namespace {
constexpr int kFromBeginning = -1;
constexpr int kModeOnce = 1, kModeRepeat = 2;

PieceNode* Find(FmodPlayer* player, int number) {
    PieceNode* node = FindPiece(player->pieces, number);
    return node == player->pieces.head ? nullptr : node;
}
void PassVolume(FmodPlayer* player, PieceNode& node) {
    Piece& piece = node.piece;
    if (piece.stream) CallFmod(kFmodStreamVolume, piece.stream, static_cast<int>(player->volume * piece.volume * player->loudestStream));
    else CallFmod(kFmodModuleVolume, node.number, static_cast<int>(player->volume * piece.volume * player->loudestModule));
}
void Stop(PieceNode& node) {
    if (node.piece.stream) CallFmod(kFmodStopStream, node.piece.stream);
    else CallFmod(kFmodStopModule, node.number);
}
void Pause(FmodPlayer* player, int number, int halted) {
    PieceNode* node = Find(player, number);
    if (!node) return;
    if (node->piece.stream) CallFmod(kFmodPauseStream, node->piece.stream, halted);
    else CallFmod(kFmodPauseModule, number, halted);
}
void StartModule(PieceNode& node) {
    CallFmod(kFmodPlayModule, node.number, node.piece.module);
    CallFmod(kFmodRepeatModule, node.number, node.piece.repeats ? kModeRepeat : kModeOnce);
}
}  // namespace

Piece* FModMusicInfo_Construct(Piece* piece) {
    piece->module = piece->stream = 0;
    piece->volume = piece->change = 0;
    piece->highest = 1;
    piece->stopsWhenSilent = piece->repeats = false;
    return piece;
}
REPLACE(0x62E340, 0, FModMusicInfo_Construct, ecx)

void FModMusicInterface_PlayMusic(FmodPlayer* player, int number, int place, bool once) {
    PieceNode* node = Find(player, number);
    if (!node) return;
    Piece& piece = node->piece;
    piece.volume = piece.highest;
    piece.change = 0;
    if (piece.stream) {
        PassVolume(player, *node);
        CallFmod(kFmodStreamMode, piece.stream, once ? kModeOnce : kModeRepeat);
        CallFmod(kFmodPlayStream, piece.stream);
        CallFmod(kFmodStreamPlace, piece.stream, place);
    } else {
        StartModule(*node);
        PassVolume(player, *node);
    }
}
REPLACE_VOID(0x62F040, 12, FModMusicInterface_PlayMusic, ecx, s0, s1, s2)

void FModMusicInterface_PauseMusic(FmodPlayer* player, int number) { Pause(player, number, 1); }
REPLACE_VOID(0x62F1E0, 4, FModMusicInterface_PauseMusic, ecx, s0)

void FModMusicInterface_ResumeMusic(FmodPlayer* player, int number) { Pause(player, number, 0); }
REPLACE_VOID(0x62F2A0, 4, FModMusicInterface_ResumeMusic, ecx, s0)

void FModMusicInterface_StopMusic(FmodPlayer* player, int number) {
    PieceNode* node = Find(player, number);
    if (!node) return;
    node->piece.volume = 0;
    Stop(*node);
}
REPLACE_VOID(0x62F360, 4, FModMusicInterface_StopMusic, ecx, s0)

void FModMusicInterface_StopAllMusic(FmodPlayer* player) {
    ForEachPiece(player->pieces, [](PieceNode& node) {
        node.piece.volume = 0;
        Stop(node);
    });
}
REPLACE_VOID(0x62F420, 0, FModMusicInterface_StopAllMusic, ecx)

// What plays already goes on. "Stop when faded" is not touched here, unlike with BASS.
void FModMusicInterface_FadeIn(FmodPlayer* player, int number, int place, double step, bool once) {
    PieceNode* node = Find(player, number);
    if (!node) return;
    Piece& piece = node->piece;
    piece.change = step;
    if (piece.stream) {
        PassVolume(player, *node);
        CallFmod(kFmodStreamMode, piece.stream, once ? kModeOnce : kModeRepeat);
        if (!static_cast<char>(CallFmod(kFmodStreamPlays, piece.stream))) CallFmod(kFmodPlayStream, piece.stream);
        if (place != kFromBeginning) CallFmod(kFmodStreamPlace, piece.stream, place);
    } else {
        if (!static_cast<char>(CallFmod(kFmodModulePlays, number))) StartModule(*node);
        PassVolume(player, *node);
    }
}
REPLACE_VOID(0x62F4F0, 20, FModMusicInterface_FadeIn, ecx, s0, s1, s2, s3, s4)

void FModMusicInterface_FadeOut(FmodPlayer* player, int number, bool stops, double step) {
    PieceNode* node = Find(player, number);
    if (!node) return;
    node->piece.change = -step;
    node->piece.stopsWhenSilent = stops;
}
REPLACE_VOID(0x62F6B0, 16, FModMusicInterface_FadeOut, ecx, s0, s1, s2, s3)

void FModMusicInterface_FadeOutAll(FmodPlayer* player, bool stops, double step) {
    ForEachPiece(player->pieces, [=](PieceNode& node) {
        node.piece.change = -step;
        node.piece.stopsWhenSilent = stops;
    });
}
REPLACE_VOID(0x62F750, 12, FModMusicInterface_FadeOutAll, ecx, s0, s1, s2)

void FModMusicInterface_SetVolume(FmodPlayer* player, double volume) {
    player->volume = volume;
    ForEachPiece(player->pieces, [=](PieceNode& node) { PassVolume(player, node); });
}
REPLACE_VOID(0x62F800, 8, FModMusicInterface_SetVolume, ecx, s0, s1)

void FModMusicInterface_SetSongVolume(FmodPlayer* player, int number, double volume) {
    PieceNode* node = Find(player, number);
    if (!node) return;
    node->piece.volume = volume;
    PassVolume(player, *node);
}
REPLACE_VOID(0x62F910, 12, FModMusicInterface_SetSongVolume, ecx, s0, s1, s2)

// Asks only for streams: a module has the stream 0.
bool FModMusicInterface_IsPlaying(FmodPlayer* player, int number) {
    PieceNode* node = Find(player, number);
    return node && static_cast<char>(CallFmod(kFmodStreamPlays, node->piece.stream));
}
REPLACE(0x62FA10, 4, FModMusicInterface_IsPlaying, ecx, s0)

void FModMusicInterface_Update(FmodPlayer* player) {
    ForEachPiece(player->pieces, [=](PieceNode& node) {
        Piece& piece = node.piece;
        if (piece.change == 0) return;
        piece.volume += piece.change;
        if (piece.highest < piece.volume) {
            piece.volume = piece.highest;
            piece.change = 0;
        } else if (0 > piece.volume) {
            piece.volume = piece.change = 0;
            if (piece.stopsWhenSilent) Stop(node);
        }
        PassVolume(player, node);
    });
}
REPLACE_VOID(0x62FAC0, 0, FModMusicInterface_Update, ecx)
}  // namespace pvzre
