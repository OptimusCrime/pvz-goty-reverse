// The sounds: eight places for each kind (re/music.md).
#include "framework/tables/sound_tables.h"
#include "framework/sound/sound_shared.h"
#include "game/app/app_originals.h"
#include "replay/seams.h"

namespace pvzre {
void Sound_FreeFinished(SoundVoices* sounds);

namespace {
enum Flags { kRepeats = 1, kOneAtATime = 2, kHaltsInPause = 4, kFollowsVolume = 8, kNeverTheSame = 16 };
// What a playing sound does, by its virtual functions.
void Release(SoundPlace& place) { CallVirtual(place.playing, &VoiceTable::Release); place.playing = nullptr; }
bool StillPlays(const SoundPlace& place) {
    g_soundListAsks = true;  // for recording and playing back
    return CallVirtual(place.playing, &VoiceTable::IsPlaying);
}
// The system's own buffer of a sound, which knows the place where it plays; null when there is none.
void* BufferOf(const SoundPlace& place) { return static_cast<const Voice*>(place.playing)->buffer; }
void PlayNow(void* sound, const SoundKind& kind) { CallVirtual(sound, &VoiceTable::Play, static_cast<int>(static_cast<bool>(kind.flags & kRepeats)), false); }
// As loud as the player's setting; the setting is relative to the loudest the program can be.
void SetVolume(void* sound) {
    const App* const app = g_newRecordsApp;
    CallVirtual(sound, &VoiceTable::SetVolume, app->soundVolume < static_cast<Real>(1e-6f) ? 0.0_r : Real(app->musicVolume) / app->soundVolume);
}
}  // namespace

// A sound that has played to its end leaves its place; a halted one stays.
void Sound_FreeFinished(SoundVoices* sounds) {
    for (int kind = 0; kind < g_soundKindCount; ++kind)
        for (SoundPlace& place : sounds[kind].places)
            if (place.uses && !place.halted && !StillPlays(place)) { Release(place); place.uses = 0; }
}
REPLACE_VOID(0x523710, 0, Sound_FreeFinished, s0)

bool Sound_IsPlaying(SoundVoices* sounds, int kind) {
    Sound_FreeFinished(sounds);
    for (const SoundPlace& place : sounds[kind].places) if (place.uses > 0) return true;
    return false;
}
REPLACE(0x523CF0, 0, Sound_IsPlaying, edi, eax)

// Began less than ten updates ago?
bool Sound_JustPlayed(SoundVoices* sounds, int kind) {
    for (const SoundPlace& place : sounds[kind].places) if (place.uses && g_newRecordsApp->updates - place.startedAt < 10) return true;
    return false;
}
REPLACE(0x523780, 0, Sound_JustPlayed, s0, eax)

// One user less; the last one ends it.
void Sound_Release(SoundVoices* sounds, int kind) {
    Sound_FreeFinished(sounds);
    for (SoundPlace& place : sounds[kind].places)
        if (place.uses > 0) { if (--place.uses == 0) Release(place); return; }
}
REPLACE_VOID(0x523A20, 0, Sound_Release, edi, eax)

// Only what is halted ends here: the game was paused when it was left.
void Sound_StopAll(SoundVoices* sounds) {
    Sound_FreeFinished(sounds);
    for (int kind = 0; kind < g_soundKindCount; ++kind)
        for (SoundPlace& place : sounds[kind].places)
            if (place.uses && place.halted) { place.uses = 0; Release(place); }
}
REPLACE_VOID(0x523B80, 0, Sound_StopAll, eax)

void Sound_SetVolume(SoundPlace* place) { SetVolume(place->playing); }
REPLACE_VOID(0x523BF0, 0, Sound_SetVolume, ecx)

void Sound_UpdateVolumes(SoundVoices* sounds) {
    Sound_FreeFinished(sounds);
    for (int kind = 0; kind < g_soundKindCount; ++kind) {
        if (!(g_soundKinds[kind].flags & kFollowsVolume)) continue;
        for (const SoundPlace& place : sounds[kind].places) if (place.uses) SetVolume(place.playing);
    }
}
REPLACE_VOID(0x523C30, 0, Sound_UpdateVolumes, eax)

// Halts the long sounds with the game and lets them go on from where they were.
void Sound_PauseAll(SoundVoices* sounds, bool pause) {
    Sound_FreeFinished(sounds);
    for (int kind = 0; kind < g_soundKindCount; ++kind) {
        if (!(g_soundKinds[kind].flags & kHaltsInPause)) continue;
        for (SoundPlace& place : sounds[kind].places) {
            if (!place.uses) continue;
            void* const buffer = BufferOf(place);
            if (pause) {
                place.halted = true;
                int at = 0;
                if (buffer) CallLibrary<int>(*static_cast<void**>(buffer), 0x10, buffer, &at, 0);
                place.haltedAt = at;
                CallVirtual(place.playing, &VoiceTable::Stop);
            } else if (place.halted) {
                place.halted = false;
                PlayNow(place.playing, g_soundKinds[kind]);
                if (buffer) CallLibrary<int>(*static_cast<void**>(buffer), 0x34, buffer, place.haltedAt);
            }
        }
    }
}
REPLACE_VOID(0x523A60, 4, Sound_PauseAll, eax, s0)

// Plays one of the kind's recordings, if it has a free place and did not begin just now.
void Sound_Play(SoundVoices* sounds, int kind, float pitch) {
    const SoundKind& how = g_soundKinds[kind];
    SoundVoices& voices = sounds[kind];
    Sound_FreeFinished(sounds);
    if (Sound_JustPlayed(sounds, kind) && !(how.flags & kRepeats)) return;
    if (how.flags & kOneAtATime)
        for (SoundPlace& place : voices.places) if (place.uses > 0) { ++place.uses; place.startedAt = g_newRecordsApp->updates; return; }
    SoundPlace* free = nullptr;
    for (SoundPlace& place : voices.places) if (!place.uses) { free = &place; break; }
    if (!free) return;

    int samples[10], count = 0;
    for (int i = 0; i < 10; ++i) {
        if (how.flags & kNeverTheSame && voices.lastSample == i) continue;
        if (!how.samples[i]) break;
        samples[count++] = i;
    }
    const int sample = samples[RandomBelow(count)];
    voices.lastSample = sample;
    g_soundListAsks = true;
    void* const sound = CallVirtual<void*>(g_newRecordsApp->soundOutput, &SoundManagerTable::GetSoundInstance, GameVariable<const int>(static_cast<std::uintptr_t>(how.samples[sample])));
    if (!sound) return;
    free->playing = sound;
    free->uses = 1;
    free->startedAt = g_newRecordsApp->updates;
    if (pitch != 0) CallVirtual(sound, &VoiceTable::AdjustPitch, static_cast<Real>(pitch));
    if (how.flags & kFollowsVolume) SetVolume(sound);
    PlayNow(sound, how);
}
REPLACE_VOID(0x5237C0, 4, Sound_Play, ecx, eax, s0)

// With a random shift of its pitch, as far as its kind has one.
void Sound_PlayByNumber(SoundVoices* sounds, int kind) {
    const float range = g_soundKinds[kind].pitchRange;
    Sound_Play(sounds, kind, range != 0 ? RandomFloatBelow(range) : 0.0f);
}
REPLACE_VOID(0x5239D0, 4, Sound_PlayByNumber, s0, esi)

SoundVoices* Sound_Construct(SoundVoices* voices) {
    for (SoundPlace& place : voices->places) place = {};
    voices->lastSample = -1;
    return voices;
}
REPLACE(0x523670, 0, Sound_Construct, ecx)

void App_PlaySoundGroup(App* app, int kind) { if (!app->mute) Sound_PlayByNumber(app->sounds, kind); }
REPLACE_VOID(0x458E80, 0, App_PlaySoundGroup, eax, esi)
void App_PlaySound(App* app, int kind, float pitch) { if (!app->mute) Sound_Play(app->sounds, kind, pitch); }
REPLACE_VOID(0x458EA0, 4, App_PlaySound, ecx, eax, s0)

void GameApp_PlaySample(App* app, int sound) { if (!app->mute) App_FrameworkPlaySample(app, sound); }
REPLACE_VOID(0x45BB90, 4, GameApp_PlaySample, ecx, s0)

// What the neighbour says ends.
void CrazyDave_StopSounds(App* app) { for (int kind = 95; kind <= 98; ++kind) Sound_Release(app->sounds, kind); }
REPLACE_VOID(0x459D60, 0, CrazyDave_StopSounds, esi)
}  // namespace pvzre
