// See world.h.
#include "replay/hook.h"
#include "replay/world.h"

#include <windows.h>
#include <detours.h>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <vector>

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
Storage* __cdecl GetStorage() { return &g_storage; }
void* __cdecl NoService() { return nullptr; }
HWND __stdcall OwnWindow() {
    auto* app = *reinterpret_cast<unsigned char**>(kWindowOwnerAt);
    return app ? *reinterpret_cast<HWND*>(app + kWindowOf) : nullptr;
}

struct Text { std::uint32_t unknown0; union { char letters[16]; const char* far_; }; std::uint32_t length, room; const char* Get() const { return room > 15 ? far_ : letters; } };
static_assert(sizeof(Text) == 0x1C);
std::string g_data;
bool IsOurs(const char* path) { return !g_data.empty() && !_strnicmp(path, g_data.c_str(), g_data.size()) && !strstr(path, ".."); }

void(__cdecl* g_setFolder)(const Text*) = reinterpret_cast<void(__cdecl*)(const Text*)>(kSetFolderAt);
bool(__thiscall* g_write)(unsigned char*, const Text*, const void*, std::uint32_t) = reinterpret_cast<bool(__thiscall*)(unsigned char*, const Text*, const void*, std::uint32_t)>(kWriteFileAt);
bool(__thiscall* g_erase)(unsigned char*, const Text*) = reinterpret_cast<bool(__thiscall*)(unsigned char*, const Text*)>(kEraseFileAt);

void __cdecl SetFolder(const Text*) {
    Text t{}; t.far_ = g_data.c_str(); t.length = t.room = static_cast<std::uint32_t>(g_data.size()); g_setFolder(&t);
}
// Playing back, the original only takes the answer from the recording. It looks at the file afterwards and ends the program if it is not there (0x47067c).
bool __fastcall WriteFileToo(unsigned char* app, void*, const Text* name, const void* data, std::uint32_t size) {
    const bool good = g_write(app, name, data, size);
    if (good && IsOurs(name->Get())) {
        const std::filesystem::path p(name->Get()); std::error_code e; std::filesystem::create_directories(p.parent_path(), e);
        std::ofstream(p, std::ios::binary).write(static_cast<const char*>(data), size);
    }
    return good;
}
bool __fastcall EraseFileToo(unsigned char* app, void*, const Text* name) {
    const bool good = g_erase(app, name);
    if (IsOurs(name->Get())) DeleteFileA(name->Get());
    return good;
}
HINSTANCE __stdcall OpensNothing(HWND, const char*, const char*, const char*, const char*, int) { return reinterpret_cast<HINSTANCE>(33); }  // as if it had been opened
}  // namespace

bool World_Lead(unsigned slot, void* to) {
    auto* p = reinterpret_cast<void**>(slot); DWORD old;
    if (!VirtualProtect(p, sizeof *p, PAGE_READWRITE, &old)) return false;
    *p = to; VirtualProtect(p, sizeof *p, old, &old); return true;
}

int World_Enter(const std::wstring& cloud, const std::string& data) {
    g_data = data; std::error_code e; std::filesystem::create_directories(g_data, e);
    for (const auto& f : std::filesystem::directory_iterator(cloud, e)) {
        std::ifstream in(f.path(), std::ios::binary); const std::vector<char> all((std::istreambuf_iterator<char>(in)), {});
        g_storage.Write(f.path().filename().string().c_str(), all.data(), static_cast<int>(all.size()));
    }
    return World_Lead(kStorageSlot, reinterpret_cast<void*>(GetStorage)) && World_Lead(kStatsSlot, reinterpret_cast<void*>(NoService)) && World_Lead(kOpenSlot, reinterpret_cast<void*>(OpensNothing)) && World_Lead(kActiveWindowSlot, reinterpret_cast<void*>(OwnWindow)) ? g_storage.Count() : -1;
}
void World_Attach() {
    Hook(reinterpret_cast<void**>(&g_setFolder), reinterpret_cast<void*>(SetFolder));
    Hook(reinterpret_cast<void**>(&g_write), reinterpret_cast<void*>(WriteFileToo));
    Hook(reinterpret_cast<void**>(&g_erase), reinterpret_cast<void*>(EraseFileToo));
}
}  // namespace pvzre
