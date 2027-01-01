#pragma once
// Files out of the archive, or from the disk when there is none (re/resources.md).
// The original has this code once in every part that was built by itself, each with variables of its own.
#include <cstdint>
#include <cstdio>

#include "framework/tables/file_tables.h"
#include "game_data.h"
#include "framework/library.h"
#include "game/tables.h"
#include "framework/widgets/widget_shared.h"
#include "replace.h"

namespace pvzre {
struct ArchiveFile { void* unused[2]; void* onDisk; };

// Reached through a piece of shared memory with the number of this process in its name; the two variables lie one after the other.
template <std::uintptr_t Variables> struct Archive {
    enum From : int { kFromStart = 0, kFromEnd = 2 };
    static void* Find() {
        void** const variables = reinterpret_cast<void**>(Variables);
        if (!variables[0]) {
            void* const processNumber = WindowsFunction(0x6D5080);
            void* const makeShared = WindowsFunction(0x6D507C);
            void* const showShared = WindowsFunction(0x6D5078);
            constexpr int kReadAndWrite = 4, kEverything = 0xF001F, kSize = sizeof(void*);
            char name[0x100];
            std::snprintf(name, sizeof name, "gPakInterfaceP_%d", CallLibrary<int>(processNumber, 0));
            variables[0] = CallLibrary<void*>(makeShared, 0, -1, 0, kReadAndWrite, 0, kSize, name);
            variables[1] = CallLibrary<void*>(showShared, 0, variables[0], kEverything, 0, 0, kSize);
        }
        return *static_cast<void**>(variables[1]);
    }
    static ArchiveFile* Open(const char* name, const char* toRead = GameText(0x6EE4F0)) {
        if (void* const archive = Find()) return CallVirtual<ArchiveFile*>(archive, &ArchiveTable::Open, name, toRead);
        void* const onDisk = Library_OpenFile(name, toRead);
        if (!onDisk) return nullptr;
        auto* const file = static_cast<ArchiveFile*>(Library_New(sizeof(ArchiveFile)));
        *file = {{nullptr, nullptr}, onDisk};
        return file;
    }
    static int Close(ArchiveFile* file) {
        if (void* const archive = Find()) return CallVirtual(archive, &ArchiveTable::Close, file);
        const int result = Library_CloseFile(file->onDisk);
        Library_Delete(file);
        return result;
    }
    static int Seek(ArchiveFile* file, int offset, int from) {
        if (void* const archive = Find()) return CallVirtual(archive, &ArchiveTable::Seek, file, offset, from);
        return Library_SeekFile(file->onDisk, offset, from);
    }
    static int Tell(ArchiveFile* file) {
        if (void* const archive = Find()) return CallVirtual(archive, &ArchiveTable::Tell, file);
        return Library_TellFile(file->onDisk);
    }
    static int Read(void* room, int count, ArchiveFile* file) {
        if (void* const archive = Find()) return CallVirtual(archive, &ArchiveTable::Read, room, 1, count, file);
        return Library_ReadFile(room, 1, count, file->onDisk);
    }
};
}  // namespace pvzre
