// The registry below the current user, and files, each with its place in a recording (re/framework_app.md).
#include "framework/tables/program_table.h"
#include "framework/app/program_shared.h"

namespace pvzre {
using namespace misc;
using namespace windows;
PackFile* PakFile_Open(const char* path, const char* mode);
int PakFile_Close(PackFile* file);
Text* File_RemoveTrailingSlash(Text* result, const Text* path);
bool SexyAppBase_RegistryReadKey(Program* program, const Text* name, std::uint32_t* kind, std::uint8_t* value, std::uint32_t* length, void* root);
bool SexyAppBase_RegistryWrite(Program* program, const Text* name, std::uint32_t kind, const void* value, std::uint32_t length);
namespace {
enum RegistryKind : std::uint32_t { kLetters = 1, kNumber = 4 };
constexpr std::uint32_t kMayRead = 0x20019, kMayWrite = 0x20006, kMayAll = 0xF003F;
void* const kCurrentUser = reinterpret_cast<void*>(std::uintptr_t{0x80000001});

// Folder and name of a value: what is before the last slash of the name belongs to the folder.
struct RegistryPlace {
    LocalText folder, name;
    RegistryPlace(const Program* program, const Text* full) : folder([program](Text* t) {
        LocalText start([program](Text* s) { String_ConcatLetters(s, "SOFTWARE\\", &program->registryKey); });
        File_RemoveTrailingSlash(t, &start);
    }) {
        const int slash = LastIndexOf(*full, '\\');
        if (slash == kNotFound) {
            String_AssignString(&name, full);
            return;
        }
        {
            LocalText below([&](Text* t) { String_Part(t, full, 0, slash); });
            LocalText more([&](Text* t) { String_ConcatLetters(t, "\\", &below); });
            String_AppendString(&folder, &more);
        }
        LocalText last([&](Text* t) { String_Part(t, full, slash + 1, kWhole); });
        String_AssignString(&name, &last);
    }
};
}  // namespace

bool SexyAppBase_RegistryWrite(Program* program, const Text* name, std::uint32_t kind, const void* value, std::uint32_t length) {
    if (Length(program->registryKey) == 0) return false;
    if (program->replays) return program->replaysByHand || TakeAnswer(program);
    RegistryPlace place(program, name);
    void* key;
    if (Call<int>(kRegistryOpen, kCurrentUser, Letters(place.folder), 0, kMayWrite, &key) != 0) {
        std::uint32_t isNew;
        if (Call<int>(kRegistryMake, kCurrentUser, Letters(place.folder), 0, "Key", 0, kMayAll, nullptr, &key, &isNew) != 0) {
            RecordAnswer(program, Recorded::RegistryWritten, false);
            return false;
        }
    }
    Call<int>(kRegistrySet, key, Letters(place.name), 0, kind, value, length);
    Call<int>(kRegistryClose, key);
    RecordAnswer(program, Recorded::RegistryWritten, true);
    return true;
}
REPLACE(0x5D1F20, 16, SexyAppBase_RegistryWrite, ecx, s0, s1, s2, s3)
bool SexyAppBase_RegistryWriteString(Program* program, const Text* name, const Text* value) { return SexyAppBase_RegistryWrite(program, name, kLetters, Letters(*value), Length(*value)); }
REPLACE(0x5D2300, 8, SexyAppBase_RegistryWriteString, ecx, s0, s1)
bool SexyAppBase_RegistryWriteInteger(Program* program, const Text* name, int value) { return SexyAppBase_RegistryWrite(program, name, kNumber, &value, sizeof value); }
REPLACE(0x5D2330, 8, SexyAppBase_RegistryWriteInteger, ecx, s0, s1)
bool SexyAppBase_RegistryWriteBoolean(Program* program, const Text* name, bool value) { return SexyAppBase_RegistryWriteInteger(program, name, value); }
REPLACE(0x5D2360, 8, SexyAppBase_RegistryWriteBoolean, ecx, s0, s1)

void SexyAppBase_WriteRegistry(Program* program) {
    const auto write = [program](const char* name, int value) {
        LocalText key(name);
        SexyAppBase_RegistryWriteInteger(program, &key, value);
    };
    constexpr double kPercent = 100;
    write("MusicVolume", static_cast<int>(program->musicVolume * kPercent));
    write("SfxVolume", static_cast<int>(program->soundVolume * kPercent));
    write("Muted", program->muted - program->mutedByItself > 0);
    write("ScreenMode", !program->windowed);
    write("PreferredX", program->x);
    write("PreferredY", program->y);
    write("CustomCursors", program->ownCursors);
    write("InProgress", 0);
    LocalText key("WaitForVSync");
    SexyAppBase_RegistryWriteBoolean(program, &key, program->waitsForScreen);
}
REPLACE_VOID(0x5D2390, 0, SexyAppBase_WriteRegistry, ecx)
void SexyAppBase_RegistryEraseValue(Program* program, const Text* name) {
    LocalText full(name);
    if (Length(program->registryKey) == 0) return;
    RegistryPlace place(program, &full);
    void* key;
    if (Call<int>(kRegistryOpen, kCurrentUser, Letters(place.folder), 0, kMayWrite, &key) != 0) return;
    Call<int>(kRegistryErase, key, Letters(place.name));
    Call<int>(kRegistryClose, key);
}
REPLACE_VOID(0x5D2660, 4, SexyAppBase_RegistryEraseValue, ecx, s0)

namespace {
// The value as it was when the recording was made. Too long for the room: passed over.
// The room is compared with the length only after it was set to it, so that never happens.
bool ReadRecorded(Program* program, std::uint32_t* kind, std::uint8_t* value, std::uint32_t* length) {
    if (program->replaysByHand || !TakeAnswer(program)) return false;
    *kind = Buffer_ReadLong(&program->recording);
    *length = Buffer_ReadLong(&program->recording);
    Buffer_ReadBytes(&program->recording, value, *length);
    return true;
}
}  // namespace
bool SexyAppBase_RegistryReadKey(Program* program, const Text* name, std::uint32_t* kind, std::uint8_t* value, std::uint32_t* length, void* root) {
    if (Length(program->registryKey) == 0) return false;
    if (program->replays) return ReadRecorded(program, kind, value, length);
    RegistryPlace place(program, name);
    void* key;
    if (Call<int>(kRegistryOpen, root, Letters(place.folder), 0, kMayRead, &key) == 0) {
        if (Call<int>(kRegistryRead, key, Letters(place.name), 0, kind, value, length) == 0) {
            if (program->records) {
                RecordAnswer(program, Recorded::RegistryRead, true);
                Buffer_WriteLong(&program->recording, *kind);
                Buffer_WriteLong(&program->recording, *length);
                Buffer_WriteBytes(&program->recording, value, *length);
            }
            Call<int>(kRegistryClose, key);
            return true;
        }
        Call<int>(kRegistryClose, key);
    }
    RecordAnswer(program, Recorded::RegistryRead, false);
    return false;
}
REPLACE(0x5D2900, 20, SexyAppBase_RegistryReadKey, ecx, s0, s1, s2, s3, s4)
bool SexyAppBase_RegistryRead(Program* program, const Text* name, std::uint32_t* kind, std::uint8_t* value, std::uint32_t* length) {
    return SexyAppBase_RegistryReadKey(program, name, kind, value, length, kCurrentUser);
}
REPLACE(0x5D28D0, 16, SexyAppBase_RegistryRead, ecx, s0, s1, s2, s3)
bool SexyAppBase_RegistryReadString(Program* program, const Text* name, Text* value) {
    char letters[0x400];
    std::uint32_t kind, length = sizeof letters - 1;
    if (!SexyAppBase_RegistryRead(program, name, &kind, reinterpret_cast<std::uint8_t*>(letters), &length) || kind != kLetters) return false;
    letters[length] = 0;
    String_AssignC(value, letters);
    return true;
}
REPLACE(0x5D2DB0, 8, SexyAppBase_RegistryReadString, ecx, s0, s1)
bool SexyAppBase_RegistryReadInteger(Program* program, const Text* name, int* value) {
    std::uint32_t kind, length = sizeof(int);
    int number;
    if (!SexyAppBase_RegistryRead(program, name, &kind, reinterpret_cast<std::uint8_t*>(&number), &length) || kind != kNumber) return false;
    *value = number;
    return true;
}
REPLACE(0x5D2E40, 8, SexyAppBase_RegistryReadInteger, ecx, s0, s1)
bool SexyAppBase_RegistryReadBoolean(Program* program, const Text* name, bool* value) {
    int number;
    if (!SexyAppBase_RegistryReadInteger(program, name, &number)) return false;
    *value = number != 0;
    return true;
}
REPLACE(0x5D2E90, 8, SexyAppBase_RegistryReadBoolean, ecx, s0, s1)

bool SexyAppBase_FileExists(Program* program, const Text* path) {
    if (program->replays) return program->replaysByHand || TakeAnswer(program);
    PackFile* const file = PakFile_Open(Letters(*path), "rb");
    RecordAnswer(program, Recorded::FileThere, file != nullptr);
    if (!file) return false;
    PakFile_Close(file);
    return true;
}
REPLACE(0x5D3EC0, 4, SexyAppBase_FileExists, ecx, s0)
bool SexyAppBase_EraseFile(Program* program, const Text* path) { return program->replays || Call<int>(kDeleteFile, Letters(*path)) != 0; }
REPLACE(0x5D3FC0, 4, SexyAppBase_EraseFile, ecx, s0)

// The command line without the program's own name.
void SexyAppBase_ReadCommandLine(Program* program) {
    const auto find = [](const char* at, char letter) -> const char* {
        while (*at && *at != letter) ++at;
        return *at == letter ? at : nullptr;
    };
    const char* at = Call<const char*>(kCommandLine);
    if (*at == '"') {
        at = find(at + 1, '"');
        if (at) ++at;
    }
    if (at) at = find(at, ' ');
    if (at) {
        LocalText line(at + 1);
        CallVirtual(program, &ProgramTable::SplitCommandLine, &line);
    }
    program->commandLineRead = true;
}
REPLACE_VOID(0x5DE390, 0, SexyAppBase_ReadCommandLine, ecx)
// name=value, apart by spaces outside quotes.
void SexyAppBase_SplitCommandLine(Program* program, const Text* line) {
    LocalText name, value;
    bool quoted = false, inValue = false;
    for (int i = 0; i < Length(*line); ++i) {
        const char letter = Letters(*line)[i];
        bool ends = false;
        if (letter == '"') {
            quoted = !quoted;
            ends = !quoted;
        } else if (letter == ' ' && !quoted) ends = true;
        else if (letter == '=') inValue = true;
        else String_AddChar(inValue ? &value : &name, letter);
        if (i == Length(*line) - 1) ends = true;
        if (!ends || Length(name) == 0) continue;
        CallVirtual(program, &ProgramTable::CommandLineArgument, &name, &value);
        String_AssignC(&name, "");
        String_AssignC(&value, "");
        inValue = false;
    }
}
REPLACE_VOID(0x5DE470, 4, SexyAppBase_SplitCommandLine, ecx, s0)
}  // namespace pvzre
