#pragma once
// What the game holds by a handle: files, searches, locks between programs. A handle is a small number, because the game keeps some in an int.
#include <memory>

namespace portable {
struct Kept {
    virtual ~Kept() = default;
};
inline void* const kNoHandle = reinterpret_cast<void*>(-1);  // what opening a file answers when it fails

void* Keep(std::unique_ptr<Kept> thing);
Kept* KeptBy(void* handle);  // null if nothing is
bool LetGo(void* handle);
// The thing if it is of this kind.
template <class Kind> Kind* KeptAs(void* handle) { return dynamic_cast<Kind*>(KeptBy(handle)); }
}  // namespace portable
