// See silent_music.h. The names are those that bass.dll gives out; what the game asks for stands in framework/sound/sound_library_load.cpp.
#include "own_program/silent_music.h"
#ifndef _M_IX86
#include <cstdint>
#include <cstring>
#include <map>
#include <string_view>

namespace own_program {
namespace {
enum class State : int { Stopped = 0, Plays = 1, Paused = 3 };
struct Piece { State state = State::Stopped; ULONGLONG begun = 0; };

std::map<std::uint32_t, Piece> g_pieces;  // by the number the game got for it
std::uint32_t g_lastPiece = 0;
char g_library;  // its address is the library's handle

constexpr int kMillisecondsPerRow = 120, kRowsPerOrder = 64;

int Yes() { return 1; }
int No() { return 0; }
std::uint32_t Load() {
    g_pieces[++g_lastPiece] = {};
    return g_lastPiece;
}
int Free(std::uint32_t piece) { return static_cast<int>(g_pieces.erase(piece)); }
int Play(std::uint32_t piece) {
    const auto found = g_pieces.find(piece);
    if (found == g_pieces.end()) return 0;
    found->second = {State::Plays, GetTickCount64()};
    return 1;
}
int SetState(std::uint32_t piece, State state) {
    const auto found = g_pieces.find(piece);
    if (found == g_pieces.end()) return 0;
    found->second.state = state;
    return 1;
}
int Stop(std::uint32_t piece) { return SetState(piece, State::Stopped); }
int Pause(std::uint32_t piece) { return SetState(piece, State::Paused); }
int StateOf(std::uint32_t piece) {
    const auto found = g_pieces.find(piece);
    return static_cast<int>(found == g_pieces.end() ? State::Stopped : found->second.state);
}
// The part of the score in the lower half, the row in the upper: the game waits for a certain row before it lets the drums begin.
int PlaceInScore(std::uint32_t piece) {
    const auto found = g_pieces.find(piece);
    if (found == g_pieces.end()) return -1;
    const auto rows = static_cast<int>((GetTickCount64() - found->second.begun) / kMillisecondsPerRow);
    return rows / kRowsPerOrder % kRowsPerOrder | rows % kRowsPerOrder << 16;
}

struct Named { const char* name; void* function; };
const Named kFunctions[] = {
    {"BASS_MusicLoad", reinterpret_cast<void*>(Load)}, {"BASS_StreamCreateFile", reinterpret_cast<void*>(Load)}, {"BASS_SampleLoad", reinterpret_cast<void*>(Load)},
    {"BASS_MusicFree", reinterpret_cast<void*>(Free)}, {"BASS_StreamFree", reinterpret_cast<void*>(Free)}, {"BASS_SampleFree", reinterpret_cast<void*>(Free)},
    {"BASS_ChannelPlay", reinterpret_cast<void*>(Play)}, {"BASS_ChannelStop", reinterpret_cast<void*>(Stop)}, {"BASS_ChannelPause", reinterpret_cast<void*>(Pause)},
    {"BASS_ChannelIsActive", reinterpret_cast<void*>(StateOf)}, {"BASS_MusicGetOrderPosition", reinterpret_cast<void*>(PlaceInScore)}, {"BASS_ChannelGetPosition", reinterpret_cast<void*>(PlaceInScore)},
    {"BASS_ErrorGetCode", reinterpret_cast<void*>(No)}, {"BASS_MusicGetAttribute", reinterpret_cast<void*>(No)},
};
bool IsSilentMusic(HMODULE library) { return reinterpret_cast<char*>(library) == &g_library; }
}  // namespace

HMODULE WINAPI LoadLibraryOrSilentMusic(const char* path) {
    constexpr std::string_view kName = "bass.dll";
    const std::size_t length = std::strlen(path);
    const bool isMusic = length >= kName.size() && _stricmp(path + length - kName.size(), kName.data()) == 0;
    return isMusic ? reinterpret_cast<HMODULE>(&g_library) : LoadLibraryA(path);
}
BOOL WINAPI FreeLibraryOrSilentMusic(HMODULE library) { return IsSilentMusic(library) || FreeLibrary(library); }
FARPROC WINAPI FunctionOrSilentMusic(HMODULE library, const char* name) {
    if (!IsSilentMusic(library)) return GetProcAddress(library, name);
    for (const Named& one : kFunctions)
        if (std::strcmp(one.name, name) == 0) return reinterpret_cast<FARPROC>(one.function);
    return reinterpret_cast<FARPROC>(Yes);
}
}  // namespace own_program
#endif
