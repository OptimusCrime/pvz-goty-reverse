// The files of the music, loaded from the archive (re/music.md).
#include <algorithm>
#include <string_view>

#include "game/app/app_originals.h"
#include "framework/sound/sound_shared.h"

namespace pvzre {
Piece* BassMusicInfo_Construct(Piece* piece);
int Tune_Handle(Music* music, int copy);

namespace {
// A file of the archive, or beside it if there is none.
struct ArchiveFile;
ORIGINAL(0x460410, ArchiveFile*, Pak_FileOpen, (const char* name), REG(eax, 0))
ORIGINAL(0x460470, int, Pak_CloseFile, (ArchiveFile* file), REG(esi, 0))
ORIGINAL(0x4604B0, int, Pak_Seek, (ArchiveFile* file, int from), REG(edi, 0) REG(esi, 1))
ORIGINAL(0x4604E0, int, Pak_Tell, (ArchiveFile* file), REG(esi, 0))
ORIGINAL(0x460510, int, Pak_Read, (void* to, int size, ArchiveFile* file), REG(ebx, 0) REG(edi, 1) REG(esi, 2))
ORIGINAL(0x68EAD7, char*, NewArray, (int size), STACK(0))
ORIGINAL(0x6A00DB, void, FreeArray, (void* block), STACK(0))
struct NumberedPiece { int number; int unused; Piece piece; };
struct Inserted { PiecePlace place; bool isNew; };
ORIGINAL(0x461C50, Inserted*, Pieces_Insert, (Inserted* result, PieceTree* pieces, const NumberedPiece* piece), STACK(2) STACK(1) REG(ebx, 0))

enum Copy { kMainCopy = 2, kDrumsCopy = 3, kCreditsCopy = 4 };
enum BassCall : int { kLoadModuleOld = 0x88, kLoadModule = 0x8C, kLoadStream = 0x94, kSetAttribute = 0xA8 };
constexpr int kFromEnd = 2, kFromStart = 0, kFromMemory = 1;
constexpr int kInterpolation = 2, kGood = 4;  // of the samples of a score
constexpr int kWork = 3500;                   // what a file counts in the bar of the title
inline char** const g_streamsInMemory = reinterpret_cast<char**>(0x731C60);  // these are read while they play

char Lower(char letter) { return letter >= 'A' && letter <= 'Z' ? static_cast<char>(letter - 'A' + 'a') : letter; }
bool EndsOn(const Text* file, std::string_view ending) {
    const std::string_view name(Letters(file), file->size);
    const std::size_t dot = name.rfind('.');
    return dot != name.npos && std::ranges::equal(name.substr(dot + 1), ending, {}, Lower);
}
int LoadModule(const BassPlayer& player, const char* data) {
    if (HasNewBass()) return CallBass(kLoadModule, kFromMemory, data, 0, 0, player.moduleFlags, 0);
    return CallBass(kLoadModuleOld, kFromMemory, data, 0, 0, player.moduleFlags);
}
BassPlayer& PlayerOf(const Music* music) { return *static_cast<BassPlayer*>(music->app->musicOutput); }
}  // namespace

// Recordings stay in memory as they are, scores are taken over by the library. False: there is no such file or the library does not take it.
bool Music_LoadFile(const Text* name, Music* music, int copy) {
    BassPlayer& player = PlayerOf(music);
    const bool recording = EndsOn(name, "wav") || EndsOn(name, "ogg") || EndsOn(name, "mp3");
    ArchiveFile* const file = Pak_FileOpen(Letters(name));
    if (!file) return false;
    Pak_Seek(file, kFromEnd);
    const int size = Pak_Tell(file);
    Pak_Seek(file, kFromStart);
    char* const data = NewArray(size);
    Pak_Read(data, size, file);
    Pak_CloseFile(file);

    NumberedPiece loaded;
    loaded.number = copy;
    BassMusicInfo_Construct(&loaded.piece);
    if (recording) {
        loaded.piece.stream = CallBass(kLoadStream, kFromMemory, data, 0, size, 0);
        if (loaded.piece.stream) g_streamsInMemory[copy] = data;
        else FreeArray(data);
    } else {
        loaded.piece.module = LoadModule(player, data);
        FreeArray(data);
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
const char* NameAt(std::uintptr_t address) { return reinterpret_cast<const char*>(address); }
}  // namespace

void Music_LoadAll(Music* music) {
    constexpr std::uintptr_t kMainFile = 0x6F2138, kDrumsFile = 0x6F2150;
    LoadCopy(music, NameAt(kMainFile), kMainCopy);
    FieldAt<int>(music->app, 0x57C) += kWork;
    LoadCopy(music, NameAt(kDrumsFile), kDrumsCopy);
    FieldAt<int>(music->app, 0x57C) += kWork;
}
REPLACE_VOID(0x460BF0, 0, Music_LoadAll, ecx)

void Music_LoadCredits(Music* music) {
    constexpr std::uintptr_t kSongFile = 0x6F216C;
    PieceTree& pieces = PlayerOf(music).pieces;
    if (FindPiece(pieces, kCreditsCopy) == pieces.head) LoadCopy(music, NameAt(kSongFile), kCreditsCopy);
}
REPLACE_VOID(0x460D20, 0, Music_LoadCredits, esi)
}  // namespace pvzre
