// A recording of everything that comes from outside, and playing it back (re/framework_app.md).
#include "framework/tables/program_table.h"
#include "framework/app/program_shared.h"

namespace pvzre {
using namespace misc;

// How many updates went by, in four bits; longer waits are filled with empty commands.
void SexyAppBase_WriteDemoTiming(Program* program) {
    constexpr int kMost = 15, kBits = 4;
    Buffer* const recording = &program->recording;
    while (program->updates - program->recordedUpdates > kMost) {
        Buffer_WriteBits(recording, kMost, kBits);
        program->recordedUpdates += kMost;
        Buffer_WriteBits(recording, 0, 1);
        Buffer_WriteBits(recording, static_cast<std::uint32_t>(Recorded::Nothing), 5);
        ++program->commands;
    }
    Buffer_WriteBits(recording, program->updates - program->recordedUpdates, kBits);
    program->recordedUpdates = program->updates;
    ++program->commands;
}
REPLACE_VOID(0x5D88D0, 0, SexyAppBase_WriteDemoTiming, ecx)
// Reads the next command if the last one is used up. Is it due now?
bool SexyAppBase_PrepareDemoCommand(Program* program, bool) {
    if (program->wantsCommand) {
        Buffer* const recording = &program->recording;
        program->commandAt = recording->readAt;
        program->recordedUpdates += Buffer_ReadBits(recording, 4, false);
        program->isShort = Buffer_ReadBits(recording, 1, false) == 1;
        program->command = Buffer_ReadBits(recording, program->isShort ? 1 : 5, false);
        program->wantsCommand = false;
        ++program->commands;
    }
    return program->updates == program->recordedUpdates;
}
REPLACE(0x5D89A0, 4, SexyAppBase_PrepareDemoCommand, ecx, s0)

void SexyAppBase_DemoSyncBuffer(Program* program, Buffer* buffer) {
    Buffer* const recording = &program->recording;
    if (program->replays) {
        if (program->replaysByHand) return;
        TakeCommand(program);
        const int count = Buffer_ReadLong(recording);
        Buffer_Clear(buffer);
        for (int i = 0; i < count; ++i) Buffer_WriteByte(buffer, Buffer_ReadByte(recording));
    } else if (program->records) {
        Record(program, Recorded::Bytes);
        Buffer_WriteLong(recording, Buffer_GetLength(buffer));
        const int count = Buffer_GetLength(buffer);
        Buffer_WriteBytes(recording, Buffer_GetData(buffer), count);
    }
}
REPLACE_VOID(0x5CDF30, 4, SexyAppBase_DemoSyncBuffer, ecx, s0)
void SexyAppBase_DemoSyncString(Program* program, Text* text) {
    LocalBuffer buffer;
    Buffer_WriteString(&buffer, text);
    SexyAppBase_DemoSyncBuffer(program, &buffer);
    LocalText read([&](Text* t) { Buffer_ReadString(&buffer, t); });
    String_AssignString(text, &read);
}
REPLACE_VOID(0x5CE040, 4, SexyAppBase_DemoSyncString, ecx, s0)
void SexyAppBase_DemoSyncBoolean(Program* program, bool* value) {
    LocalBuffer buffer;
    Buffer_WriteBoolean(&buffer, *value);
    SexyAppBase_DemoSyncBuffer(program, &buffer);
    *value = Buffer_ReadBoolean(&buffer);
}
REPLACE_VOID(0x5CE0E0, 4, SexyAppBase_DemoSyncBoolean, ecx, s0)
void SexyAppBase_DemoSyncRefreshRate(Program* program) {
    program->refreshRate = program->device->refreshRate;
    if (!program->records) return;
    Record(program, Recorded::RefreshRate);
    Buffer_WriteBoolean(&program->recording, program->windowed);
    Buffer_WriteByte(&program->recording, static_cast<std::uint8_t>(program->refreshRate));
}
REPLACE_VOID(0x5E0EB0, 0, SexyAppBase_DemoSyncRefreshRate, ecx)

// S while it is played: silence, and back to what it was.
void SexyAppBase_ToggleMusicMute() {
    if (CallVirtual(TheProgram(), &ProgramTable::GetMusicVolume) == 0) CallVirtual(TheProgram(), &ProgramTable::SetMusicVolume, TheProgram()->musicBefore);
    else {
        TheProgram()->musicBefore = TheProgram()->musicVolume;
        CallVirtual(TheProgram(), &ProgramTable::SetMusicVolume, 0.0);
    }
    if (CallVirtual(TheProgram(), &ProgramTable::GetSfxVolume) == 0) CallVirtual(TheProgram(), &ProgramTable::SetSfxVolume, TheProgram()->soundBefore);
    else {
        TheProgram()->soundBefore = TheProgram()->soundVolume;
        CallVirtual(TheProgram(), &ProgramTable::SetSfxVolume, 0.0);
    }
}
REPLACE_VOID(0x5D71B0, 0, SexyAppBase_ToggleMusicMute, ecx)
}  // namespace pvzre
