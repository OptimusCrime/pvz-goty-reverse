// Searching for files by a pattern: first in the archive, then on the disk (re/framework_base.md).
#include "framework/library.h"
#include "framework/misc/pack_shared.h"

namespace pvzre {
using namespace misc;
using windows::FoundFile, windows::Handle;
void PakInterface_NormalizePath(const char* path, char* room);
namespace {
constexpr std::uint32_t kFolder = 0x10;
void CopyLetters(char* to, const char* from) { while ((*to++ = *from++)) {} }
void FreeSearch(PackSearch* search) {
    String_Free(&search->pattern);
    String_Free(&search->last);
    Library_Delete(search);
}
void Fill(FoundFile* found, const PackEntry& entry) {
    found->kind = 0;
    CopyLetters(found->name, Letters(entry.name) + LastIndexOf(entry.name, '\\') + 1);
    found->size = entry.size;
    for (int i = 0; i < 2; ++i) found->created[i] = found->read[i] = found->written[i] = entry.time[i];
}
}  // namespace

// The next file of the archive that fits: the same letters up to the star, and behind it nothing, ".*" or the end of the name. A star also covers folders.
bool PakInterface_FindRecord(PackInterface* archives, PackSearch* search, FoundFile* found) {
    Node<PackEntry>* at = archives->files.First();
    if (Length(search->last) != 0) {
        at = archives->files.Find(search->last);
        if (!at) return false;
        at = at->Next();
    }
    for (; at != archives->files.end; at = at->Next()) {
        const char* name = Letters(at->key);
        const char* pattern = Letters(search->pattern);
        const int star = IndexOf(search->pattern, '*');
        if (star == kNotFound) continue;
        int same = 0;
        while (same < star && name[same] == pattern[same]) ++same;
        if (same < star) continue;
        const char* rest = pattern + star + 1;
        const char* end = name + Length(name) - (Length(search->pattern) - star) + 1;
        if (*rest && !Same(rest, ".*") && !Same(rest, end)) continue;
        Fill(found, at->value);
        for (const char* letter = end; *letter; ++letter)
            if (*letter == '\\') { found->kind |= kFolder; break; }
        String_AssignC(&search->last, name);
        return true;
    }
    return false;
}
REPLACE(0x640B30, 8, PakInterface_FindRecord, ecx, s0, s1)

PackSearch* PakInterface_FindFirstFile(PackInterface* archives, const char* pattern, FoundFile* found) {
    auto* search = static_cast<PackSearch*>(Library_New(sizeof(PackSearch)));
    String_ConstructEmpty(&search->last);
    String_ConstructEmpty(&search->pattern);
    char path[260];
    PakInterface_NormalizePath(pattern, path);
    String_AssignC(&search->pattern, path);
    search->handle = windows::kNoFile;
    if (PakInterface_FindRecord(archives, search, found)) return search;
    search->handle = windows::Call<Handle>(windows::kFindFirst, Letters(search->pattern), found);
    if (search->handle != windows::kNoFile) return search;
    FreeSearch(search);
    return reinterpret_cast<PackSearch*>(windows::kNoFile);
}
REPLACE(0x640F00, 8, PakInterface_FindFirstFile, ecx, s0, s1)

int PakInterface_FindNextFile(PackInterface* archives, PackSearch* search, FoundFile* found) {
    if (search->handle != windows::kNoFile) return windows::Call<int>(windows::kFindNext, search->handle, found);
    if (PakInterface_FindRecord(archives, search, found)) return true;
    search->handle = windows::Call<Handle>(windows::kFindFirst, Letters(search->pattern), found);
    return search->handle != windows::kNoFile;
}
REPLACE(0x641080, 8, PakInterface_FindNextFile, ecx, s0, s1)

int PakInterface_FindClose(PackInterface*, PackSearch* search) {
    if (search->handle != windows::kNoFile) windows::Call<int>(windows::kFindClose, search->handle);
    if (search) FreeSearch(search);
    return 1;
}
REPLACE(0x641100, 4, PakInterface_FindClose, ecx, s0)
}  // namespace pvzre
