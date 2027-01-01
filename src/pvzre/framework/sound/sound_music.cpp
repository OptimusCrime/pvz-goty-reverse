// Music through BASS: pieces by number, each a module or a stream; start, stop, halt, fading, volumes (re/framework_sound.md).
#include "framework/containers/container_functions.h"
#include "framework/sound/sound_library_calls.h"

namespace pvzre {
namespace {
constexpr int kFromBeginning = -1;
constexpr std::uint32_t kRepeat = 4, kRamping = 0x200, kPlaceResets = 0x8000;
constexpr int kKeepRate = -1, kKeepPan = -101;
constexpr int kPlays = 1, kHalted = 3;
constexpr int kStreamsSetting = 5, kModulesSetting = 6;

Piece* Find(BassPlayer* player, int number) {
    PieceNode* node = FindPiece(player->pieces, number);
    return node == player->pieces.head ? nullptr : &node->piece;
}
void PassVolume(Piece& piece) { CallBass(kBassSound, piece.Handle(), kKeepRate, static_cast<int>(piece.volume * kPercent), kKeepPan); }
void Free(Piece& piece) {
    if (piece.stream) CallBass(kBassFreeStream, piece.stream);
    else if (piece.module) CallBass(kBassFreeModule, piece.module);
}
void StartStream(Piece& piece, int place, bool once) {
    Bass_PlayWithFlags(TheBass(), piece.stream, place != kFromBeginning, once ? 0 : kRepeat);
    if (place > 0) CallBass(kBassSetPlace, piece.stream, static_cast<std::int64_t>(place));
}
}  // namespace

PieceNode* FindPiece(PieceTree& pieces, int number) {
    PieceNode* found = pieces.head;
    for (PieceNode* node = pieces.head->up; !node->isHead;) {
        if (node->number < number) {
            node = node->right;
        } else {
            found = node;
            node = node->left;
        }
    }
    return found == pieces.head || number < found->number ? pieces.head : found;
}

PieceNode* NextPiece(PieceNode* node) {
    if (!node->right->isHead) {
        for (node = node->right; !node->left->isHead;) node = node->left;
        return node;
    }
    PieceNode* up = node->up;
    for (; !up->isHead && node == up->right; up = up->up) node = up;
    return up;
}

Piece* BassMusicInfo_Construct(Piece* piece) {
    piece->volume = piece->change = 0;
    piece->highest = 1;
    piece->stopsWhenSilent = false;
    piece->module = piece->stream = 0;
    return piece;
}
REPLACE(0x62C600, 0, BassMusicInfo_Construct, ecx)

void BassMusicInterface_PlayMusic(BassPlayer* player, int number, int place, bool once) {
    Piece* piece = Find(player, number);
    if (!piece) return;
    piece->volume = piece->highest;
    piece->change = 0;
    piece->stopsWhenSilent = once;
    PassVolume(*piece);
    CallBass(kBassStop, piece->Handle());
    if (piece->module) {
        const std::uint32_t flags = once ? 0 : kRepeat;
        Bass_PlayAt(TheBass(), piece->module, place, HasNewBass() ? flags | kPlaceResets | kRamping : flags, 1);
    } else {
        StartStream(*piece, place, once);
    }
}
REPLACE_VOID(0x62CCD0, 12, BassMusicInterface_PlayMusic, ecx, s0, s1, s2)

void BassMusicInterface_StopMusic(BassPlayer* player, int number) {
    Piece* piece = Find(player, number);
    if (!piece) return;
    piece->volume = 0;
    CallBass(kBassStop, piece->Handle());
}
REPLACE_VOID(0x62CE80, 4, BassMusicInterface_StopMusic, ecx, s0)

void BassMusicInterface_StopAllMusic(BassPlayer* player) {
    ForEachPiece(player->pieces, [](PieceNode& node) {
        node.piece.volume = 0;
        CallBass(kBassStop, node.piece.Handle());
    });
}
REPLACE_VOID(0x62CF20, 0, BassMusicInterface_StopAllMusic, ecx)

inline void Pieces_Erase(PieceTree* pieces, PiecePlace* next, void* owner, PieceNode* node) { pvzre::containers::BassMusicMap_Erase(reinterpret_cast<containers::MusicMap*>(pieces), reinterpret_cast<containers::MusicMap::Place*>(next), containers::PlaceAt<containers::MusicMap::Place>(owner, node)); }
inline void Pieces_EraseAll(PieceTree* pieces) { return Same<void>(containers::BassMusicMap_Clear, pieces); }

void BassMusicInterface_UnloadMusic(BassPlayer* player, int number) {
    constexpr int kStopOne = 0xC;
    CallVirtual<void>(player, kStopOne, number);
    PieceNode* node = FindPiece(player->pieces, number);
    if (node == player->pieces.head) return;
    Free(node->piece);
    PiecePlace next;
    Pieces_Erase(&player->pieces, &next, player->pieces.owner, node);
}
REPLACE_VOID(0x62CFC0, 4, BassMusicInterface_UnloadMusic, ecx, s0)

void BassMusicInterface_UnloadAllMusic(BassPlayer* player) {
    constexpr int kStopAll = 0x18;
    CallVirtual<void>(player, kStopAll);
    ForEachPiece(player->pieces, [](PieceNode& node) { Free(node.piece); });
    Pieces_EraseAll(&player->pieces);
}
REPLACE_VOID(0x62D0A0, 0, BassMusicInterface_UnloadAllMusic, ecx)

void BassMusicInterface_PauseMusic(BassPlayer* player, int number) {
    if (Piece* piece = Find(player, number)) CallBass(kBassPause, piece->Handle());
}
REPLACE_VOID(0x62D160, 4, BassMusicInterface_PauseMusic, ecx, s0)

void BassMusicInterface_PauseAllMusic(BassPlayer* player) {
    ForEachPiece(player->pieces, [](PieceNode& node) {
        if (CallBass(kBassState, node.piece.Handle()) == kPlays) CallBass(kBassPause, node.piece.Handle());
    });
}
REPLACE_VOID(0x62D1F0, 0, BassMusicInterface_PauseAllMusic, ecx)

void BassMusicInterface_ResumeAllMusic(BassPlayer* player) {
    ForEachPiece(player->pieces, [](PieceNode& node) {
        if (CallBass(kBassState, node.piece.Handle()) == kHalted) Bass_Resume(TheBass(), node.piece.Handle());
    });
}
REPLACE_VOID(0x62D2C0, 0, BassMusicInterface_ResumeAllMusic, ecx)

void BassMusicInterface_ResumeMusic(BassPlayer* player, int number) {
    if (Piece* piece = Find(player, number)) Bass_Resume(TheBass(), piece->Handle());
}
REPLACE_VOID(0x62D390, 4, BassMusicInterface_ResumeMusic, ecx, s0)

// Starts with the volume it had and gets louder by a step at each update.
void BassMusicInterface_FadeIn(BassPlayer* player, int number, int place, double step, bool once) {
    Piece* piece = Find(player, number);
    if (!piece) return;
    piece->change = step;
    piece->stopsWhenSilent = once;
    CallBass(kBassStop, piece->Handle());
    PassVolume(*piece);
    if (piece->module) {
        const std::uint32_t flags = once ? 0 : kRepeat;
        if (place == kFromBeginning) Bass_PlayFromStart(TheBass(), piece->module);
        else Bass_PlayAt(TheBass(), piece->module, place, HasNewBass() ? flags | kRamping : flags, 1);
    } else {
        StartStream(*piece, place, once);
    }
}
REPLACE_VOID(0x62D420, 20, BassMusicInterface_FadeIn, ecx, s0, s1, s2, s3, s4)

void BassMusicInterface_FadeOut(BassPlayer* player, int number, bool stops, double step) {
    Piece* piece = Find(player, number);
    if (!piece) return;
    if (piece->volume != 0) piece->change = -step;
    piece->stopsWhenSilent = stops;
}
REPLACE_VOID(0x62D5E0, 16, BassMusicInterface_FadeOut, ecx, s0, s1, s2, s3)

void BassMusicInterface_FadeOutAll(BassPlayer* player, bool stops, double step) {
    ForEachPiece(player->pieces, [=](PieceNode& node) {
        node.piece.change = -step;
        node.piece.stopsWhenSilent = stops;
    });
}
REPLACE_VOID(0x62D670, 12, BassMusicInterface_FadeOutAll, ecx, s0, s1, s2)

// All pieces together, 0 to 1.
void BassMusicInterface_SetVolume(BassPlayer* player, double volume) {
    const int old = static_cast<int>(player->loudest * volume);
    if (HasNewBass()) {
        CallBass(kBassSetting, kModulesSetting, static_cast<int>(volume * kPercent));
        CallBass(kBassSetting, kStreamsSetting, static_cast<int>(volume * kPercent));
    } else {
        CallBass(kBassAllVolumes, old, old, old);
    }
}
REPLACE_VOID(0x62D6F0, 8, BassMusicInterface_SetVolume, ecx, s0, s1)

void BassMusicInterface_SetSongVolume(BassPlayer* player, int number, double volume) {
    Piece* piece = Find(player, number);
    if (!piece) return;
    piece->volume = volume;
    PassVolume(*piece);
}
REPLACE_VOID(0x62D770, 12, BassMusicInterface_SetSongVolume, ecx, s0, s1, s2)

void BassMusicInterface_SetSongMaxVolume(BassPlayer* player, int number, double highest) {
    Piece* piece = Find(player, number);
    if (!piece) return;
    piece->highest = highest;
    piece->volume = piece->volume < highest ? piece->volume : highest;
    PassVolume(*piece);
}
REPLACE_VOID(0x62D820, 12, BassMusicInterface_SetSongMaxVolume, ecx, s0, s1, s2)

bool BassMusicInterface_IsPlaying(BassPlayer* player, int number) {
    Piece* piece = Find(player, number);
    return piece && CallBass(kBassState, piece->Handle()) == kPlays;
}
REPLACE(0x62D900, 4, BassMusicInterface_IsPlaying, ecx, s0)

void BassMusicInterface_SetMusicAmplify(BassPlayer* player, int number, double amplify) {
    if (Piece* piece = Find(player, number)) Bass_SetAmplify(TheBass(), piece->Handle(), static_cast<int>(amplify * kPercent));
}
REPLACE_VOID(0x62D9A0, 12, BassMusicInterface_SetMusicAmplify, ecx, s0, s1, s2)

// The fading: louder up to the highest volume, softer down to nothing.
void BassMusicInterface_Update(BassPlayer* player) {
    ForEachPiece(player->pieces, [](PieceNode& node) {
        Piece& piece = node.piece;
        if (piece.change == 0) return;
        piece.volume += piece.change;
        if (piece.highest < piece.volume) {
            piece.volume = piece.highest;
            piece.change = 0;
        } else if (0 > piece.volume) {
            piece.volume = piece.change = 0;
            if (piece.stopsWhenSilent) CallBass(kBassStop, piece.Handle());
        }
        PassVolume(piece);
    });
}
REPLACE_VOID(0x62DA40, 0, BassMusicInterface_Update, ecx)

int BassMusicInterface_GetMusicOrder(BassPlayer* player, int number) {
    Piece* piece = Find(player, number);
    return piece ? CallBass(kBassOrder, piece->Handle()) : -1;
}
REPLACE(0x62DB90, 4, BassMusicInterface_GetMusicOrder, ecx, s0)
}  // namespace pvzre
