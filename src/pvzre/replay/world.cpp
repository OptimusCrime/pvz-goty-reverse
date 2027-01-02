// See world.h.
#include "replay/hook.h"
#include "system.h"
#include "replay/world.h"
#include "game_data.h"

#if defined(_WIN32) && !defined(PVZRE_OWN_PLACES)
#include <windows.h>
#endif
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <vector>
#include "framework/app/program_record.h"
#include "framework/app/recorded.h"
#include "framework/library.h"
#include "framework/misc/text_shared.h"
#include "game/tables.h"

namespace pvzre {
namespace {
// Steam's storage as the game calls it: these seven, in this order.
class Storage {
public:
    virtual bool Write(const char* name, const void* data, int size) { auto* p = static_cast<const char*>(data); files_[name].assign(p, p + size); return true; }
    virtual int Size(const char* name) { auto f = files_.find(name); return f == files_.end() ? 0 : static_cast<int>(f->second.size()); }
    virtual int Read(const char* name, void* data, int room) {
        auto f = files_.find(name); if (f == files_.end()) return 0;
        const int n = (std::min)(room, static_cast<int>(f->second.size())); memcpy(data, f->second.data(), n); return n;
    }
    virtual bool Exists(const char* name) { return files_.count(name) != 0; }
    virtual int Count() { return static_cast<int>(files_.size()); }
    virtual const char* NameAndSize(int index, int* size) {
        if (index < 0 || index >= Count()) { *size = 0; return ""; }
        auto f = std::next(files_.begin(), index); *size = static_cast<int>(f->second.size()); return f->first.c_str();
    }
    virtual bool Room(int* all, int* left) { *all = *left = 100'000'000; return true; }
private:
    std::map<std::string, std::vector<char>> files_;
};
Storage g_storage;
Storage* GetStorage() { return &g_storage; }
void* NoService() { return nullptr; }
void* PVZRE_SYSTEM_CALL OwnWindow() {
    const auto* const program = reinterpret_cast<const Program*>(g_newRecordsApp);
    return program ? program->window : nullptr;
}

std::string g_data;
bool IsOurs(const char* path) { return !g_data.empty() && Library_CompareStartNoCase(path, g_data.c_str(), static_cast<int>(g_data.size())) == 0 && !strstr(path, ".."); }

using SetFolder = FreeStep<kSetFolderAt, AppData_SetFolder>;
using WriteFileStep = Step<kWriteFileAt, SexyAppBase_WriteBytesToFile>;
using EraseFileStep = Step<kEraseFileAt, SexyAppBase_EraseFile>;

void SetOurFolder(const Text*) {
    Text t{}; t.elsewhere = g_data.data(); t.size = t.capacity = static_cast<std::uint32_t>(g_data.size()); SetFolder::GoOn(&t);
}
// Playing back, the original only takes the answer from the recording. It looks at the file afterwards and ends the program if it is not there (0x47067c).
bool WriteFileToo(Program* program, const Text* name, const void* data, int size) {
    const bool good = WriteFileStep::GoOn(program, name, data, size);
    if (good && IsOurs(misc::Letters(*name))) {
        const std::filesystem::path p = PathOnDisk(misc::Letters(*name));
        std::error_code e; std::filesystem::create_directories(p.parent_path(), e);
        std::ofstream(p, std::ios::binary).write(static_cast<const char*>(data), size);
    }
    return good;
}
bool EraseFileToo(Program* program, const Text* name) {
    const bool good = EraseFileStep::GoOn(program, name);
    std::error_code ignored;
    if (IsOurs(misc::Letters(*name))) std::filesystem::remove(PathOnDisk(misc::Letters(*name)), ignored);
    return good;
}
std::intptr_t PVZRE_SYSTEM_CALL OpensNothing(void*, const char*, const char*, const char*, const char*, int) { return 33; }  // as if it had been opened
}  // namespace

bool World_Lead(unsigned slot, void* to) {
    auto* const place = static_cast<void**>(WindowsFunction(slot));
#if defined(_WIN32) && !defined(PVZRE_OWN_PLACES)  // there the table can not be written otherwise
    DWORD before;
    if (!VirtualProtect(place, sizeof *place, PAGE_READWRITE, &before)) return false;
    *place = to;
    VirtualProtect(place, sizeof *place, before, &before);
#else
    *place = to;
#endif
    return true;
}

int World_Enter(const std::filesystem::path& cloud, const std::string& data) {
    g_data = data;
    std::error_code e;
    std::filesystem::create_directories(PathOnDisk(g_data.c_str()), e);
    for (const auto& f : std::filesystem::directory_iterator(cloud, e)) {
        std::ifstream in(f.path(), std::ios::binary); const std::vector<char> all((std::istreambuf_iterator<char>(in)), {});
        g_storage.Write(f.path().filename().string().c_str(), all.data(), static_cast<int>(all.size()));
    }
    return World_Lead(kStorageSlot, reinterpret_cast<void*>(GetStorage)) && World_Lead(kStatsSlot, reinterpret_cast<void*>(NoService)) && World_Lead(kOpenSlot, reinterpret_cast<void*>(OpensNothing)) && World_Lead(kActiveWindowSlot, reinterpret_cast<void*>(OwnWindow)) ? g_storage.Count() : -1;
}
void World_Attach() {
    SetFolder::In(SetOurFolder);
    WriteFileStep::In(WriteFileToo);
    EraseFileStep::In(EraseFileToo);
}
}  // namespace pvzre
