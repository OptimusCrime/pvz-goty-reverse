// What the original's variables and tables hold before anything runs, read field by field from the player's copy (docs/own_program.md, step 7). In the file an address has 4 bytes.
#include "game/tables/first_values.h"
#include <cstring>
#include "game/definitions/definition_shared.h"
#include "game/screens/face_part.h"
#include "game/tables.h"

#ifdef PVZRE_OWN_PLACES
namespace pvzre {
namespace {
// Goes through the words of one table in the file.
class FileWords {
public:
    explicit FileWords(std::uintptr_t place) : at_(GameText(place)) {}
    template <class Number> void Next(Number& number) {
        static_assert(sizeof number == sizeof(std::uint32_t) && !std::is_pointer_v<Number>);
        std::memcpy(&number, at_, sizeof number);
        at_ += sizeof number;
    }
    void Next(const char*& text) { const std::uint32_t place = Place(); text = place ? GameText(place) : nullptr; }
    template <class Value> void NextVariable(Value*& variable) { const std::uint32_t place = Place(); variable = place ? static_cast<Value*>(GameAddress(place)) : nullptr; }
    template <class Value> void NextInFile(Value*& thing) { const std::uint32_t place = Place(); thing = reinterpret_cast<Value*>(static_cast<std::uintptr_t>(place)); }  // stays in the copied data
private:
    std::uint32_t Place() { std::uint32_t place; Next(place); return place; }
    const char* at_;
};
template <class... Fields> void All(FileWords& from, Fields&... fields) { (from.Next(fields), ...); }

void Read(FileWords& from, ZombieRow& row) { All(from, row.type, row.animation, row.points, row.firstLevel, row.firstWave, row.weight, row.name); }
void Read(FileWords& from, PlantRow& row) {
    from.Next(row.type);
    from.NextVariable(row.picture);
    All(from, row.animation, row.packet, row.cost, row.recharge, row.shoots, row.interval, row.name);
}
void Read(FileWords& from, ModeRow& row) { All(from, row.mode, row.picture, row.page, row.row, row.column, row.name); }
void Read(FileWords& from, AchievementText& text) { All(from, text.name, text.description, text.serviceName); }
void Read(FileWords& from, definitions::DefinitionFile& file) { All(from, file.kind, file.name); }
void Read(FileWords& from, definitions::AnimationFile& file) { All(from, file.kind, file.name, file.flags); }
void Read(FileWords& from, definitions::PictureFolder& folder) { All(from, folder.start, folder.folder); }
void Read(FileWords& from, FacePart& part) {
    from.NextVariable(part.picture);
    from.NextVariable(part.coloured);
    All(from, part.x, part.y, part.colouredX, part.colouredY, part.colourKind, part.placing, part.track, part.order);
}
void Read(FileWords& from, definitions::RecordLayout& layout) {  // its fields are read where they lie
    from.NextInFile(layout.fields);
    from.Next(layout.size);
    std::uint32_t construct;
    from.Next(construct);
    layout.construct = reinterpret_cast<void* (*)(void*)>(static_cast<std::uintptr_t>(construct));
}
void Read(FileWords& from, void**& variable) { from.NextVariable(variable); }
void Read(FileWords& from, const char*& text) { from.Next(text); }

template <class Row> void ReadRows(std::uintptr_t place, int count = 1) {
    FileWords from(place);
    Row* const rows = &GameVariable<Row>(place);
    for (int i = 0; i < count; ++i) Read(from, rows[i]);
}

// Tables of numbers alone, in which nothing grows.
struct Numbers { std::uint32_t place, size; };
constexpr Numbers kNumbers[] = {
    {0x722446, 1}, {0x722447, 1}, {0x722B65, 1}, {0x722B6E, 1}, {0x72D823, 1}, {0x72DA98, 1}, {0x72DA99, 1},  // switches that are on
    {0x7230DC, 4},                         // the colour of letters without one
    {0x7231D8, 87 * 16},                   // names of keys
    {0x723A78, 7 * sizeof(ColourRGB)},     // colours of the framework's dialogs
    {0x725120, 32 * sizeof(PotPlace)}, {0x725320, 8 * sizeof(PotPlace)}, {0x7253A0, 8 * sizeof(PotPlace)},
    {0x726888, 14 * sizeof(ShotRow)},
    {0x72693C, 5 * sizeof(ColourRGB)}, {0x7270F0, 7 * sizeof(ColourRGB)}, {0x727148, 6 * sizeof(ColourRGB)}, {0x7291D0, 6 * sizeof(ColourRGB)},  // colours of lists, dialogs, fields and buttons
    {0x727198, 104 * sizeof(SoundKind)},   // its sounds are places of variables
    {0x7292A8, 268 * 16},                  // the song at the end
    {0x72AA30, sizeof(LawnPicture)}, {0x72AB08, sizeof(LawnPicture)}, {0x72ABE0, sizeof(LawnPicture)},
    {0x72ACB8, 50 * sizeof(int)},          // waves of the levels
    {0x72AD80, 34 * sizeof(AllowedRow)},
    {0x72C970, sizeof(Rect)},
    {0x72CAB8, 4}, {0x72CABC, 4}, {0x72CAC0, 4}, {0x72CAC4, 4}, {0x72CAC8, 4},  // times of introductions
    {0x72CF90, sizeof(double)},
};
}  // namespace

void ReadFirstValues() {
    for (const Numbers& numbers : kNumbers) std::memcpy(GameAddress(numbers.place), GameText(numbers.place), numbers.size);
    ReadRows<ZombieRow>(0x723B18, 34);
    ReadRows<PlantRow>(0x726978, 53);
    ReadRows<ModeRow>(0x72A370, 72);
    ReadRows<AchievementText>(0x7290D0, 21);
    ReadRows<definitions::DefinitionFile>(0x7286B8, 106);
    ReadRows<definitions::DefinitionFile>(0x7290C8, 1);
    ReadRows<definitions::AnimationFile>(0x728A08, 144);
    ReadRows<definitions::PictureFolder>(0x729218, 4);
    for (const std::uint32_t layout : {0x723A24, 0x725964, 0x72687C}) ReadRows<definitions::RecordLayout>(layout);
    ReadRows<void**>(0x725990, 0x36F);  // the pictures in the order of their numbers
    ReadRows<const char*>(0x7230D0);    // the number of the build
    constexpr struct { std::uint32_t place; int count; } kFaceParts[] = {{0x723F00, 16}, {0x724180, 24}, {0x724540, 14}, {0x724770, 16}, {0x7249F0, 12}, {0x724BD0, 15}, {0x724E28, 14}, {0x725058, 5}};
    for (const auto& parts : kFaceParts) ReadRows<FacePart>(parts.place, parts.count);
    GameVariable<void*>(0x722CBC) = GameAddress(0x7E3A18);  // the archive
}
}  // namespace pvzre
#endif
