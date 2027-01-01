// The tables of fields of the definitions, read from the player's copy and made to fit our records. There an address has 4 bytes, here as many as the computer wants,
// so every field gets a place of its own in our record: the same order, each as wide as it is here (docs/own_program.md, step 7).
#include <algorithm>
#include <deque>
#include <map>
#include <stdexcept>
#include <vector>

#include "game/definitions/definition_shared.h"
#include "game/effects/particle_shared.h"
#include "game/effects/trail_record.h"

#ifdef PVZRE_OWN_PLACES
namespace pvzre::definitions {
namespace {
struct LayoutInFile { std::uint32_t fields; int size; std::uint32_t construct; };
struct FieldInFile { std::uint32_t name; int offset; FieldType type; std::uint32_t more; };
struct NameInFile { int number; std::uint32_t name; };

// Which layout of the original describes which of our records.
struct Known { std::uint32_t place; int room; };
constexpr Known kKnown[] = {
    {0x725964, sizeof(SystemKind)}, {0x725938, sizeof(EmitterKind)}, {0x7254D4, sizeof(FieldRow)}, {0x723A24, sizeof(TrailKind)},
    {0x72687C, sizeof(AnimationData)}, {0x726840, sizeof(TrackData)}, {0x725984, sizeof(AnimationFrame)},
};

std::deque<std::vector<FieldLayout>> g_fields;
std::deque<std::vector<NamedNumber>> g_names;
std::map<std::uint32_t, RecordLayout> g_layouts;

template <class Row> const Row* InFile(std::uint32_t place) { return reinterpret_cast<const Row*>(GameText(place)); }

const NamedNumber* NamesAt(std::uint32_t place) {
    std::vector<NamedNumber>& names = g_names.emplace_back();
    for (const auto* row = InFile<NameInFile>(place); row->name; ++row) names.push_back({row->number, GameText(row->name)});
    names.push_back({0, nullptr});
    return names.data();
}

// How much room a field takes, and where it may begin.
struct Extent { int size, step; };
Extent ExtentOf(FieldType type) {
    switch (type) {
        case FieldType::Text: case FieldType::Picture: case FieldType::Font: return {sizeof(void*), alignof(void*)};
        case FieldType::List: return {sizeof(void*) + sizeof(int), alignof(void*)};  // an address and a number, each a field of the record for itself
        case FieldType::Curve: return {sizeof(FloatTrack), alignof(FloatTrack)};
        default: return {sizeof(int), alignof(int)};
    }
}
void FindPlaces(std::vector<FieldLayout>& fields, int room) {
    std::vector<FieldLayout*> inOrder;
    for (FieldLayout& field : fields) inOrder.push_back(&field);
    std::ranges::sort(inOrder, {}, &FieldLayout::offset);
    int next = 0;
    for (FieldLayout* const field : inOrder) {
        const auto [size, step] = ExtentOf(field->type);
        field->place = (next + step - 1) / step * step;
        next = field->place + size;
    }
    if (next > room) throw std::logic_error("a definition does not fit our record");
}

const RecordLayout* LayoutAt(std::uint32_t place) {
    if (const auto known = g_layouts.find(place); known != g_layouts.end()) return &known->second;
    const auto record = std::ranges::find(kKnown, place, &Known::place);
    if (record == std::end(kKnown)) throw std::logic_error("a definition of a kind that is not known");
    const LayoutInFile& layout = *InFile<LayoutInFile>(place);
    std::vector<FieldLayout> fields;
    const auto* row = InFile<FieldInFile>(layout.fields);
    for (; *GameText(row->name); ++row) {
        const void* more = nullptr;
        if (row->type == FieldType::List) more = LayoutAt(row->more);
        else if (row->type == FieldType::Choice || row->type == FieldType::Flags) more = NamesAt(row->more);
        fields.push_back({GameText(row->name), row->offset, row->type, more, 0});
    }
    FindPlaces(fields, record->room);
    fields.push_back({GameText(row->name), 0, FieldType::Whole, nullptr, 0});  // the end: an empty name
    g_fields.push_back(std::move(fields));
    return &g_layouts.emplace(place, RecordLayout{g_fields.back().data(), layout.size, record->room}).first->second;
}
}  // namespace

// Our records must have their fields in that order without holes, or the places found here would be others than the compiler's.
static_assert(offsetof(EmitterKind, duration) == ((9 * 4 + 3 * (sizeof(void*) - 4)) + alignof(void*) - 1) / alignof(void*) * alignof(void*));
static_assert(offsetof(EmitterKind, particleColour) == offsetof(EmitterKind, duration) + 22 * sizeof(FloatTrack) + 2 * sizeof(FloatTrack));
static_assert(offsetof(AnimationData, rate) == sizeof(void*) + sizeof(int) && offsetof(AnimationFrame, text) == 32 + 2 * sizeof(void*));

void ReadLayouts() {
    g_layouts.clear();
    g_fields.clear();
    g_names.clear();
    for (const std::uint32_t place : {0x723A24, 0x725964, 0x72687C}) GameVariable<RecordLayout>(place) = *LayoutAt(place);
}
}  // namespace pvzre::definitions
#endif
