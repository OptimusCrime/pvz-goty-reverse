#pragma once
// Files out of the archive, or from the disk when there is none (re/resources.md).
// The original has this code once in every part that was built by itself, each with variables of its own.
#include <cstdint>
#include <cstdio>

#include "game/tables.h"
#include "framework/widgets/widget_shared.h"
#include "replace.h"

namespace pvzre {
struct ArchiveFile { void* unused[2]; void* onDisk; };
ORIGINAL(0x6A0FA1, void*, Crt_OpenFile, (const char* name, const char* how), STACK(1) STACK(0))
ORIGINAL(0x6A102F, int, Crt_CloseFile, (void* file), STACK(0))
ORIGINAL(0x6A1671, int, Crt_SeekFile, (void* file, int offset, int from), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6A1893, int, Crt_TellFile, (void* file), STACK(0))
ORIGINAL(0x6A134B, int, Crt_ReadFile, (void* room, int size, int count, void* file), STACK(3) STACK(2) STACK(1) STACK(0))

// Reached through a piece of shared memory with the number of this process in its name; the two variables lie one after the other.
template <std::uintptr_t Variables> struct Archive {
    enum Call : int { kOpen = 4, kClose = 8, kSeek = 0xC, kTell = 0x10, kRead = 0x14 };
    enum From : int { kFromStart = 0, kFromEnd = 2 };
    static void* Find() {
        void** const variables = reinterpret_cast<void**>(Variables);
        if (!variables[0]) {
            void* const processNumber = reinterpret_cast<void*>(0x6D5080);
            void* const makeShared = reinterpret_cast<void*>(0x6D507C);
            void* const showShared = reinterpret_cast<void*>(0x6D5078);
            constexpr int kReadAndWrite = 4, kEverything = 0xF001F, kSize = sizeof(void*);
            char name[0x100];
            std::snprintf(name, sizeof name, "gPakInterfaceP_%d", CallLibrary<int>(processNumber, 0));
            variables[0] = CallLibrary<void*>(makeShared, 0, -1, 0, kReadAndWrite, 0, kSize, name);
            variables[1] = CallLibrary<void*>(showShared, 0, variables[0], kEverything, 0, 0, kSize);
        }
        return *static_cast<void**>(variables[1]);
    }
    static ArchiveFile* Open(const char* name, const char* toRead = reinterpret_cast<const char*>(0x6EE4F0)) {
        if (void* const archive = Find()) return CallVirtual<ArchiveFile*>(archive, kOpen, name, toRead);
        void* const onDisk = Crt_OpenFile(name, toRead);
        if (!onDisk) return nullptr;
        auto* const file = static_cast<ArchiveFile*>(Widget_NewBlock(sizeof(ArchiveFile)));
        *file = {{nullptr, nullptr}, onDisk};
        return file;
    }
    static int Close(ArchiveFile* file) {
        if (void* const archive = Find()) return CallVirtual<int>(archive, kClose, file);
        const int result = Crt_CloseFile(file->onDisk);
        Widget_FreeBlock(file);
        return result;
    }
    static int Seek(ArchiveFile* file, int offset, int from) {
        if (void* const archive = Find()) return CallVirtual<int>(archive, kSeek, file, offset, from);
        return Crt_SeekFile(file->onDisk, offset, from);
    }
    static int Tell(ArchiveFile* file) {
        if (void* const archive = Find()) return CallVirtual<int>(archive, kTell, file);
        return Crt_TellFile(file->onDisk);
    }
    static int Read(void* room, int count, ArchiveFile* file) {
        if (void* const archive = Find()) return CallVirtual<int>(archive, kRead, room, 1, count, file);
        return Crt_ReadFile(room, 1, count, file->onDisk);
    }
};
}  // namespace pvzre
