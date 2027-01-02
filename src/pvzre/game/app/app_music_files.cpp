// The files of the music, loaded from the archive (re/music.md).
#include <algorithm>
#include <string_view>

#include "framework/containers/container_functions.h"
#include "game_data.h"
#include "framework/library.h"
#include "game/app/app_originals.h"
#include "framework/misc/archive.h"
#include "framework/sound/sound_shared.h"

namespace pvzre {
Piece* BassMusicInfo_Construct(Piece* piece);
int Tune_Handle(Music* music, int copy);
ArchiveFile* Pak_FileOpen460410(const char* name);
int Pak_CloseFile(ArchiveFile* file);
int Pak_Seek(ArchiveFile* file, int from);
int Pak_Tell(ArchiveFile* file);
int Pak_Read(void* room, int count, ArchiveFile* file);

namespace {
struct NumberedPiece { int number; int unused; Piece piece; };
struct Inserted { PiecePlace place; bool isNew; };
inline Inserted* Pieces_Insert(Inserted* result, PieceTree* pieces, const NumberedPiece* piece) { return Same<Inserted*>(containers::GameMusicMap_Add, pieces, result, piece); }

enum Copy { kMainCopy = 2, kDrumsCopy = 3, kCreditsCopy = 4 };
enum BassCall : int { kLoadModuleOld = 0x88, kLoadModule = 0x8C, kLoadStream = 0x94, kSetAttribute = 0xA8 };
constexpr int kFromEnd = 2, kFromStart = 0, kFromMemory = 1;
constexpr int kInterpolation = 2, kGood = 4;  // of the samples of a score
constexpr int kWork = 3500;                   // what a file counts in the bar of the title
inline constexpr GamePlace<char*> g_streamsInMemory{0x731C60};  // these are read while they play

char Lower(char letter) { return letter >= 'A' && letter <= 'Z' ? static_cast<char>(letter - 'A' + 'a') : letter; }
bool EndsOn(const Text* file, std::string_view ending) {
    const std::string_view name(Letters(file), file->size);
    const std::size_t dot = name.rfind('.');
    return dot != name.npos && std::ranges::equal(name.substr(dot + 1), ending, {}, Lower);
}
int LoadModule(const BassPlayer& player, const char* data, int size) {
    if (HasNewBass()) return CallBass(kLoadModule, kFromMemory, data, 0, ScoreLength(size), player.moduleFlags, 0);
    return CallBass(kLoadModuleOld, kFromMemory, data, 0, ScoreLength(size), player.moduleFlags);
}
BassPlayer& PlayerOf(const Music* music) { return *static_cast<BassPlayer*>(music->app->musicOutput); }
}  // namespace

// Recordings stay in memory as they are, scores are taken over by the library. False: there is no such file or the library does not take it.
bool Music_LoadFile(const Text* name, Music* music, int copy) {
    BassPlayer& player = PlayerOf(music);
    const bool recording = EndsOn(name, "wav") || EndsOn(name, "ogg") || EndsOn(name, "mp3");
    ArchiveFile* const file = Pak_FileOpen460410(Letters(name));
    if (!file) return false;
    Pak_Seek(file, kFromEnd);
    const int size = Pak_Tell(file);
    Pak_Seek(file, kFromStart);
    char* const data = static_cast<char*>(Library_NewArray(size));
    Pak_Read(data, size, file);
    Pak_CloseFile(file);

    NumberedPiece loaded;
    loaded.number = copy;
    BassMusicInfo_Construct(&loaded.piece);
    if (recording) {
        loaded.piece.stream = CallBass(kLoadStream, kFromMemory, data, 0, size, 0);
        if (loaded.piece.stream) g_streamsInMemory[copy] = data;
        else Library_DeleteArray(data);
    } else {
        loaded.piece.module = LoadModule(player, data, size);
        Library_DeleteArray(data);
    }
    if (!loaded.piece.Handle()) return false;
    Inserted place;
    Pieces_Insert(&place, &player.pieces, &loaded);  // one that is there already stays
    return true;
}
REPLACE(0x4605A0, 8, Music_LoadFile, ecx, s0, s1)

namespace {
void LoadCopy(Music* music, const char* name, int copy) {
    const OwnText file(name);
    if (!Music_LoadFile(&file, music, copy)) music->off = true;
    else CallBass(kSetAttribute, Tune_Handle(music, copy), kInterpolation, kGood);
}
}  // namespace

void Music_LoadAll(Music* music) {
    constexpr std::uintptr_t kMainFile = 0x6F2138, kDrumsFile = 0x6F2150;
    LoadCopy(music, GameText(kMainFile), kMainCopy);
    music->app->loadingDone += kWork;
    LoadCopy(music, GameText(kDrumsFile), kDrumsCopy);
    music->app->loadingDone += kWork;
}
REPLACE_VOID(0x460BF0, 0, Music_LoadAll, ecx)

void Music_LoadCredits(Music* music) {
    constexpr std::uintptr_t kSongFile = 0x6F216C;
    PieceTree& pieces = PlayerOf(music).pieces;
    if (FindPiece(pieces, kCreditsCopy) == pieces.head) LoadCopy(music, GameText(kSongFile), kCreditsCopy);
}
REPLACE_VOID(0x460D20, 0, Music_LoadCredits, esi)
}  // namespace pvzre
