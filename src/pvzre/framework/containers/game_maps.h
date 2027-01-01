#pragma once
// The kinds of sets and maps the original has, by what lies in their nodes.
#include "layout.h"
#include "game_data.h"
#include "framework/library.h"
#include "game_elements.h"
#include "game_tree.h"

namespace pvzre {  // written elsewhere
struct Player; Player* Player_CopyFrom(Player* player, const Player* from);
}  // namespace pvzre

namespace pvzre::containers {

inline void Player_CopyFrom(void* player, const void* other) { return Same<void>(static_cast<Player* (*)(Player*, const Player*)>(pvzre::Player_CopyFrom), player, other); }

// How keys are put in order.
struct Smaller { template <class T> bool operator()(const T& a, const T& b) const { return a < b; } };
struct Larger { template <class T> bool operator()(const T& a, const T& b) const { return a > b; } };
struct SmallerText { bool operator()(const String& a, const String& b) const { return a.Compare(b) < 0; } };
struct SmallerNoCase {
    bool operator()(const String& a, const String& b) const { return Library_CompareNoCase(a.Letters(), b.Letters()) < 0; }
    bool operator()(const char* a, const char* b) const { return Library_CompareNoCase(a, b) < 0; }
};
// Pairs: by the first half, then by the second.
template <class LessPart> struct SmallerPair {
    template <class T> bool operator()(const Pair<T, T>& a, const Pair<T, T>& b) const {
        const LessPart less;
        return less(a.key, b.key) || (!less(b.key, a.key) && less(a.value, b.value));
    }
};

struct StringArray : StringVector {      // an array of strings as part of a record
    StringArray(const StringArray& other) { ConstructCopy(other); }
    ~StringArray() { Destruct(); }
};
using NumberPair = Pair<std::uintptr_t, std::uintptr_t>;
struct LeakRecord { char place[0x110]; };                                  // where memory was asked for that nobody gave back
struct TimingRecord { const char* name; int unknown; double numbers[5]; }; // how long a part of the program takes
struct MusicRecord { int song, unknown; double numbers[5]; };
struct SymbolLine { String name; int line; };
struct SharedImage { void* image; int users; };
struct PakFile { void* collection; String name; int numbers[4]; };
struct alignas(8) PlayerRecord {                                            // starts with the name; the game copies the rest itself (game/records.h: Player)
    char fields[sizeof(Player)];
    PlayerRecord(const PlayerRecord& other) { Player_CopyFrom(this, &other); }
    ~PlayerRecord() { std::destroy_at(reinterpret_cast<String*>(this)); }
};
inline const char* const& KeyOf(const TimingRecord& record) { return record.name; }
inline const int& KeyOf(const MusicRecord& record) { return record.song; }

struct LetterKey { signed char letter; unsigned char others[3]; };         // the others do not count
inline bool operator<(const LetterKey& a, const LetterKey& b) { return a.letter < b.letter; }
// What lies in the maps below is a word: a number, or the address of something. The original's linker made one function of both where their code was the same.
using NumberMap = Tree<Pair<std::uintptr_t, std::intptr_t>, Smaller>;
using KerningMap = Tree<Pair<LetterKey, int>, Smaller>;
struct CharData {                                                          // of a letter in a font
    Rect picture; Shift offset; KerningMap kernings; int width, order;
    CharData(const CharData& other) : picture(other.picture), offset(other.offset), width(other.width), order(other.order) { kernings.ConstructCopy(other.kernings); }
    ~CharData() { kernings.Destruct(); }
};

using NumberSet = Tree<std::uintptr_t, Smaller>;                          // mostly of addresses
using IdSet = Tree<std::intptr_t, Smaller>;                               // of numbers; freed by the function for NumberSet
using LetterMap = Tree<Pair<signed char, char>, Smaller>;
using IntMap = Tree<Pair<std::intptr_t, std::intptr_t>, Smaller>;          // also by the addresses of pictures, which the original compares as if they had a sign
using FallingMap = Tree<Pair<int, int>, Larger>;
using SizeMap = Tree<Pair<int, Shift>, Smaller>;
using WindowMap = Tree<Pair<std::uintptr_t, Rect>, Smaller>;
using LetterRectMap = Tree<Pair<signed char, Rect>, Smaller>;
using LeakMap = Tree<Pair<std::uintptr_t, LeakRecord>, Smaller>;
using StringSet = Tree<String, SmallerNoCase>;
using StringIntMap = Tree<Pair<String, std::intptr_t>, SmallerText>;
using StringBoolMap = Tree<Pair<String, bool>, SmallerText>;
using StringDoubleMap = Tree<Pair<String, double>, SmallerText>;
using SymbolMap = Tree<Pair<NumberPair, String>, SmallerPair<Smaller>>;
using SymbolLineMap = Tree<Pair<NumberPair, SymbolLine>, SmallerPair<Smaller>>;
using StringArrayMap = Tree<Pair<String, StringArray>, SmallerText>;
using TimingMap = Tree<TimingRecord, SmallerNoCase>;
using MusicMap = Tree<MusicRecord, Smaller>;
using StringMap = Tree<Pair<String, String>, SmallerText>;
using WideStringMap = Tree<Pair<String, WideString>, SmallerText>;
using SharedImageMap = Tree<Pair<Pair<String, String>, SharedImage>, SmallerPair<SmallerText>>;
using CharDataMap = Tree<Pair<signed char, CharData>, Smaller>;
using PakMap = Tree<Pair<String, PakFile>, SmallerText>;
using PlayerMap = Tree<Pair<String, PlayerRecord>, SmallerNoCase>;         // by name
inline IntMap& g_pictureNumbers = GameVariable<IntMap>(0x7E3EF4);  // the numbers pictures have in a saved game

// Nodes that other areas describe with records of their own: as large as the ones here, in 64 bits too.
template <class Theirs, class Map> inline constexpr bool kSameNodes = sizeof(Theirs) == sizeof(typename Map::Node);
static_assert(kSameNodes<StringBoolMap::Node, StringIntMap> && kSameNodes<NumberMap::Node, IntMap> && kSameNodes<IdSet::Node, NumberSet>);  // the head of the one is made or freed by the functions of the other

// Where the original looks for the colour and the mark of the head.
template <class Map> inline constexpr Size kColourAt = offsetof(typename Map::Node, isBlack);
static_assert(In32Bits(kColourAt<NumberSet> == 0x10 && kColourAt<LetterMap> == 0xE && kColourAt<NumberMap> == 0x14 && kColourAt<SizeMap> == 0x18 && kColourAt<WindowMap> == 0x20));
static_assert(In32Bits(kColourAt<LetterRectMap> == 0x20 && kColourAt<LeakMap> == 0x120 && kColourAt<StringSet> == 0x28 && kColourAt<StringIntMap> == 0x2C && kColourAt<StringBoolMap> == 0x2C));
static_assert(In32Bits(kColourAt<StringDoubleMap> == 0x38 && kColourAt<SymbolMap> == 0x30 && kColourAt<SymbolLineMap> == 0x34 && kColourAt<StringArrayMap> == 0x40));
static_assert(In32Bits(kColourAt<TimingMap> == 0x40 && kColourAt<MusicMap> == 0x40 && kColourAt<StringMap> == 0x44 && kColourAt<WideStringMap> == 0x44));
static_assert(In32Bits(kColourAt<SharedImageMap> == 0x4C && kColourAt<CharDataMap> == 0x50 && kColourAt<PakMap> == 0x58 && kColourAt<PlayerMap> == 0x64B8));
}  // namespace pvzre::containers
