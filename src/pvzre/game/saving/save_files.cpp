// Readers and writers of the players' files: from memory, as the game uses them, or from an open file (re/user_file.md).
#include "framework/containers/container_functions.h"
#include "framework/texts.h"
#include "game_data.h"
#include "framework/library.h"
#include "game/saving/save_players.h"
#include "game/tables/our_app_tables.h"

namespace pvzre {
inline void FileMap_ConstructFirst(FileMap* map) { return Same<void>(containers::GameNumberMap_ConstructAgain, map); }
inline void FileMap_ConstructSecond(FileMap* map) { return Same<void>(containers::GameIntMap_Construct, map); }
inline void NumberList_Construct(NumberList* list) { return Same<void>(containers::AddressVector_ConstructEmpty, list); }
inline void IntMap_Free(FileMap* map) { return Same<void>(containers::GameNumberMap_FreeAll, map); }
inline void FileMap_EraseSubtree(void* node) { containers::GameNumberMap_FreeBelow(static_cast<containers::NumberMap::Node*>(node)); }
inline std::intptr_t* FileMap_FirstValue(FileMap* map, const std::intptr_t* number) { return Same<std::intptr_t*>(containers::GameNumberMap_FindOrAdd, map, number); }
inline std::intptr_t* FileMap_SecondValue(FileMap* map, const std::intptr_t* number) { return Same<std::intptr_t*>(containers::GameIntMap_FindOrAdd, map, number); }

using ReadError = LibraryError;  // what a reader throws when there is nothing more
inline constexpr GamePlace<void> g_readErrorTable{0x6EE4F8};

ReadError* ReadError_Copy(ReadError* error, const ReadError* from) {
    Library_ErrorCopy(error, from);
    error->table = g_readErrorTable;
    return error;
}
REPLACE(0x445FE0, 4, ReadError_Copy, ecx, s0)

ReadError* ReadError_Delete(ReadError* error, int way) {
    Library_ErrorDestruct(error);
    if (way & 1) Library_Delete(error);
    return error;
}
REPLACE(0x445F10, 4, ReadError_Delete, ecx, s0)

void ReadError_Destruct(ReadError* error) { Library_ErrorDestruct(error); }
REPLACE_VOID(0x445F30, 0, ReadError_Destruct, ecx)

namespace {
[[noreturn]] void ThrowReadError() {
    const auto kKind = GameAddress(0x70C4D4);  // how the program's library knows it
    ReadError error;
    Library_ErrorConstruct(&error);
    error.table = g_readErrorTable;
    Library_Throw(&error, kKind);
    for (;;) {}
}
}  // namespace

// More bytes than there are: thrown, and caught by who asked for the file.
void DataReader_Read(DataReader* reader, void* to, int count) {
    if (reader->at) {
        reader->read += count;
        if (reader->read > reader->size) ThrowReadError();
        std::memcpy(to, reader->at, count);
        reader->at += count;
    } else if (!reader->file || Library_ReadFile(to, 1, count, reader->file) != count) {
        ThrowReadError();
    }
}
REPLACE_VOID(0x446000, 0, DataReader_Read, eax, edx, edi)

void DataReader_ReadString(DataReader* reader, Text* text) {
    std::uint16_t length;
    DataReader_Read(reader, &length, sizeof(length));
    if (length <= text->size) String_Erase(text, length, -1);
    else String_AppendRepeated(text, length - text->size, 0);
    DataReader_Read(reader, const_cast<char*>(Letters(text)), length);
}
REPLACE_VOID(0x4460B0, 0, DataReader_ReadString, ebx, esi)

void DataReader_Destruct(DataReader* reader) {
    reader->table = kDataReaderTable;
    if (reader->file) Library_CloseFile(reader->file);
    if (reader->ownsMemory) Library_DeleteArray(reader->at);
    reader->file = nullptr;
    reader->at = nullptr;
    reader->size = reader->read = 0;
    reader->ownsMemory = false;
}
REPLACE_VOID(0x445FA0, 0, DataReader_Destruct, ecx)

DataReader* DataReader_Delete(DataReader* reader, int way) {
    DataReader_Destruct(reader);
    if (way & 1) Library_Delete(reader);
    return reader;
}
REPLACE(0x445F40, 4, DataReader_Delete, ecx, s0)

void DataWriter_Grow(DataWriter* writer, std::uint32_t size) {
    if (writer->room >= size) return;
    do writer->room *= 2;
    while (writer->room < size);
    char* const larger = static_cast<char*>(Library_NewArray(writer->room));
    std::memcpy(larger, writer->memory, writer->size);
    Library_Delete(writer->memory);
    writer->memory = larger;
}
REPLACE_VOID(0x447D00, 0, DataWriter_Grow, esi, ecx)

void DataWriter_WriteBytes(DataWriter* writer, const void* bytes, int count) {
    if (writer->memory) {
        DataWriter_Grow(writer, writer->size + count);
        std::memcpy(writer->memory + writer->size, bytes, count);
        writer->size += count;
    } else if (writer->file) {
        Library_WriteFile(bytes, 1, count, writer->file);
    }
}

void DataWriter_WriteNumber(DataWriter* writer, int number) { DataWriter_WriteBytes(writer, &number, sizeof(number)); }
REPLACE_VOID(0x447D40, 4, DataWriter_WriteNumber, eax, s0)

void DataWriter_WriteShort(DataWriter* writer, int number) { DataWriter_WriteBytes(writer, &number, 2); }
REPLACE_VOID(0x447D90, 4, DataWriter_WriteShort, eax, s0)

void DataWriter_WriteString(DataWriter* writer, const Text* text) {
    DataWriter_WriteShort(writer, text->size);
    DataWriter_WriteBytes(writer, Letters(text), static_cast<std::uint16_t>(text->size));
}
REPLACE_VOID(0x447DE0, 0, DataWriter_WriteString, ecx, eax)

void FileWriter_Destruct(DataWriter* writer) {
    writer->table = kDataWriterTable;
    if (writer->file) Library_CloseFile(writer->file);
    writer->file = nullptr;
    Library_DeleteArray(writer->memory);
    writer->memory = nullptr;
    writer->size = writer->room = 0;
}
REPLACE_VOID(0x447CC0, 0, FileWriter_Destruct, ecx)

DataWriter* FileWriter_Delete(DataWriter* writer, int way) {
    FileWriter_Destruct(writer);
    if (way & 1) Library_Delete(writer);
    return writer;
}
REPLACE(0x447C70, 4, FileWriter_Delete, ecx, s0)

// Both maps and the list are emptied; 0 stands for 0 in both.
void SavedFileMaps_Reset(PlayerFile* file) {
    struct Node { Node* left; Node* parent; Node* right; };
    for (FileMap* map : {&file->numbers, &file->records}) {
        Node* const head = static_cast<Node*>(map->head);
        FileMap_EraseSubtree(head->parent);
        head->parent = head->left = head->right = head;
        map->size = 0;
    }
    file->list.last = file->list.first;
    file->nextRecord = 1;
    const std::intptr_t none = 0;
    *FileMap_FirstValue(&file->records, &none) = 0;
    *FileMap_SecondValue(&file->numbers, &none) = 0;
}
REPLACE_VOID(0x446490, 4, SavedFileMaps_Reset, s0)

namespace {
PlayerFile* ConstructFile(PlayerFile* file, DataReader* reader, DataWriter* writer) {
    file->table = kPlayerFileTable;
    FileMap_ConstructFirst(&file->records);
    FileMap_ConstructSecond(&file->numbers);
    NumberList_Construct(&file->list);
    file->reader = nullptr;
    file->writer = nullptr;
    SavedFileMaps_Reset(file);
    file->reader = reader;
    file->writer = writer;
    return file;
}
}  // namespace

PlayerFile* DataWriter_ConstructRead(PlayerFile* file, DataReader* reader) { return ConstructFile(file, reader, nullptr); }
REPLACE(0x4462F0, 8, DataWriter_ConstructRead, s0, s1)

PlayerFile* DataWriter_ConstructWrite(PlayerFile* file, DataWriter* writer) { return ConstructFile(file, nullptr, writer); }
REPLACE(0x446370, 8, DataWriter_ConstructWrite, s0, s1)

void DataWriter_Destruct(PlayerFile* file) {
    file->table = kPlayerFileTable;
    if (file->list.first) Library_Delete(file->list.first);
    file->list.first = file->list.last = file->list.end = nullptr;
    Library_Delete(file->list.own);
    for (FileMap* map : {&file->numbers, &file->records}) {
        IntMap_Free(map);
        Library_Delete(map->own);
    }
}
REPLACE_VOID(0x4463F0, 0, DataWriter_Destruct, ecx)

PlayerFile* DataWriter_Delete(PlayerFile* file, int way) {
    DataWriter_Destruct(file);
    if (way & 1) Library_Delete(file);
    return file;
}
REPLACE(0x446280, 4, DataWriter_Delete, ecx, s0)
}  // namespace pvzre
