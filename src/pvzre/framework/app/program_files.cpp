// Whole files read and written, also out of and into a recording and the memory shared with other programs; the settings kept in the registry (re/framework_app.md).
#include <cstring>

#include "framework/app/program_shared.h"
#include "framework/misc/pack_shared.h"

namespace pvzre {
using namespace misc;
Text* File_GetFolder(Text* result, const Text* path, bool withSlash);
Text* File_GetFullPath(Text* result, const Text* path);
void File_MakeFolders(const Text* path);
Text* String_CopyForPath(Text* result, const Text* text);
void Buffer_SetData(Buffer* buffer, const std::uint8_t* from, int count);
PackFile* PakFile_Open(const char* path, const char* mode);
int PakFile_Close(PackFile* file);
int PakFile_Seek(PackFile* file, int distance, int origin);
int PakFile_Tell(PackFile* file);
int PakFile_Read(void* to, int size, int count, PackFile* file);
bool SexyAppBase_RegistryReadInteger(Program* program, const Text* name, int* value);
bool SexyAppBase_RegistryReadBoolean(Program* program, const Text* name, bool* value);
bool SexyAppBase_RegistryWriteInteger(Program* program, const Text* name, int value);
void SexyAppBase_EnableCustomCursors(Program* program, bool on);
struct SharedCache; struct Text; bool SharedCache_OpenRead(SharedCache* cache, const Text* name, const Text* kind, std::uint8_t** entry, int* size);
struct SharedCache; void SharedCache_CloseRead(SharedCache* cache, std::uint8_t* entry);
struct SharedCache; struct Text; std::uint8_t* SharedCache_OpenWrite(SharedCache* cache, const Text* name, const Text* kind, int size);
struct SharedCache; bool SharedCache_Announce(SharedCache* cache, std::uint8_t* entry);
struct SharedCache; void SharedCache_CloseWrite(SharedCache* cache, std::uint8_t* entry);
struct SharedCache; struct Text; void SharedCache_SendRequest(SharedCache* cache, const Text* name, const Text* kind, const Text* words);
namespace {
ORIGINAL(0x6A0FA1, void*, Disk_OpenFile, (const char* path, const char* mode), STACK(1) STACK(0))
ORIGINAL(0x6A102F, int, Disk_CloseFile, (void* file), STACK(0))
ORIGINAL(0x6A14CA, int, Disk_Write, (const void* from, int size, int count, void* file), STACK(3) STACK(2) STACK(1) STACK(0))
ORIGINAL(0x68EAD7, void*, NewRoom, (std::size_t size), STACK(0))
ORIGINAL(0x6A00DB, void, FreeRow, (void* block), STACK(0))
inline bool Shared_OpenRead(void* cache, const Text* path, const Text* kind, std::uint8_t** room, int* size) { return Same<bool>(static_cast<bool (*)(SharedCache*, const Text*, const Text*, std::uint8_t**, int*)>(pvzre::SharedCache_OpenRead), cache, path, kind, room, size); }
inline void Shared_CloseRead(void* cache, std::uint8_t* room) { return Same<void>(static_cast<void (*)(SharedCache*, std::uint8_t*)>(pvzre::SharedCache_CloseRead), cache, room); }
inline std::uint8_t* Shared_OpenWrite(void* cache, const Text* path, const Text* kind, int size) { return Same<std::uint8_t*>(static_cast<std::uint8_t* (*)(SharedCache*, const Text*, const Text*, int)>(pvzre::SharedCache_OpenWrite), cache, path, kind, size); }
inline void Shared_Announce(void* cache, std::uint8_t* room) { return Same<void>(static_cast<bool (*)(SharedCache*, std::uint8_t*)>(pvzre::SharedCache_Announce), cache, room); }
inline void Shared_CloseWrite(void* cache, std::uint8_t* room) { return Same<void>(static_cast<void (*)(SharedCache*, std::uint8_t*)>(pvzre::SharedCache_CloseWrite), cache, room); }
inline void Shared_SendRequest(void* cache, const Text* path, const Text* kind, const Text* other) { return Same<void>(static_cast<void (*)(SharedCache*, const Text*, const Text*, const Text*)>(pvzre::SharedCache_SendRequest), cache, path, kind, other); }
void* const kCache = reinterpret_cast<void*>(0x7E37E0);
constexpr const char* kKind = "Buffer";

// Another copy of the program finds the file in shared memory: one byte that says whether there is one, then all of it.
void Share(const Program* program, const Text* path, const void* data, int size, bool exists) {
    if (!program->sharesFiles || !program->keepsPictures) return;
    std::uint8_t* room;
    {
        LocalText kind([](Text* t) { String_FromC(t, kKind); });
        LocalText full([path](Text* t) { File_GetFullPath(t, path); });
        room = Shared_OpenWrite(kCache, &full, &kind, size + 1);
    }
    if (!room) return;
    room[0] = exists;
    if (exists) std::memcpy(room + 1, data, size);
    Shared_Announce(kCache, room);
    Shared_CloseWrite(kCache, room);
    LocalText kind([](Text* t) { String_FromC(t, kKind); });
    LocalText other([path](Text* t) { File_GetFullPath(t, path); });
    LocalText full([path](Text* t) { File_GetFullPath(t, path); });
    Shared_SendRequest(kCache, &full, &kind, &other);
}
}  // namespace

bool SexyAppBase_WriteBytesToFile(Program* program, const Text* path, const void* data, int size) {
    if (program->replays) return program->replaysByHand || TakeAnswer(program);
    {
        LocalText folder([path](Text* t) { File_GetFolder(t, path, false); });
        File_MakeFolders(&folder);
    }
    void* const file = Disk_OpenFile(Letters(*path), "w+b");
    if (!file) {
        RecordAnswer(program, Recorded::FileWritten, false);
        return false;
    }
    Disk_Write(data, 1, size, file);
    Disk_CloseFile(file);
    RecordAnswer(program, Recorded::FileWritten, true);
    Share(program, path, data, size, true);
    return true;
}
REPLACE(0x5D3390, 12, SexyAppBase_WriteBytesToFile, ecx, s0, s1, s2)
// Recording and playing back step in front of this one (replay/hook.h), so it is called by its address.
ORIGINAL(0x5D3390, bool, File_WriteBytes, (Program* program, const Text* path, const void* data, int size), STACK(3) STACK(2) STACK(1) REG(ecx, 0))

bool App_WriteBuffer(Program* program, const Text* path, Buffer* buffer) {
    const int size = Buffer_GetLength(buffer);
    return File_WriteBytes(program, path, Buffer_GetData(buffer), size);
}
REPLACE(0x5D3730, 8, App_WriteBuffer, ecx, s0, s1)

bool App_ReadBuffer(Program* program, const Text* path, Buffer* buffer, bool unrecorded) {
    if (program->replays && !unrecorded) {
        if (program->replaysByHand || !TakeAnswer(program)) return false;
        const int size = Buffer_ReadLong(&program->recording);
        Buffer_Clear(buffer);
        for (int i = 0; i < size; ++i) Buffer_WriteByte(buffer, Buffer_ReadByte(&program->recording));
        return true;
    }
    if (program->sharesFiles) {
        std::uint8_t* room;
        int size;
        bool found;
        {
            LocalText kind([](Text* t) { String_FromC(t, kKind); });
            LocalText full([path](Text* t) { File_GetFullPath(t, path); });
            found = Shared_OpenRead(kCache, &full, &kind, &room, &size);
        }
        if (found) {
            if (!room[0]) return false;
            Buffer_Clear(buffer);
            Buffer_SetData(buffer, room + 1, size - 1);
            Shared_CloseRead(kCache, room);
            return true;
        }
    }
    PackFile* const file = PakFile_Open(Letters(*path), "rb");
    if (!file) {
        if (!unrecorded) RecordAnswer(program, Recorded::Buffer, false);
        Share(program, path, nullptr, 0, false);
        return false;
    }
    enum Origin : int { kStart, kHere, kEnd };
    PakFile_Seek(file, 0, kEnd);
    const int size = PakFile_Tell(file);
    PakFile_Seek(file, 0, kStart);
    auto* const data = static_cast<std::uint8_t*>(NewRoom(size));
    PakFile_Read(data, 1, size, file);
    PakFile_Close(file);
    Buffer_Clear(buffer);
    Buffer_SetData(buffer, data, size);
    Share(program, path, data, size, true);
    if (program->records && !unrecorded) {
        RecordAnswer(program, Recorded::Buffer, true);
        Buffer_WriteLong(&program->recording, size);
        Buffer_WriteBytes(&program->recording, data, size);
    }
    FreeRow(data);
    return true;
}
REPLACE(0x5D3760, 12, App_ReadBuffer, ecx, s0, s1, s2)

void SexyAppBase_ReadRegistry(Program* program) {
    program->registryRead = true;
    {
        LocalText name([](Text* t) { String_FromC(t, "RegistryKey"); });
        LocalText before([program](Text* t) { String_CopyForPath(t, &program->registryKey); });
        LocalText read([&](Text* t) { SexyAppBase_GetString(program, t, &name, &before); });
        LocalText key([&](Text* t) { String_CopyForPath(t, &read); });
        String_AssignString(&program->registryKey, &key);
    }
    if (Length(program->registryKey) == 0) return;
    int value;
    const auto read = [program](const char* called, int* to) {
        LocalText name([called](Text* t) { String_FromC(t, called); });
        return SexyAppBase_RegistryReadInteger(program, &name, to);
    };
    constexpr double kPercent = 100;
    if (read("MusicVolume", &value)) program->musicVolume = value / kPercent;
    if (read("SfxVolume", &value)) program->soundVolume = value / kPercent;
    if (read("Muted", &value)) program->muted = value;
    if (read("ScreenMode", &value)) program->windowed = value == 0;
    read("PreferredX", &program->x);
    read("PreferredY", &program->y);
    if (read("CustomCursors", &value)) SexyAppBase_EnableCustomCursors(program, value != 0);
    {
        LocalText name([](Text* t) { String_FromC(t, "WaitForVSync"); });
        SexyAppBase_RegistryReadBoolean(program, &name, &program->waitsForScreen);
    }
    if (read("InProgress", &value)) program->endedWell = value == 0;
    if (SexyAppBase_IsScreenSaver(program)) return;
    LocalText name([](Text* t) { String_FromC(t, "InProgress"); });
    SexyAppBase_RegistryWriteInteger(program, &name, 1);
}
REPLACE_VOID(0x5D2ED0, 0, SexyAppBase_ReadRegistry, ecx)

// The function that knows the folders of Windows, out of one of its libraries.
void* Shell_GetFolderPath(const char* called, void** library) {
    void* found = nullptr;
    *library = windows::Call<void*>(windows::kLoadLibrary, called);
    if (*library) {
        found = windows::Call<void*>(windows::kFunctionOfLibrary, *library, "SHGetFolderPathA");
        if (!found) {
            windows::Call<int>(windows::kFreeLibrary, *library);
            *library = nullptr;
        }
    }
    return found;
}
REPLACE(0x5CB000, 0, Shell_GetFolderPath, s0, s1)
// Slip of the original: what the second library gives is thrown away, and it then calls a null pointer.
Text* SexyAppBase_GetDesktopFolder(Program*, Text* result) {
    using GetFolder = int(__stdcall*)(void* window, int number, void* token, std::uint32_t flags, char* path);
    constexpr int kDesktop = 0;
    LocalText folder("");
    void* library;
    void* get = Shell_GetFolderPath("shell32.dll", &library);
    if (!get || !library) get = Shell_GetFolderPath("shfolder.dll", &library);
    if (library) {
        char path[260];
        reinterpret_cast<GetFolder>(get)(nullptr, kDesktop, nullptr, 0, path);
        String_AssignC(&folder, path);
        windows::Call<int>(windows::kFreeLibrary, library);
    }
    return String_Copy(result, &folder);
}
REPLACE(0x5E1970, 4, SexyAppBase_GetDesktopFolder, ecx, s0)
}  // namespace pvzre
