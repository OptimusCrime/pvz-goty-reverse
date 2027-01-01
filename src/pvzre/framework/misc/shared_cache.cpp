// Memory shared with other games of the maker's: pictures and sounds once decoded (re/framework_app.md).
// Another program with a window for it must run; this game never finds one, so nothing here does anything but say no.
#include "layout.h"
#include "framework/containers/container_functions.h"
#include "framework/texts.h"
#include "game_data.h"
#include <cstdio>
#include <cstring>

#include "framework/library.h"
#include "framework/misc/shared_cache.h"
#include "framework/widgets/widget_shared.h"
#include "game/app/app_originals.h"

namespace pvzre {
struct EntryNode { EntryNode *left, *parent, *right; std::uint8_t* entry; void* handle; char colour; bool isEnd; };
struct EntryMap { void* owner; int unused[5]; EntryNode* end; std::uint32_t count; };
struct EntryPlace { void* owner; EntryNode* node; };
struct AddedEntry { EntryPlace place; bool isNew; };
static_assert(containers::kSameNodes<EntryNode, containers::IntMap> && containers::kSameNodes<EntryNode, containers::NumberMap>);
struct OpenEntry { std::uint8_t* entry; void* handle; };
struct SharedCache {
    void* lock[6];     // Windows: a critical section
    int version;       // the first of four numbers the other program leaves in shared memory
    void* window;      // the second: its window
    int more[2];
    int message;       // what its window is sent; none: not connected
    EntryMap open;
};
static_assert(In32Bits(offsetof(SharedCache, window) == 0x1C && offsetof(SharedCache, message) == 0x28 && offsetof(SharedCache, open) == 0x2C));
void* CriticalSection_Construct(void* section);
void CriticalSection_Destruct(void* section);
inline void Map_Construct_61bf70(EntryMap* map, const void* order, const void* allocator) { return Same<void>(containers::IntMap_Construct, map, order, allocator); }
inline void Map_Destruct_61c010(EntryMap* map) { return Same<void>(containers::IntMap_FreeAll, map); }
inline EntryPlace* Map_Find_616b00(EntryMap* map, EntryPlace* result, std::uint8_t* const* entry) { return Same<EntryPlace*>(containers::NumberMap_Find, map, result, entry); }
inline AddedEntry* Map_Add_616340(EntryMap* map, AddedEntry* result, const OpenEntry* entry) { return Same<AddedEntry*>(containers::NumberMap_Add, map, result, entry); }
inline EntryPlace* Map_Erase_616560(EntryMap* map, EntryPlace* result, void* owner, EntryNode* node) { return reinterpret_cast<EntryPlace*>(pvzre::containers::IntMap_Erase(reinterpret_cast<containers::IntMap*>(map), reinterpret_cast<containers::IntMap::Place*>(result), containers::PlaceAt<containers::IntMap::Place>(owner, node))); }

namespace {
// Functions of Windows, by the places the original keeps them in.
enum WindowsFunction : std::uintptr_t {
    kSendMessage = 0x6D53D4, kProcessNumber = 0x6D512C, kMakeShared = 0x6D507C, kShowShared = 0x6D5078, kOpenShared = 0x6D515C, kHideShared = 0x6D5138, kCloseHandle = 0x6D50EC,
    kEnter = 0x6D50E4, kLeave = 0x6D50D4, kNameMessage = 0x6D5368
};
template <class Result, class... Arguments> Result Windows(WindowsFunction function, Arguments... arguments) {
    return CallLibrary<Result>(reinterpret_cast<void*>(function), 0, arguments...);
}
constexpr int kEverything = 0xF001F;
void* MakeShared(const char* name, int size) {
    constexpr int kOnlyInMemory = -1, kReadAndWrite = 4;
    return Windows<void*>(kMakeShared, kOnlyInMemory, 0, kReadAndWrite, 0, size, name);
}
template <class Room> Room* Show(void* handle, int size) { return Windows<Room*>(kShowShared, handle, kEverything, 0, 0, size); }

// What stands before an entry in shared memory.
struct Request { char name[0x100], kind[0x200]; int size; };
static_assert(sizeof(Request) == 0x304);
void Fill(Request& request, const Text* name, const Text* kind) {
    std::strcpy(request.name, Letters(name));
    std::strcpy(request.kind, Letters(kind));
}
void* MakeRequest(int size) {
    char name[0x104];
    std::snprintf(name, sizeof name, "SexyCacheReq#%d", Windows<int>(kProcessNumber));
    return MakeShared(name, size);
}
enum Told : int { kWanted = 0, kReady = 1, kDo = 2 };
int Tell(const SharedCache* cache, Told what) { return Windows<int>(kSendMessage, cache->window, cache->message, static_cast<int>(what), Windows<int>(kProcessNumber)); }

struct Locked {
    SharedCache* cache;
    explicit Locked(SharedCache* cache) : cache(cache) { Windows<void>(kEnter, cache); }
    ~Locked() { Windows<void>(kLeave, cache); }
};
void Remember(SharedCache* cache, const OpenEntry& entry) {
    Locked locked(cache);
    AddedEntry added;
    Map_Add_616340(&cache->open, &added, &entry);
}
// The memory begins so many bytes before the entry.
void Close(SharedCache* cache, std::uint8_t* entry, int before) {
    Locked locked(cache);
    EntryPlace place, next;
    Map_Find_616b00(&cache->open, &place, &entry);
    if (place.node == cache->open.end) return;
    Windows<int>(kHideShared, place.node->entry - before);
    Windows<int>(kCloseHandle, place.node->handle);
    Map_Erase_616560(&cache->open, &next, place.owner, place.node);
}
}  // namespace

SharedCache* SharedCache_Construct(SharedCache* cache) {
    CriticalSection_Construct(cache);
    char order = 0, allocator = 0;
    Map_Construct_61bf70(&cache->open, &order, &allocator);
    cache->message = 0;
    cache->window = nullptr;
    cache->version = 0;
    void* const handle = Windows<void*>(kOpenShared, kEverything, 0, "SexyCacheData");
    if (!handle) return cache;
    constexpr int kHeadSize = 0x10;
    const void* const head = Show<void>(handle, kHeadSize);
    std::memcpy(&cache->version, head, kHeadSize);
    Windows<int>(kHideShared, head);
    Windows<int>(kCloseHandle, handle);
    cache->message = Windows<int>(kNameMessage, "SexyCacheMessage");
    return cache;
}
REPLACE(0x612410, 0, SharedCache_Construct, ecx)

void SharedCache_FreeAtExit(SharedCache* cache) {
    Map_Destruct_61c010(&cache->open);
    Library_Delete(*reinterpret_cast<void**>(&cache->open));
    CriticalSection_Destruct(cache);
}
REPLACE_VOID(0x612380, 0, SharedCache_FreeAtExit, ecx)

bool SharedCache_IsConnected(SharedCache* cache) { return cache->message != 0; }
REPLACE(0x612510, 0, SharedCache_IsConnected, ecx)
void SharedCache_Disconnect(SharedCache* cache) { cache->message = 0; }
REPLACE_VOID(0x612530, 0, SharedCache_Disconnect, ecx)

bool SharedCache_OpenRead(SharedCache* cache, const Text* name, const Text* kind, std::uint8_t** entry, int* size) {
    if (!cache->message) return false;
    void* const handle = MakeRequest(sizeof(Request));
    Request* const request = Show<Request>(handle, sizeof(Request));
    Fill(*request, name, kind);
    request->size = 0;
    bool found = false;
    if (const int number = Tell(cache, kWanted)) {
        char dataName[0x104];
        std::snprintf(dataName, sizeof dataName, "SexyCacheData#%d", number);
        if (void* const data = Windows<void*>(kOpenShared, kEverything, 0, dataName)) {
            *entry = Show<std::uint8_t>(data, request->size);
            Remember(cache, {*entry, data});
            found = true;
        }
        *size = request->size;
    }
    Windows<int>(kHideShared, request);
    Windows<int>(kCloseHandle, handle);
    return found;
}
REPLACE(0x612550, 16, SharedCache_OpenRead, ecx, s0, s1, s2, s3)

void SharedCache_CloseRead(SharedCache* cache, std::uint8_t* entry) { Close(cache, entry, 0); }
REPLACE_VOID(0x612780, 4, SharedCache_CloseRead, ecx, s0)

std::uint8_t* SharedCache_OpenWrite(SharedCache* cache, const Text* name, const Text* kind, int size) {
    if (!cache->message) return nullptr;
    const int whole = size + static_cast<int>(sizeof(Request));
    void* const handle = MakeRequest(whole);
    Request* const request = Show<Request>(handle, whole);
    Fill(*request, name, kind);
    request->size = size;
    auto* const entry = reinterpret_cast<std::uint8_t*>(request + 1);
    Remember(cache, {entry, handle});
    return entry;
}
REPLACE(0x612940, 12, SharedCache_OpenWrite, ecx, s0, s1, s2)

void SharedCache_CloseWrite(SharedCache* cache, std::uint8_t* entry) { Close(cache, entry, sizeof(Request)); }
REPLACE_VOID(0x612AC0, 4, SharedCache_CloseWrite, ecx, s0)

void SharedCache_SendRequest(SharedCache* cache, const Text* name, const Text* kind, const Text* words) {
    const int length = static_cast<int>(words->size) + 1;
    std::uint8_t* const entry = SharedCache_OpenWrite(cache, name, kind, length);
    if (!entry) return;
    std::memcpy(entry, Letters(words), length);
    Tell(cache, kDo);
    SharedCache_CloseWrite(cache, entry);
}
REPLACE_VOID(0x6128B0, 12, SharedCache_SendRequest, ecx, s0, s1, s2)

// The other program may be gone by now: then the connection ends.
bool SharedCache_Announce(SharedCache* cache, std::uint8_t* entry) {
    constexpr int kNobody = -1;
    {
        Locked locked(cache);
        EntryPlace place;
        Map_Find_616b00(&cache->open, &place, &entry);
        if (place.node == cache->open.end) return false;
    }
    if (Tell(cache, kReady) != kNobody) return true;
    cache->message = 0;
    return false;
}
REPLACE(0x612BF0, 4, SharedCache_Announce, ecx, s0)

void SharedCache_WriteBytes(std::uint8_t** at, const void* from, int length) {
    std::memcpy(*at, from, length);
    *at += length;
}
REPLACE_VOID(0x612CC0, 0, SharedCache_WriteBytes, s0, s1, s2)
void SharedCache_ReadBytes(std::uint8_t** at, void* to, int length) {
    std::memcpy(to, *at, length);
    *at += length;
}
REPLACE_VOID(0x612D30, 0, SharedCache_ReadBytes, s0, s1, s2)

void SharedCache_WriteString(std::uint8_t** at, const Text* text) {
    const int length = static_cast<int>(text->size);
    SharedCache_WriteBytes(at, &length, sizeof length);
    SharedCache_WriteBytes(at, Letters(text), length);
}
REPLACE_VOID(0x612CF0, 0, SharedCache_WriteString, s0, s1)
void SharedCache_ReadString(std::uint8_t** at, Text* text) {
    int length;
    SharedCache_ReadBytes(at, &length, sizeof length);
    String_ResizeZero(text, length);
    SharedCache_ReadBytes(at, const_cast<char*>(Letters(text)), length);
}
REPLACE_VOID(0x612D60, 0, SharedCache_ReadString, s0, s1)
}  // namespace pvzre
