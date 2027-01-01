#pragma once
// Entries in memory shared with other games (shared_cache.cpp): written and read piece by piece, one after the other.
#include <cstddef>
#include <cstdint>
#include <type_traits>

#include "game_data.h"
#include "framework/misc/text_shared.h"

namespace pvzre {
struct SharedCache;
inline constexpr GamePlace<SharedCache> g_sharedCache{0x7E37E0};

bool SharedCache_IsConnected(SharedCache* cache);
bool SharedCache_OpenRead(SharedCache* cache, const Text* name, const Text* kind, std::uint8_t** entry, int* size);
void SharedCache_CloseRead(SharedCache* cache, std::uint8_t* entry);
std::uint8_t* SharedCache_OpenWrite(SharedCache* cache, const Text* name, const Text* kind, int size);
void SharedCache_CloseWrite(SharedCache* cache, std::uint8_t* entry);
void SharedCache_SendRequest(SharedCache* cache, const Text* name, const Text* kind, const Text* words);
bool SharedCache_Announce(SharedCache* cache, std::uint8_t* entry);
void SharedCache_WriteBytes(std::uint8_t** at, const void* from, int length);
void SharedCache_ReadBytes(std::uint8_t** at, void* to, int length);
void SharedCache_WriteString(std::uint8_t** at, const Text* text);
void SharedCache_ReadString(std::uint8_t** at, Text* text);

namespace misc {
class EntryReader {
public:
    explicit EntryReader(std::uint8_t* entry) : at_(entry) {}
    void Bytes(void* to, int length) { SharedCache_ReadBytes(&at_, to, length); }
    void Words(Text* text) { SharedCache_ReadString(&at_, text); }
    template <class... Values> void Read(Values&... values) {
        static_assert((std::is_trivially_copyable_v<Values> && ...));
        (Bytes(&values, sizeof values), ...);
    }
    int Number() { int number = 0; Read(number); return number; }
private:
    std::uint8_t* at_;
};
class EntryWriter {
public:
    explicit EntryWriter(std::uint8_t* entry) : at_(entry) {}
    void Bytes(const void* from, int length) { SharedCache_WriteBytes(&at_, from, length); }
    void Words(const Text& text) { SharedCache_WriteString(&at_, &text); }
    template <class... Values> void Write(const Values&... values) {
        static_assert((std::is_trivially_copyable_v<Values> && ...));
        (Bytes(&values, sizeof values), ...);
    }
    std::uint8_t* Place() const { return at_; }
private:
    std::uint8_t* at_;
};
}  // namespace misc
}  // namespace pvzre
