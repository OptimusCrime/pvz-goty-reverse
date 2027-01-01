// An unpacked file becomes a record: first the record as it lies in memory, then what hangs on its fields, one after another (re/file_formats.md).
#include "framework/library.h"
#include "game/definitions/definition_shared.h"

namespace pvzre {
namespace definitions {
bool Definition_LoadImage(void** picture, Text name);
bool Definition_LoadFont(void** font, Text name);

namespace {
void Take(Stream* stream, void* to, std::uint32_t size) {
    std::memcpy(to, *stream, size);
    *stream += size;
}
int TakeNumber(Stream* stream) {
    int number;
    Take(stream, &number, sizeof number);
    return number;
}
char* NewEmpty(int size) {
    char* const block = static_cast<char*>(Library_NewArray(size));
    std::memset(block, 0, size);
    return block;
}
// Pictures and fonts are there by name; without a name there is none. The loader frees the text it gets.
template <class Load> bool ReadNamed(Stream* stream, void** resource, const Load& load) {
    const int length = TakeNumber(stream);
    const char* const letters = *stream;
    *stream += length;
    *resource = nullptr;
    const int used = static_cast<int>(strnlen(letters, length));
    if (used == 0) return true;
    Text name;
    name.capacity = kLettersInside;
    name.size = 0;
    name.inside[0] = 0;
    String_AssignLetters(&name, letters, used);
    return load(resource, name);
}
}  // namespace

// A record as it lay in the original's memory becomes one of ours. Where it held addresses, what belongs there follows in the file.
void Compiled_TakeRecord(const char* picture, const RecordLayout& layout, char* record) {
#ifdef PVZRE_OWN_PLACES
    std::memset(record, 0, layout.room);
    EachField(layout, [&](const FieldLayout& field) {
        const char* const from = picture + field.offset;
        switch (field.type) {
            case FieldType::List: std::memcpy(&reinterpret_cast<RecordList*>(record + field.place)->count, from + sizeof(std::uint32_t), sizeof(int)); break;
            case FieldType::Text: case FieldType::Curve: case FieldType::Picture: case FieldType::Font: break;
            default: std::memcpy(record + field.place, from, sizeof(int));
        }
    });
#else
    std::memcpy(record, picture, layout.size);
#endif
}

// The file says how large its records are: another size is of another version.
bool Compiled_ReadList(Stream* stream, const RecordLayout* layout, RecordList* list) {
    if (TakeNumber(stream) != layout->size) return false;
    if (list->count == 0) return true;
    list->items = NewEmpty(list->count * layout->Room());
    for (int i = 0; i < list->count; ++i) {
        Compiled_TakeRecord(*stream, *layout, list->items + layout->Room() * i);
        *stream += layout->size;
    }
    for (int i = 0; i < list->count; ++i) if (!Compiled_ReadFields(stream, layout, list->items + layout->Room() * i)) return false;
    return true;
}
REPLACE(0x4485E0, 0, Compiled_ReadList, s0, s1, esi)

bool Compiled_ReadCurve(Stream* stream, FloatTrack* track) {
    track->count = TakeNumber(stream);
    if (track->count <= 0) return true;
    const int size = track->count * static_cast<int>(sizeof(FloatNode));
    track->nodes = reinterpret_cast<FloatNode*>(NewEmpty(size));
    Take(stream, track->nodes, size);
    return true;
}
REPLACE(0x448680, 0, Compiled_ReadCurve, s0, s1)

bool Compiled_ReadText(Stream* stream, const char** text) {
    const int length = TakeNumber(stream);
    if (length == 0) {
        *text = names::emptyText;
        return true;
    }
    char* const letters = NewEmpty(length + 1);
    *text = letters;
    Take(stream, letters, length);
    letters[length] = 0;
    return true;
}
REPLACE(0x4486E0, 0, Compiled_ReadText, s0, ebx)

bool Compiled_ReadPicture(Stream* stream, void** picture) { return ReadNamed(stream, picture, Definition_LoadImage); }
REPLACE(0x448740, 0, Compiled_ReadPicture, eax, s0)
bool Compiled_ReadFont(Stream* stream, void** font) { return ReadNamed(stream, font, Definition_LoadFont); }
REPLACE(0x4487E0, 0, Compiled_ReadFont, eax, s0)

// Numbers, choices and flags are complete already.
bool Compiled_ReadFields(Stream* stream, const RecordLayout* layout, char* record) {
    const auto read = [&](const FieldLayout& field) {
        char* const at = record + field.Place();
        switch (field.type) {
            case FieldType::Text: return Compiled_ReadText(stream, reinterpret_cast<const char**>(at));
            case FieldType::List: return Compiled_ReadList(stream, static_cast<const RecordLayout*>(field.more), reinterpret_cast<RecordList*>(at));
            case FieldType::Curve: return Compiled_ReadCurve(stream, reinterpret_cast<FloatTrack*>(at));
            case FieldType::Picture: return Compiled_ReadPicture(stream, reinterpret_cast<void**>(at));
            case FieldType::Font: return Compiled_ReadFont(stream, reinterpret_cast<void**>(at));
            default: return true;
        }
    };
    for (const FieldLayout* field = layout->fields; *field->name; ++field) if (!read(*field)) return false;
    return true;
}
REPLACE(0x448880, 0, Compiled_ReadFields, s0, s1, s2)
}  // namespace definitions
}  // namespace pvzre
