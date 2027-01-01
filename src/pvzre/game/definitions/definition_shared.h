#pragma once
// Definitions: particle systems, trails and animations as the game's files describe them. A table of fields for each kind of record says what lies where
// and drives reading, checking and freeing (re/file_formats.md, "Definition tables").
#include <cstring>
#include <initializer_list>

#include "framework/graphics/picture_record.h"
#include "framework/texts.h"
#include "game_data.h"
#include "framework/library.h"
#include "game/effects/animation_shared.h"

namespace pvzre {
void App_ErrorBox(const char* words, const char* heading);
namespace definitions {
enum class FieldType : int { Whole = 1, Fraction = 2, Text = 3, Choice = 4, List = 6, Curve = 7, Flags = 8, Picture = 9, Font = 10 };
struct FieldLayout {  // a table ends with an empty name
    const char* name;
    int offset;
    FieldType type;
    const void* more;  // List: the layout of its records; Choice and Flags: the names
#ifdef PVZRE_OWN_PLACES
    int place;  // in our record, where addresses may be wider than in the file (definition_layouts.cpp)
    int Place() const { return place; }
#else
    int Place() const { return offset; }
#endif
};
// offset and size are those of the files, whose records are pictures of the original's memory.
struct RecordLayout {
    const FieldLayout* fields;
    int size;
#ifdef PVZRE_OWN_PLACES
    int room;  // of one record in our memory
    int Room() const { return room; }
#else
    void* (*construct)(void*);
    int Room() const { return size; }
#endif
};
struct NamedNumber { int number; const char* name; };  // the last one has no name
struct RecordList { char* items; int count; };
// How a picture is given to the graphics card.
using PictureUse = MemoryPicture;
enum PictureUseFlag { kDrawnRepeated = 0x1, kNamedByDefinition = 0x1000 };
struct DefinitionFile { int kind; const char* name; };
struct AnimationFile { int kind; const char* name; int flags; };
struct PictureFolder { const char* start; const char* folder; };  // where pictures lie whose names begin like that
using Stream = const char*;  // how far an unpacked file has been read


inline const RecordLayout& g_particleLayout = GameVariable<const RecordLayout>(0x725964);
inline const RecordLayout& g_trailLayout = GameVariable<const RecordLayout>(0x723A24);
inline App& TheApp() { return *g_newRecordsApp; }

constexpr std::uint32_t kLettersInside = 15;  // longer texts lie elsewhere
inline void FreeLetters(const Text& text) { if (text.capacity > kLettersInside) Library_Delete(text.elsewhere); }
struct OwnText : Text {
    OwnText() { capacity = kLettersInside; size = 0; inside[0] = 0; }
    explicit OwnText(const char* letters) : OwnText() { Assign(letters, static_cast<int>(std::strlen(letters))); }
    ~OwnText() { FreeLetters(*this); }
    OwnText(const OwnText&) = delete;
    OwnText& operator=(const OwnText&) = delete;
    void Assign(const char* letters, int length) { String_AssignLetters(this, letters, length); }
};

// Every field of a layout, in order.
template <class F> void EachField(const RecordLayout& layout, const F& act) { for (const FieldLayout* field = layout.fields; *field->name; ++field) act(*field); }

bool Definition_Load(const Text* name, const RecordLayout* layout, void* record);
void Definition_DefaultCurve(FloatTrack* track, float value);
void Compiled_TakeRecord(const char* picture, const RecordLayout& layout, char* record);
bool Compiled_ReadFields(Stream* stream, const RecordLayout* layout, char* record);
bool Compiled_ReadFile(const Text* path, const RecordLayout* layout, char* record);
}  // namespace definitions
}  // namespace pvzre
