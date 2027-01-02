// Reading music, with BASS and with FMOD (re/framework_sound.md).
#include <algorithm>
#include <cstring>
#include <string_view>

#include "framework/containers/container_functions.h"
#include "framework/library.h"
#include "framework/sound/sound_files.h"
#include "framework/sound/sound_library_calls.h"

namespace pvzre {
Piece* BassMusicInfo_Construct(Piece* piece);
Piece* FModMusicInfo_Construct(Piece* piece);

namespace {
struct NumberedPiece { int number; int unused; Piece piece; };
static_assert(offsetof(NumberedPiece, piece) == 8);
struct AddedPiece { PiecePlace place; bool isNew; };
}  // namespace
// An entry that is there already stays as it is.
inline AddedPiece* BassPieces_Add(AddedPiece* result, PieceTree* pieces, const NumberedPiece* piece) { return Same<AddedPiece*>(containers::GameMusicMap_Add, pieces, result, piece); }
inline AddedPiece* FmodPieces_Add(PieceTree* pieces, AddedPiece* result, const NumberedPiece* piece) { return Same<AddedPiece*>(containers::MusicMap_Add, pieces, result, piece); }

namespace {
constexpr int kStreamFromFile = 0x94, kModuleOld = 0x88, kModuleNew = 0x8C;
constexpr int kFmodLoadSong = 0x60;

bool EndsWith(const Text& name, std::string_view ending) {  // behind the last dot, whatever the case
    const std::string_view whole(Letters(&name), name.size);
    const std::size_t dot = whole.rfind('.');
    if (dot == std::string_view::npos) return false;
    const auto lower = [](char letter) { return letter >= 'A' && letter <= 'Z' ? static_cast<char>(letter + ('a' - 'A')) : letter; };
    return std::ranges::equal(whole.substr(dot + 1), ending, {}, lower);
}
bool IsStream(const Text& name) { return EndsWith(name, "wav") || EndsWith(name, "ogg") || EndsWith(name, "mp3"); }
void AddPiece(FmodPlayer* player, const NumberedPiece& piece) {
    AddedPiece added;
    FmodPieces_Add(&player->pieces, &added, &piece);
}
}  // namespace

// What ends in wav, ogg or mp3 stays on the disk and is read while it plays; anything else is a score and is read whole.
bool BassMusicInterface_LoadMusic(BassPlayer* player, int number, const Text* name) {
    int module = 0, stream = 0;
    if (IsStream(*name)) {
        stream = CallBass(kStreamFromFile, 0, Letters(name), 0, 0, 0);
    } else {
        SoundFile* const file = PakFileSound_Open(Letters(name), kToRead);
        if (!file) return false;
        PakFileSound_Seek(file, 0, kFromEnd);
        const int length = PakFileSound_Tell(file);
        PakFileSound_Seek(file, 0, kFromStart);
        void* const score = Library_NewArray(length);
        PakFileSound_Read(score, length, 1, file);
        PakFileSound_Close(file);
        module = HasNewBass() ? CallBass(kModuleNew, 1, score, 0, ScoreLength(length), player->moduleFlags, 0) : CallBass(kModuleOld, 1, score, 0, ScoreLength(length), player->moduleFlags);
        Library_DeleteArray(score);
    }
    if (!module && !stream) return false;
    NumberedPiece piece{number};
    BassMusicInfo_Construct(&piece.piece);
    piece.piece.module = module;
    piece.piece.stream = stream;
    AddedPiece added;
    BassPieces_Add(&added, &player->pieces, &piece);
    return true;
}
REPLACE(0x62C9B0, 8, BassMusicInterface_LoadMusic, ecx, s0, s1)

// A sample of the player's own wav, or else of the ogg, which is then written as such a wav.
int FModMusicInterface_LoadStream(FmodPlayer*, const Text* givenName) {
    TextCopy name(givenName);
    MadeText path;
    {
        MadeText file, folder;
        File_GetFileName(&file, givenName, true);
        AppData_GetFolder(&folder);
        NameWith cached(&folder, GameText(0x7020E0));
        MadeText whole;
        String_ConcatText(&whole, &cached, &file);
        String_Concat(&path, &whole, kWavEnding);
    }
    {
        MadeText folder;
        File_GetFolder(&folder, &path, false);
        File_MakeFolders(&folder);
    }
    int sample = LoadFmodSample(Letters(&path));
    if (sample) return sample;
    {
        NameWith ogg(givenName, kOggEnding);
        sample = LoadFmodSample(Letters(&ogg));
    }
    if (!sample) return 0;
    const int mode = CallFmod(kFmodSampleMode, sample);
    const SoundFormat format(ChannelsOf(mode), FmodSampleRate(sample), BitsOf(mode));
    const int bytes = CallFmod(kFmodSampleLength, sample) * format.bytesASample;
    FmodRoom room(sample);
    if (!room.Lock(bytes)) return sample;
    if (void* const file = Library_OpenFile(Letters(&path), kToWrite)) {
        BeginWav(file, bytes);
        WriteFormat(file, format);
        WriteTag(file, kDataTag);
        WriteNumber(file, bytes);
        Library_WriteFile(room.first, bytes, 1, file);
        Library_CloseFile(file);
    }
    room.Unlock();
    return sample;
}
REPLACE(0x62E570, 4, FModMusicInterface_LoadStream, ecx, s0)

namespace {
int LoadStream(FmodPlayer* player, const Text* name) {
    OwnText copy(Letters(name));
    return FModMusicInterface_LoadStream(player, &copy);
}
void AddStream(FmodPlayer* player, int number, int sample, bool repeats) {
    NumberedPiece piece{number};
    FModMusicInfo_Construct(&piece.piece);
    piece.piece.module = sample;
    piece.piece.repeats = repeats;
    AddPiece(player, piece);
}
struct SampleFacts { int rate, mode, length; };
SampleFacts FactsOf(int sample) {
    const int rate = FmodSampleRate(sample), mode = CallFmod(kFmodSampleMode, sample);
    return {rate, mode, CallFmod(kFmodSampleLength, sample)};
}
// Copies a whole sample to a place in another one that is locked.
void CopySample(int sample, int bytes, void* to, int from = 0) {
    FmodRoom room(sample);
    if (!room.Lock(bytes, from)) return;
    std::memcpy(to, room.first, room.firstLength);
    room.Unlock();
}
}  // namespace

bool FModMusicInterface_LoadStreamOnly(FmodPlayer* player, int number, const Text* name, bool repeats) {
    const int sample = LoadStream(player, name);
    if (!sample) return false;
    AddStream(player, number, sample, repeats);
    return true;
}
REPLACE(0x62EB80, 12, FModMusicInterface_LoadStreamOnly, ecx, s0, s1, s2)

// Two files as one sample: the first is heard once, the second again and again.
bool FModMusicInterface_LoadStreamsWithExtra(FmodPlayer* player, int number, const Text* start, const Text* rest, bool repeats) {
    constexpr int kRepeats = 2, kFullVolume = 0xFF, kMiddle = 0x80;
    const int first = LoadStream(player, start), second = LoadStream(player, rest);
    if (!first || !second) return false;
    const SampleFacts one = FactsOf(first), two = FactsOf(second);
    if (one.rate != two.rate || one.mode != two.mode) return false;
    const int length = one.length + two.length;
    const int both = CallFmod(kFmodNewSample, kNewSample, length, one.mode | kRepeats, one.rate, kFullVolume, kMiddle, 0);
    const int bytesASample = ChannelsOf(one.mode) * (one.mode & kSampleOf8Bits ? 1 : 2);
    FmodRoom room(both);
    if (room.Lock(length * bytesASample)) {
        CopySample(first, one.length * bytesASample, room.first);
        const int afterFirst = one.length * bytesASample;
        CopySample(second, two.length * bytesASample, static_cast<char*>(room.first) + afterFirst, afterFirst);  // from there in the second one too: a slip of the original
        room.Unlock();
    }
    CallFmod(kFmodFreeSample, first);
    CallFmod(kFmodFreeSample, second);
    CallFmod(kFmodRepeatPart, both, one.length, two.length);
    AddStream(player, number, both, repeats);
    return true;
}
REPLACE(0x62EC60, 16, FModMusicInterface_LoadStreamsWithExtra, ecx, s0, s1, s2, s3)

bool FModMusicInterface_LoadMusic(FmodPlayer* player, int number, const Text* name) {
    const int song = CallFmod(kFmodLoadSong, Letters(name));
    if (!song) return false;
    NumberedPiece piece{number};
    FModMusicInfo_Construct(&piece.piece);
    piece.piece.stream = song;
    AddPiece(player, piece);
    return true;
}
REPLACE(0x62EFC0, 8, FModMusicInterface_LoadMusic, ecx, s0, s1)
}  // namespace pvzre
