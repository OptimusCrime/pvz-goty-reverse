#pragma once
// For looking for mistakes: every piece of memory ends at a page that nobody may touch, and a piece given back is closed for a while.
#include <cstddef>

namespace pvzre {
bool GuardedMemory_IsOn();  // PVZRE_GUARD=1 in the environment
void* GuardedMemory_New(std::size_t size);  // null: no room there, take it from the library
bool GuardedMemory_Free(void* block);       // false: it did not come from here
std::size_t GuardedMemory_Size(void* block);
}  // namespace pvzre
