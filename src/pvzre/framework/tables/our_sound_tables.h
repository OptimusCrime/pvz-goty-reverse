#pragma once
// Sounds and music: their tables of functions, made from ours. See own_table.h.
#include "framework/tables/own_table.h"
#include "framework/tables/sound_tables.h"

namespace pvzre {
VoiceTable MakeBareVoiceTable();
VoiceTable MakeVoiceTable();
SoundManagerTable MakeBareSoundManagerTable();
SoundManagerTable MakeSoundManagerTable();
DeletableTable MakeFmodLibraryTable();
DeletableTable MakeBassLibraryTable();
MusicTable MakeBareMusicTable();
MusicTable MakeBassMusicTable();
FmodMusicTable MakeFmodMusicTable();

inline constexpr TablePlace<VoiceTable, MakeBareVoiceTable> kBareVoiceTable{0x702B8C};
inline constexpr TablePlace<VoiceTable, MakeVoiceTable> kVoiceTable{0x702C10};
inline constexpr TablePlace<SoundManagerTable, MakeBareSoundManagerTable> kBareSoundManagerTable{0x702BC4};
inline constexpr TablePlace<SoundManagerTable, MakeSoundManagerTable> kSoundManagerTable{0x702C44};
inline constexpr TablePlace<DeletableTable, MakeFmodLibraryTable> kFmodLibraryTable{0x702C90};
inline constexpr TablePlace<DeletableTable, MakeBassLibraryTable> kBassLibraryTable{0x702C98};
inline constexpr TablePlace<MusicTable, MakeBareMusicTable> kBareMusicTable{0x702CA4};
inline constexpr TablePlace<MusicTable, MakeBassMusicTable> kBassMusicTable{0x702CFC};
inline constexpr TablePlace<FmodMusicTable, MakeFmodMusicTable> kFmodMusicTable{0x702D54};

void FillSoundTables();  // for the program of its own
}  // namespace pvzre
