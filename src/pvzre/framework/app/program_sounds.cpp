// Loudness, silence and single sounds of the program (re/framework_app.md).
#include "framework/app/program_shared.h"

namespace pvzre {
using namespace misc;
namespace {
namespace sounds { constexpr int SetVolume = 0x14, Voice = 0x20, MasterVolume = 0x2C, SetMasterVolume = 0x30; }
namespace voice { constexpr int SetPan = 0x18, Play = 0x1C; }
constexpr int kSetMusicVolume = 0x44;
void SetBothAgain(Program* program) {
    CallVirtual<void>(program, slot::SetMusicVolume, program->musicVolume);
    CallVirtual<void>(program, slot::SetSoundVolume, program->soundVolume);
}
}  // namespace

void SexyAppBase_PlaySample(Program* program, int number) {
    if (!program->soundOutput) return;
    if (void* const played = CallVirtual<void*>(program->soundOutput, sounds::Voice, number)) CallVirtual<bool>(played, voice::Play, 0, 1);
}
REPLACE_VOID(0x5E0890, 4, SexyAppBase_PlaySample, ecx, s0)
void SexyAppBase_PlaySamplePanned(Program* program, int number, int pan) {
    if (!program->soundOutput) return;
    void* const played = CallVirtual<void*>(program->soundOutput, sounds::Voice, number);
    if (!played) return;
    CallVirtual<void>(played, voice::SetPan, pan);
    CallVirtual<bool>(played, voice::Play, 0, 1);
}
REPLACE_VOID(0x5E08F0, 8, SexyAppBase_PlaySamplePanned, ecx, s0, s1)

bool SexyAppBase_IsMuted(Program* program) { return program->muted > 0; }
REPLACE(0x5E0960, 0, SexyAppBase_IsMuted, ecx)
void SexyAppBase_Mute(Program* program, bool byItself) {
    ++program->muted;
    if (byItself) ++program->mutedByItself;
    SetBothAgain(program);
}
REPLACE_VOID(0x5E0980, 4, SexyAppBase_Mute, ecx, s0)
void SexyAppBase_Unmute(Program* program, bool byItself) {
    if (program->muted > 0) {
        --program->muted;
        if (byItself) --program->mutedByItself;
    }
    SetBothAgain(program);
}
REPLACE_VOID(0x5E0A00, 4, SexyAppBase_Unmute, ecx, s0)

double SexyAppBase_GetMusicVolume(Program* program) { return program->musicVolume; }
REPLACE(0x5E0A90, 0, SexyAppBase_GetMusicVolume, ecx)
void SexyAppBase_SetMusicVolume(Program* program, double volume) {
    program->musicVolume = volume;
    if (program->musicOutput) CallVirtual<void>(program->musicOutput, kSetMusicVolume, program->muted > 0 ? 0.0 : program->musicVolume);
}
REPLACE_VOID(0x5E0AB0, 8, SexyAppBase_SetMusicVolume, ecx, s0, s1)
double SexyAppBase_GetSfxVolume(Program* program) { return program->soundVolume; }
REPLACE(0x5E0B20, 0, SexyAppBase_GetSfxVolume, ecx)
void SexyAppBase_SetSfxVolume(Program* program, double volume) {
    program->soundVolume = volume;
    if (program->soundOutput) CallVirtual<void>(program->soundOutput, sounds::SetVolume, program->muted > 0 ? 0.0 : program->soundVolume);
}
REPLACE_VOID(0x5E0B40, 8, SexyAppBase_SetSfxVolume, ecx, s0, s1)
double SexyAppBase_GetMasterVolume(Program* program) { return CallVirtual<double>(program->soundOutput, sounds::MasterVolume); }
REPLACE(0x5E0BB0, 0, SexyAppBase_GetMasterVolume, ecx)
void SexyAppBase_SetMasterVolume(Program* program, double volume) {
    program->soundVolume = volume;  // slip of the original: it forgets the loudness of the sounds
    CallVirtual<void>(program->soundOutput, sounds::SetMasterVolume, program->soundVolume);
}
REPLACE_VOID(0x5E0BE0, 8, SexyAppBase_SetMasterVolume, ecx, s0, s1)
}  // namespace pvzre
