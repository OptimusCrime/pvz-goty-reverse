// The archive: adding one, reading files out of it (re/framework_base.md).
#include "framework/tables/file_tables.h"
#include "framework/containers/container_functions.h"
#include "game_data.h"
#include "framework/library.h"
#include "framework/misc/pack_shared.h"
#include "framework/tables/our_file_tables.h"

namespace pvzre {
using namespace misc;
using windows::Handle;
void PakInterface_NormalizePath(const char* path, char* room);
namespace {
constexpr std::uint32_t kArchiveMark = 0xBAC04AC0, kNewestVersion = 0;
constexpr std::uint8_t kLastEntry = 0x80;
constexpr int kLongestPath = 256;
struct EntryPlace { misc::Map<PackEntry>* map; Node<PackEntry>* node; bool added; };
struct ArchivePlace { void* list; ArchiveNode* node; };
inline void Archives_Construct(void* list) { return Same<void>(containers::PakList_Construct, list); }
inline void Archives_Destruct(void* list) { return Same<void>(containers::AddressList_Destruct, list); }
inline void Archives_Insert(void* list, void* owner, ArchiveNode* before, const Archive* archive) { pvzre::containers::PakList_Insert(reinterpret_cast<containers::PakList*>(list), containers::PlaceAt<containers::PakList::Place>(owner, before), reinterpret_cast<const containers::PakList::Value*>(archive)); }
inline void Entries_Construct(Map<PackEntry>* map, const void* order, const void* room) { return Same<void>(containers::PakMap_Construct, map, order, room); }
inline void Entries_Destruct(Map<PackEntry>* map) { return Same<void>(containers::PakMap_FreeAll, map); }
inline void Entries_Add(Map<PackEntry>* map, EntryPlace* result, const PackPair* pair) { return Same<void>(containers::PakMap_Add, map, result, pair); }
inline void Entry_Copy(PackEntry* entry, const PackEntry* from) { return Same<void>(containers::PakFile_Copy, entry, from); }

const std::uint8_t* BytesOf(const PackFile& file) { return file.entry->archive->bytes + file.entry->start + file.place; }

// The entry of this name, made if it is not there yet.
PackEntry* EntryNamed(PackInterface* archives, const Text* name) {
    PackPair pair;
    PackEntry empty{};
    String_ConstructEmpty(&empty.name);
    LocalText upper([&](Text* t) { String_ToUpper(t, name); });
    String_Copy(&pair.key, &upper);
    Entry_Copy(&pair.entry, &empty);
    EntryPlace place;
    Entries_Add(&archives->files, &place, &pair);
    String_Free(&pair.entry.name);
    String_Free(&pair.key);
    String_Free(&empty.name);
    return &place.node->value;
}
Archive* AddArchive(PackInterface* archives, Handle file, Handle mapping, const void* bytes) {
    const Archive none{};
    Archives_Insert(&archives->archivesOwner, &archives->archivesOwner, archives->archives, &none);
    Archive* made = &archives->archives->before->archive;
    *made = {file, mapping, static_cast<const std::uint8_t*>(bytes)};
    return made;
}
// The file mapped into memory, or if there is none a resource of the program.
Archive* OpenArchive(PackInterface* archives, const Text* path, int* size) {
    constexpr std::uint32_t kRead = 0x80000000, kShareRead = 1, kMustExist = 3, kReadOnlyPages = 2, kMapRead = 4;
    const Handle file = windows::Call<Handle>(windows::kOpenFile, Letters(*path), kRead, kShareRead, 0, kMustExist, 0, 0);
    if (file == windows::kNoFile) {
        const Handle program = windows::Call<Handle>(windows::kModule, 0);
        const Handle resource = windows::Call<Handle>(windows::kFindResource, program, Letters(*path), "PAK");
        if (!resource) return nullptr;
        *size = windows::Call<int>(windows::kSizeOfResource, program, resource);
        const Handle loaded = windows::Call<Handle>(windows::kLoadResource, program, resource);
        const void* bytes = loaded ? windows::Call<const void*>(windows::kLockResource, loaded) : nullptr;
        return bytes ? AddArchive(archives, nullptr, nullptr, bytes) : nullptr;
    }
    *size = windows::Call<int>(windows::kFileSize, file, 0);
    const Handle mapping = windows::Call<Handle>(windows::kCreateMapping, file, 0, kReadOnlyPages, 0, *size, 0);
    if (!mapping) {
        windows::Call<int>(windows::kCloseHandle, file);
        return nullptr;
    }
    const void* bytes = windows::Call<const void*>(windows::kMapView, mapping, kMapRead, 0, 0, *size);
    if (!bytes) {
        windows::Call<int>(windows::kCloseHandle, mapping);
        windows::Call<int>(windows::kCloseHandle, file);
        return nullptr;
    }
    return AddArchive(archives, file, mapping, bytes);
}
template <class T> int ReadInto(PackInterface* archives, PackFile* file, T& value, int size = sizeof(T), int count = 1) {
    return CallVirtual(archives, &ArchiveTable::Read, &value, size, count, file);
}
}  // namespace

PackInterface* PakInterface_PublishShared() { return SharedInterface(GameVariable<Handle>(0x731DAC), GameVariable<PackInterface**>(0x731FB0)); }
REPLACE(0x63F870, 0, PakInterface_PublishShared, eax)

PackInterface* PakInterface_Construct(PackInterface* archives) {
    archives->table = kArchiveTable;
    Archives_Construct(&archives->archivesOwner);
    char order[4], room[4];
    Entries_Construct(&archives->files, order, room);
    if (!PakInterface_PublishShared()) *GameVariable<PackInterface**>(0x731FB0) = archives;
    return archives;
}
REPLACE(0x63F900, 0, PakInterface_Construct, ecx)
void PakInterface_Destruct(PackInterface* archives) {
    archives->table = kArchiveTable;
    Entries_Destruct(&archives->files);
    Library_Delete(archives->files.owner);
    Archives_Destruct(&archives->archivesOwner);
}
REPLACE_VOID(0x63F9A0, 0, PakInterface_Destruct, ecx)

// Of two archives the later one wins for a name in both. The archive is a file in itself, too.
bool PakInterface_AddPakFile(PackInterface* archives, const Text* path) {
    int size = 0;
    if (!OpenArchive(archives, path, &size)) return false;
    Archive* const archive = &archives->archives->before->archive;
    PackEntry* const itself = EntryNamed(archives, path);
    itself->archive = archive;
    String_AssignString(&itself->name, path);
    itself->start = 0;
    itself->size = size;
    PackFile* const file = CallVirtual(archives, &ArchiveTable::Open, Letters(*path), "rb");
    if (!file) return false;
    const auto close = [&] { CallVirtual(archives, &ArchiveTable::Close, file); };
    std::uint32_t mark = 0, version = 0;
    ReadInto(archives, file, mark);
    if (mark != kArchiveMark) { close(); return false; }
    ReadInto(archives, file, version);
    if (version > kNewestVersion) { close(); return false; }
    for (int start = 0;;) {
        std::uint8_t flags = 0;
        const int read = ReadInto(archives, file, flags);
        if (flags & kLastEntry || read == 0) break;
        std::uint8_t length = 0;
        char name[kLongestPath];
        ReadInto(archives, file, length);
        CallVirtual(archives, &ArchiveTable::Read, name, 1, static_cast<int>(length), file);
        name[length] = 0;
        int bytes = 0;
        std::uint32_t time[2];
        ReadInto(archives, file, bytes);
        ReadInto(archives, file, time);
        PackEntry* entry;
        {
            LocalText key(name);
            entry = EntryNamed(archives, &key);
        }
        entry->archive = archive;
        String_AssignC(&entry->name, name);
        entry->start = start;
        entry->size = bytes;
        entry->time[0] = time[0];
        entry->time[1] = time[1];
        start += bytes;
    }
    const int header = CallVirtual(archives, &ArchiveTable::Tell, file);
    for (auto* at = archives->files.First(); at != archives->files.end; at = at->Next())
        if (at->value.archive == archive) at->value.start += header;
    close();
    return true;
}
REPLACE(0x63FA40, 4, PakInterface_AddPakFile, ecx, s0)

// Names as the archive has them: capitals, backslashes, the program's own folder cut off.
void PakInterface_NormalizePath(const char* path, char* room) {
    if (path[0] && path[1] == ':') {
        char here[kLongestPath + 4];
        Library_CurrentFolder(here, kLongestPath);
        int length = Length(here);
        here[length++] = '\\';
        here[length] = 0;
        if (Library_CompareStartNoCase(here, path, length) == 0) path += length;
    }
    bool afterSlash = false;
    for (char* to = room;;) {
        const char letter = *path++;
        if (IsSlash(letter)) {
            if (!afterSlash) *to++ = '\\';
            afterSlash = true;
        } else if (letter == '.' && afterSlash && *path == '.') {  // one folder back; the first letter of the first one stays
            --to;
            while (to > room + 1 && to[-1] != '\\') --to;
            ++path;
        } else {
            *to++ = static_cast<char>(Library_ToUpper(static_cast<unsigned char>(letter)));
            if (!letter) break;
            afterSlash = false;
        }
    }
}
REPLACE_VOID(0x640340, 0, PakInterface_NormalizePath, s0, s1)

PackFile* PakInterface_Open(PackInterface* archives, const char* path, const char* mode) {
    if (Library_CompareNoCase(mode, "r") == 0 || Library_CompareNoCase(mode, "rb") == 0 || Library_CompareNoCase(mode, "rt") == 0) {
        char name[kLongestPath + 4];
        PakInterface_NormalizePath(path, name);
        const Node<PackEntry>* found;
        {
            LocalText key(name);
            found = archives->files.Find(key);
        }
        if (found) return new (Library_New(sizeof(PackFile))) PackFile{const_cast<PackEntry*>(&found->value), 0, nullptr};
    }
    return NewDiskFile(path, mode);
}
REPLACE(0x6404E0, 8, PakInterface_Open, ecx, s0, s1)
int PakInterface_Close(PackInterface*, PackFile* file) {
    if (!file->entry) Library_CloseFile(file->disk);
    Library_Delete(file);
    return 0;
}
REPLACE(0x6406E0, 4, PakInterface_Close, ecx, s0)

// Kept inside the file. From the end the distance counts backwards, unlike the library's function.
int PakInterface_Seek(PackInterface*, PackFile* file, int distance, int origin) {
    if (!file->entry) return Library_SeekFile(file->disk, distance, origin);
    const int size = file->entry->size;
    if (origin == kFromStart) file->place = distance;
    else if (origin == kFromEnd) file->place = size - distance;
    else if (origin == kFromHere) file->place += distance;
    if (file->place > size) file->place = size;
    if (file->place < 0) file->place = 0;
    return 0;
}
REPLACE(0x640720, 12, PakInterface_Seek, ecx, s0, s1, s2)
int PakInterface_Tell(PackInterface*, PackFile* file) { return file->entry ? file->place : Library_TellFile(file->disk); }
REPLACE(0x640810, 4, PakInterface_Tell, ecx, s0)

// The number of whole elements read; the place moves by all bytes.
int PakInterface_Read(PackInterface*, void* room, int size, int count, PackFile* file) {
    if (!file->entry) return Library_ReadFile(room, size, count, file->disk);
    const int left = file->entry->size - file->place, bytes = size * count < left ? size * count : left;
    const std::uint8_t* from = BytesOf(*file);
    auto* to = static_cast<std::uint8_t*>(room);
    for (int i = 0; i < bytes; ++i) to[i] = from[i] ^ kSecret;
    file->place += bytes;
    return bytes / size;
}
REPLACE(0x640840, 16, PakInterface_Read, ecx, s0, s1, s2, s3)

int PakInterface_ReadChar(PackInterface*, PackFile* file) {
    if (!file->entry) return Library_ReadLetter(file->disk);
    while (file->place < file->entry->size) {
        const auto letter = static_cast<signed char>(*BytesOf(*file) ^ kSecret);
        ++file->place;
        if (letter != '\r') return static_cast<unsigned char>(letter);
    }
    return -1;
}
REPLACE(0x640930, 4, PakInterface_ReadChar, ecx, s0)
int PakInterface_UnreadChar(PackInterface*, int letter, PackFile* file) {
    if (!file->entry) return Library_UnreadLetter(letter, file->disk);
    file->place = file->place > 1 ? file->place - 1 : 0;
    return letter;
}
REPLACE(0x6409B0, 8, PakInterface_UnreadChar, ecx, s0, s1)

// Up to and with the end of the line. Slip of the original: with the closing 0 it writes one byte more than there is room for.
char* PakInterface_ReadLine(PackInterface*, char* room, int letters, PackFile* file) {
    if (!file->entry) return Library_ReadLine(room, letters, file->disk);
    int read = 0;
    while (read < letters) {
        if (file->place >= file->entry->size) {
            if (read == 0) return nullptr;
            break;
        }
        const auto letter = static_cast<char>(*BytesOf(*file) ^ kSecret);
        ++file->place;
        if (letter != '\r') room[read++] = letter;
        if (letter == '\n') break;
    }
    room[read] = 0;
    return room;
}
REPLACE(0x640A10, 12, PakInterface_ReadLine, ecx, s0, s1, s2)
int PakInterface_AtEnd(PackInterface*, PackFile* file) { return file->entry ? file->place >= file->entry->size : Library_FileAtEnd(file->disk); }
REPLACE(0x640AF0, 4, PakInterface_AtEnd, ecx, s0)

// What a reader without archives answers.
PackFile* PakInterface_DefaultOpen(PackInterface*, const char*, const char*) { return nullptr; }
REPLACE(0x63F850, 8, PakInterface_DefaultOpen, ecx, s0, s1)
char* PakInterface_DefaultReadLine(PackInterface*, char* room, int, PackFile*) { return room; }
REPLACE(0x63F860, 12, PakInterface_DefaultReadLine, ecx, s0, s1, s2)
void PakInterface_FreeStringA(PackEntry* entry) { String_Free(&entry->name); }
REPLACE_VOID(0x640300, 0, PakInterface_FreeStringA, ecx)
void PakInterface_FreeStringB(PackPair* pair) { String_Free(&pair->entry.name); String_Free(&pair->key); }
REPLACE_VOID(0x640320, 0, PakInterface_FreeStringB, ecx)
}  // namespace pvzre
