// All definitions of the game: read at the start or when first needed, freed at the end (re/data_details.md).
#include "game_data.h"
#include <initializer_list>
#include <string_view>

#include "framework/library.h"
#include "game/definitions/definition_shared.h"
#include "game/effects/particle_shared.h"
#include "game/effects/trail_shared.h"

namespace pvzre {
namespace definitions {
using effects::TrailKind;
bool Particle_LoadDefinition(const char* name, SystemKind* system);
bool Trail_Load(const char* name, TrailKind* kind);
bool Reanim_LoadDefinition(const Text* name, AnimationData* data);
TrailKind* Trail_ConstructDefinition(TrailKind* kind);

namespace {
struct AnimationFile { int kind; const char* name; int flags; };
constexpr int kParticleFiles = 106, kTrailFiles = 1, kAnimationFiles = 144, kLoadingPerFile = 6;
template <class T> T& At(std::uint32_t address) { return GameVariable<T>(address); }
inline const DefinitionFile* const g_particleFileNames = &At<const DefinitionFile>(0x7286B8);
inline const DefinitionFile* const g_trailFileNames = &At<const DefinitionFile>(0x7290C8);
inline const AnimationFile* const g_animationFileNames = &At<const AnimationFile>(0x728A08);

// The definitions of one kind as the program keeps them: how many, where, and the files they are from.
template <class Kind, class File> struct KnownDefinitions {
    int count;
    Kind* kinds;
    int fileCount;
    const File* files;
    void Forget() { *this = {}; }
};
inline auto& g_particles = At<KnownDefinitions<SystemKind, DefinitionFile>>(0x731C98);
inline auto& g_trails = At<KnownDefinitions<TrailKind, DefinitionFile>>(0x731CB0);

// An array made by the original's compiler: how many there are stands before them.
struct CountedTrails { int count; TrailKind kinds[1]; };
}  // namespace

void Particle_LoadAll() {
    g_particles.count = g_particles.fileCount = kParticleFiles;
    g_particles.files = g_particleFileNames;
    SystemKind* const kinds = static_cast<SystemKind*>(Library_NewArray(kParticleFiles * sizeof(SystemKind)));
    for (int i = 0; i < kParticleFiles; ++i) kinds[i] = {nullptr, 0};
    g_particles.kinds = kinds;
    for (int i = 0; i < g_particles.fileCount; ++i) {
        Particle_LoadDefinition(g_particleFileNames[i].name, &g_particles.kinds[i]);
        TheApp().loadedSoFar += kLoadingPerFile;
    }
}
REPLACE_VOID(0x524470, 0, Particle_LoadAll, eax)

void Particle_FreeAllDefinitions() {
    for (int i = 0; i < g_particles.count; ++i) Definition_Free(&g_particleLayout, reinterpret_cast<char*>(&g_particles.kinds[i]));
    Library_DeleteArray(g_particles.kinds);
    g_particles.Forget();
}
REPLACE_VOID(0x5245B0, 0, Particle_FreeAllDefinitions, eax)

void Trail_LoadAll() {
    g_trails.count = g_trails.fileCount = kTrailFiles;
    g_trails.files = g_trailFileNames;
    CountedTrails* const made = static_cast<CountedTrails*>(Library_NewArray(sizeof(CountedTrails)));
    made->count = kTrailFiles;
    for (TrailKind& kind : made->kinds) Trail_ConstructDefinition(&kind);
    g_trails.kinds = made->kinds;
    for (int i = 0; i < g_trails.fileCount; ++i) Trail_Load(g_trailFileNames[i].name, &g_trails.kinds[i]);
}
REPLACE_VOID(0x52A190, 0, Trail_LoadAll, eax)

void Trail_FreeAll() {
    for (int i = 0; i < g_trails.count; ++i) Definition_Free(&g_trailLayout, reinterpret_cast<char*>(&g_trails.kinds[i]));
    if (g_trails.kinds) Library_DeleteArray(reinterpret_cast<int*>(g_trails.kinds) - 1);
    g_trails.Forget();
}
REPLACE_VOID(0x52A2E0, 0, Trail_FreeAll, eax)

// Animations are many: only their places are made at the start.
void Reanim_PrepareTable() {
    constexpr float kPicturesPerSecond = 12;
    g_animationFileCount = g_animationCount = kAnimationFiles;
    g_animationFiles = const_cast<AnimationFile*>(g_animationFileNames);
    g_animationData = static_cast<AnimationData*>(Library_NewArray(kAnimationFiles * sizeof(AnimationData)));
    for (int i = 0; i < kAnimationFiles; ++i) g_animationData[i] = {nullptr, 0, kPicturesPerSecond, nullptr};
    for (int i = 0; i < g_animationFileCount; ++i) const OwnText name(g_animationFileNames[i].name);  // the original makes each name and does nothing with it
}
REPLACE_VOID(0x47B7F0, 0, Reanim_PrepareTable, eax)

// Reads the file of an animation the first time it is asked for. Ahead of time only as long as there is time to.
void Reanim_EnsureLoaded(int kind, bool ahead) {
    AnimationData& data = g_animationData[kind];
    if (data.tracks) return;
    if (ahead) {
        if (TheApp().ended || At<bool (*)()>(0x725974)()) return;
    } else {
        At<bool (*)()>(0x725978)();
    }
    const OwnText name(static_cast<const AnimationFile*>(g_animationFiles)[kind].name);
    Reanim_LoadDefinition(&name, &data);
}
REPLACE_VOID(0x47B660, 0, Reanim_EnsureLoaded, s0, s1)

// What the program asks before WinMain has put in its own answers.
Text* State_DefaultName(Text* result) {
    constexpr int kLength = 13;
    result->capacity = kLettersInside;
    result->size = 0;
    result->inside[0] = 0;
    String_AssignLetters(result, GameText(0x6F9ADC), kLength);
    return result;
}
REPLACE(0x51F800, 0, State_DefaultName, s0)
bool State_DefaultNo() { return false; }
REPLACE(0x51F830, 0, State_DefaultNo, eax)

// "attacher__FILE__TRACK[rate][hold]": what shall hang on a part, which of its movements, how fast and whether it goes on for ever.
constexpr float kHidden = -1;
struct AttacherWish { Text file, track; float rate; int loop; };
void AttacherWish_Destruct(AttacherWish* wish) {
    for (Text* text : {&wish->track, &wish->file}) {
        FreeLetters(*text);
        text->capacity = kLettersInside;
        text->size = 0;
        text->inside[0] = 0;
    }
}
REPLACE_VOID(0x47C630, 0, AttacherWish_Destruct, esi)

void Animation_ParseAttacher(const AnimationFrame* frame, AttacherWish* wish) {
    constexpr const char* kBetween = "__";
    constexpr int kBetweenLength = 2;
    enum Loop { kForEver = 0, kOnce = 2, kHold = 3 };
    const auto assign = [](Text* text, const char* from, const char* to) { String_AssignLetters(text, from, static_cast<int>(to - from)); };
    const auto rest = [](Text* text, const char* from) { String_AssignLetters(text, from, static_cast<int>(std::strlen(from))); };
    String_AssignLetters(&wish->file, "", 0);
    String_AssignLetters(&wish->track, "", 0);
    wish->rate = 12;
    wish->loop = kForEver;
    if (frame->shown == kHidden) return;
    const char* const first = std::strstr(frame->text, kBetween);
    if (!first) return;
    const char* const file = first + kBetweenLength;
    const char* bracket = std::strchr(file, '[');
    const char* const second = std::strstr(file, kBetween);
    if (bracket && second && bracket < second) return;
    if (second) {
        assign(&wish->file, file, second);
        if (!bracket) return rest(&wish->track, second + kBetweenLength);
        assign(&wish->track, second + kBetweenLength, bracket);
    } else {
        if (!bracket) return rest(&wish->file, file);
        assign(&wish->file, file, bracket);
    }
    while (bracket) {  // a number is the rate, a word how it goes on
        const char* const inside = bracket + 1;
        const char* const end = std::strchr(inside, ']');
        if (!end) return;
        OwnText word;
        assign(&word, inside, end);
        if (Library_ScanOne(CharactersOf(word), "%f", &wish->rate) != 1) {
            const std::string_view said(CharactersOf(word), word.size);
            if (said == "hold") wish->loop = kHold;
            else if (said == "once") wish->loop = kOnce;
        }
        bracket = std::strchr(end + 1, '[');
    }
}
REPLACE_VOID(0x47BCE0, 0, Animation_ParseAttacher, ecx, s0)
}  // namespace definitions
}  // namespace pvzre
