// The commands a font's description is made of (re/framework_fonts.md, "Commands").
#include <iterator>

#include "framework/tables/file_tables.h"
#include "framework/tables/picture_tables.h"
#include "framework/tables/program_table.h"
#include "framework/containers/container_functions.h"
#include "framework/texts.h"
#include "framework/graphics/font_shared.h"
#include "framework/library.h"
#include "framework/misc/text_print.h"
#include "framework/misc/parse_elements.h"

namespace pvzre {  // written elsewhere
bool String_ToInteger(Text text, int* value);
Text* String_CopyForPath(Text* result, const Text* text);
Text* File_GetPathFrom(Text* result, const Text* path, const Text* folder);
Text* File_GetFolder(Text* result, const Text* path, bool withSlash);
struct ListElement; void ListDataElement_Destruct(ListElement* list);
struct ListElement; ListElement* ListDataElement_Construct(ListElement* list);
struct SingleElement; SingleElement* SingleDataElement_ConstructText(SingleElement* element, const Text* text);
struct CommandParser; struct DataElement; struct ListElement; bool DescParser_DataToList(CommandParser* parser, const DataElement* element, ListElement* list);
struct CommandParser; struct DataElement;
bool DescParser_DataToStringVector(CommandParser* parser, const DataElement* element, misc::Row<Text>* texts);
bool DescParser_DataToIntVector(CommandParser* parser, const DataElement* element, misc::Row<int>* numbers);
bool DescParser_DataToDoubleVector(CommandParser* parser, const DataElement* element, misc::Row<double>* numbers);
struct CommandParser; struct SingleElement; bool DescParser_DataToInt(CommandParser* parser, const SingleElement* element, int* number);
struct CommandParser; struct SingleElement; bool DescParser_DataToString(CommandParser* parser, const SingleElement* element, Text* text);
struct CommandParser; struct ListElement; bool DescParser_Dereference(CommandParser* parser, const ListElement* from, ListElement* to);
struct CommandParser; bool DescParser_IsImmediate(CommandParser*, const Text* word);
Text* File_GetFullPath(Text* result, const Text* path);
}  // namespace pvzre

namespace pvzre::graphics {
namespace {
using DefineMap = Tree<Text, Element*>;
static_assert(containers::kSameNodes<DefineMap::Node, containers::StringIntMap>);
struct NamedText { Text name, value; };
struct LetterPair { char from, to; };
struct LetterNumber { char letter; int number; };

// The text is given up: the function frees it.

inline bool Parser_IsImmediate(FontData* data, const Text* text) { return Same<bool>(DescParser_IsImmediate, data, text); }
inline bool Parser_Dereference(FontData* data, const Element* element, Element* result) { return Same<bool>(DescParser_Dereference, data, element, result); }
inline bool Parser_DataToText(FontData* data, const Element* element, Text* text) { return Same<bool>(DescParser_DataToString, data, element, text); }
inline bool Parser_DataToInt(FontData* data, const Element* element, int* number) { return Same<bool>(DescParser_DataToInt, data, element, number); }
inline bool Parser_DataToTexts(FontData* data, const Element* element, Row<Text>* texts) { return Same<bool>(DescParser_DataToStringVector, data, element, texts); }
inline bool Parser_DataToList(FontData* data, const Element* element, Element* list) { return Same<bool>(DescParser_DataToList, data, element, list); }
inline bool Parser_DataToInts(FontData* data, const Element* element, Row<int>* numbers) { return Same<bool>(DescParser_DataToIntVector, data, element, numbers); }
inline bool Parser_DataToDoubles(FontData* data, const Element* element, Row<double>* numbers) { return Same<bool>(DescParser_DataToDoubleVector, data, element, numbers); }

inline Element* TextElement_Construct(void* room, const Text* text) { return Same<Element*>(SingleDataElement_ConstructText, room, text); }
inline Element* ListElement_Construct(void* room) { return Same<Element*>(ListDataElement_Construct, room); }
inline void ListElement_Destruct(Element* element) { return Same<void>(ListDataElement_Destruct, element); }
inline void Elements_AddLast(Row<Element*>* row, Element* const* element) { return Same<void>(containers::AddressVector_AddLast, row, element); }
inline void Ints_Construct(Row<int>* row) { return Same<void>(containers::IntVector_Construct, row); }
inline void Ints_Free(Row<int>* row) { return Same<void>(containers::AddressVector_FreeAll, row); }
inline void Doubles_Construct(Row<double>* row) { return Same<void>(containers::OverlayVector_Construct, row); }
inline void Doubles_Free(Row<double>* row) { return Same<void>(containers::DoubleVector_Destruct, row); }

inline void Defines_Find(void* map, TreePlace<DefineMap::Node>* found, const Text* name) { return Same<void>(containers::StringIntMap_Find, map, found, name); }
inline void Defines_Erase(void* map, TreePlace<DefineMap::Node>* after, void* owner, DefineMap::Node* node) { pvzre::containers::StringIntMap_Erase(reinterpret_cast<containers::StringIntMap*>(map), reinterpret_cast<containers::StringIntMap::Place*>(after), containers::PlaceAt<containers::StringIntMap::Place>(owner, node)); }
inline void Defines_Add(void* map, TreeAdded<DefineMap::Node>* added, const NamedElement* element) { return Same<void>(containers::StringIntMap_Add, map, added, element); }
inline void Mapped_Add(FontData::LetterMap* map, TreeAdded<FontData::LetterMap::Node>* added, const LetterPair* pair) { return Same<void>(containers::LetterMap_Add, map, added, pair); }
inline void Kerning_Add(Tree<char, int>* map, TreeAdded<Tree<char, int>::Node>* added, const LetterNumber* distance) { return Same<void>(containers::KerningMap_Add, map, added, distance); }
inline void Settings_Add(Tree<Text, Text>* map, TreeAdded<Tree<Text, Text>::Node>* added, const NamedText* setting) { return Same<void>(containers::StringMap_Add, map, added, setting); }

struct OwnTexts : Row<Text> {
    OwnTexts() { Texts_Construct(this); }
    ~OwnTexts() { Texts_Free(this); }
    OwnTexts(const OwnTexts&) = delete;
    OwnTexts& operator=(const OwnTexts&) = delete;
};
struct OwnInts : Row<int> {
    OwnInts() { Ints_Construct(this); }
    ~OwnInts() { Ints_Free(this); }
    OwnInts(const OwnInts&) = delete;
    OwnInts& operator=(const OwnInts&) = delete;
};
class OwnList {
    alignas(void*) char room[sizeof(pvzre::ListElement)];
public:
    OwnList() { ListElement_Construct(room); }
    ~OwnList() { ListElement_Destruct(Get()); }
    OwnList(const OwnList&) = delete;
    OwnList& operator=(const OwnList&) = delete;
    Element* Get() { return reinterpret_cast<Element*>(room); }
    const Row<Element*>& Parts() { return Get()->list; }
};
void DeleteElement(Element* element) {
    if (element) CallVirtual(element, &ElementTable::Delete, 1);
}
Element* NewList() { return ListElement_Construct(Library_New(sizeof(pvzre::ListElement))); }

bool Say(FontData* data, std::uintptr_t message) {
    OwnText text;
    String_FromC(&text, GameText(message));
    return CallVirtual(data, &CommandParserTable::Error, &text);
}
bool ToInteger(const Text& text, int* number) {
    Text copy;
    String_Copy(&copy, &text);
    return String_ToInteger(copy, number);
}

// One line of the description. What is wrong with it is said at the end; a handler answers no if it has said something itself.
struct Line {
    FontData* data;
    const Row<Element*>& parts;  // the command's name comes first
    bool wrongCount = false, wrongType = false, unequal = false;
    const Element* Part(int i) const { return parts.first[i]; }
    bool Layer(FontLayer** layer) const { return FontData_DataToLayer(data, Part(1), layer); }
    bool Texts(int i, OwnTexts* texts) const { return Parser_DataToTexts(data, Part(i), texts); }
    bool Ints(int i, OwnInts* numbers) const { return Parser_DataToInts(data, Part(i), numbers); }
};

void* Defines(FontData* data) { return &data->names; }
void Define(FontData* data, const Text& name, Element* value) {
    NamedElement entry;
    String_Copy(&entry.name, &name);
    entry.value = value;
    TreeAdded<DefineMap::Node> added;
    Defines_Add(Defines(data), &added, &entry);
    String_Free(&entry.name);
}
void ForgetDefine(FontData* data, const Text& name) {
    TreePlace<DefineMap::Node> found, after;
    Defines_Find(Defines(data), &found, &name);
    if (found.node == reinterpret_cast<DefineMap*>(Defines(data))->head) return;
    DeleteElement(found.node->value);
    Defines_Erase(Defines(data), &after, found.owner, found.node);
}

bool DefineValue(Line& line) {
    if (line.Part(1)->isList) return line.wrongType = true;
    OwnText name;
    String_ToUpper(&name, &line.Part(1)->text);
    if (Parser_IsImmediate(line.data, &name)) return line.wrongType = true;
    ForgetDefine(line.data, name);
    const Element* value = line.Part(2);
    if (value->isList) {
        Element* list = NewList();
        if (!Parser_Dereference(line.data, value, list)) {
            DeleteElement(list);
            return false;
        }
        Define(line.data, name, list);
    } else {
        const Element* meant = CallVirtual<Element*>(line.data, &CommandParserTable::RunCommand, &value->text);
        Define(line.data, name, CallVirtual<Element*>(const_cast<Element*>(meant ? meant : value), &ElementTable::Duplicate));
    }
    return true;
}

void AddNumber(Element* list, int number) {
    OwnText text;
    Text_Format(&text, GameText(0x6EDB50), number);
    Element* element = TextElement_Construct(Library_New(sizeof(pvzre::SingleElement)), &text);
    Elements_AddLast(&list->list, &element);
}
// From a first rectangle and the widths a row of rectangles side by side.
bool CreateRow(Line& line) {
    enum { kLeft, kTop, kWidth, kHeight, kCount };
    OwnInts rect, widths;
    if (line.Part(1)->isList || !line.Ints(2, &rect) || rect.Count() != kCount || !line.Ints(3, &widths)) return line.wrongType = true;
    OwnText name;
    String_ToUpper(&name, &line.Part(1)->text);
    Element* row = NewList();
    int x = 0;
    for (int i = 0; i < widths.Count(); ++i) {
        Element* place = NewList();
        Elements_AddLast(&row->list, &place);
        AddNumber(place, rect.first[kLeft] + x);
        AddNumber(place, rect.first[kTop]);
        AddNumber(place, widths.first[i]);
        AddNumber(place, rect.first[kHeight]);
        x += widths.first[i];
    }
    ForgetDefine(line.data, name);
    Define(line.data, name, row);
    return true;
}

bool SetDefaultPointSize(Line& line) {
    int size;
    if (line.Part(1)->isList || !ToInteger(line.Part(1)->text, &size)) return line.wrongType = true;
    line.data->defaultPointSize = size;
    return true;
}

bool SetMapped(Line& line) {
    OwnTexts from, to;
    if (!line.Texts(1, &from) || !line.Texts(2, &to)) return line.wrongType = true;
    if (from.Count() != to.Count()) return line.unequal = true;
    for (int i = 0; i < from.Count(); ++i) {
        if (from.first[i].size != 1 || to.first[i].size != 1) {
            line.wrongType = true;
            continue;
        }
        const LetterPair pair = {*LettersOf(from.first[i]), *LettersOf(to.first[i])};
        TreeAdded<FontData::LetterMap::Node> added;
        Mapped_Add(&line.data->mapped, &added, &pair);
    }
    return true;
}

// A layer of a name that is there already is still added, though not found by its name.
bool AddLayer(Line& line, const FontLayer* like) {
    OwnText name;
    String_ToUpper(&name, &line.Part(1)->text);
    FontLayer* layer = FontData_AddLayer(line.data, like);
    String_AssignString(&layer->name, &name);
    layer->order = static_cast<int>(line.data->layers.count) - 1;
    if (!FontData_NameLayer(line.data, layer, name)) Say(line.data, 0x6FD9F4);
    return true;
}
bool CreateLayer(Line& line) { return line.Part(1)->isList ? line.wrongType = true : AddLayer(line, nullptr); }
bool CreateLayerLike(Line& line) {
    FontLayer* like;
    return line.Part(1)->isList || !FontData_DataToLayer(line.data, line.Part(2), &like) ? line.wrongType = true : AddLayer(line, like);
}

template <Row<Text> FontLayer::*tags> bool AddTags(Line& line) {
    FontLayer* layer;
    OwnTexts names;
    if (!line.Layer(&layer) || !line.Texts(2, &names)) return line.wrongType = true;
    for (int i = 0; i < names.Count(); ++i) {
        OwnText name;
        String_ToUpper(&name, &names.first[i]);
        Texts_AddLast(&(layer->*tags), &name);
    }
    return true;
}

bool SetPoints(Line& line) {
    FontLayer* layer;
    int least, most;
    if (!line.Layer(&layer) || line.Part(2)->isList || line.Part(3)->isList || !ToInteger(line.Part(2)->text, &least) || !ToInteger(line.Part(3)->text, &most)) return line.wrongType = true;
    layer->minPoint = least;
    layer->maxPoint = most;
    return true;
}
template <int FontLayer::*field> bool SetNumber(Line& line) {
    FontLayer* layer;
    int number;
    if (!line.Layer(&layer) || line.Part(2)->isList || !ToInteger(line.Part(2)->text, &number)) return line.wrongType = true;
    layer->*field = number;
    return true;
}
bool SetSpacing(Line& line) {
    const OwnInts unused;  // made and not used by the original either
    return SetNumber<&FontLayer::spacing>(line);
}
bool SetMode(Line& line) {
    FontLayer* layer;
    int mode;
    if (!line.Layer(&layer) || line.Part(2)->isList || !ToInteger(line.Part(2)->text, &mode) || mode < 0 || mode > 1) return line.wrongType = true;
    layer->mode = mode;
    return true;
}
template <Colour FontLayer::*field> bool SetColour(Line& line) {
    FontLayer* layer;
    if (!line.Layer(&layer) || !FontData_GetColorFromElement(line.data, line.Part(2), &(layer->*field))) line.wrongType = true;
    return true;
}
bool SetOffset(Line& line) {
    FontLayer* layer;
    OwnInts place;
    if (!line.Layer(&layer) || !line.Ints(2, &place) || place.Count() != 2) return line.wrongType = true;
    layer->x = place.first[0];
    layer->y = place.first[1];
    return true;
}
bool SetAlphaCorrection(Line& line) {
    FontLayer* layer;
    int on = 0;
    if (!line.Layer(&layer) || !Parser_DataToInt(line.data, line.Part(2), &on)) return line.wrongType = true;
    layer->alphaCorrection = on != 0;
    return true;
}
bool AddSettings(Line& line) {
    FontLayer* layer;
    OwnTexts names, values;
    if (!line.Layer(&layer) || !line.Texts(2, &names) || !line.Texts(3, &values)) return line.wrongType = true;
    if (names.Count() != values.Count()) return line.unequal = true;
    for (int i = 0; i < names.Count(); ++i) {
        NamedText setting;
        String_Copy(&setting.name, &names.first[i]);
        String_Copy(&setting.value, &values.first[i]);
        TreeAdded<Tree<Text, Text>::Node> added;
        Settings_Add(&layer->settings, &added, &setting);
        String_Free(&setting.value);
        String_Free(&setting.name);
    }
    return true;
}

// The picture stands beside the description. It is looked for without the program's other places for files.
bool SetPicture(Line& line) {
    constexpr int kOtherPlaces = 0x574;
    FontLayer* layer;
    OwnText file;
    if (!line.Layer(&layer) || !Parser_DataToText(line.data, line.Part(2), &file)) return line.wrongType = true;
    OwnText path;
    {
        OwnText folder, name;
        File_GetFolder(&folder, &line.data->file, false);
        String_CopyForPath(&name, &file);
        File_GetPathFrom(&path, &name, &folder);
    }
    bool& otherPlaces = reinterpret_cast<bool*>(g_newRecordsApp)[kOtherPlaces];
    const bool before = otherPlaces;
    otherPlaces = false;
    bool isNew;
    SharedImageRef picture;
    {
        OwnText variant;
        String_FromC(&variant, GameText(0x6EB2E8));
        CallVirtual<void*>(line.data->program, &ProgramTable::GetSharedImage, &picture, &path, &variant, &isNew);
    }
    String_AssignString(&layer->pictureName, &path);
    otherPlaces = before;
    Image* image = SharedImageRef_GetAsMemoryImage(&picture);
    if (image) {
        if (isNew) {
            CallVirtual(image, &MemoryPictureTable::Palletize);
            OwnText how, whole;
            String_FromC(&how, GameText(0x6FDA88));
            Image* named = SharedImageRef_GetImage(&picture);
            CallVirtual(named, &SurfacePictureTable::WriteToCache, static_cast<const Text*>(File_GetFullPath(&whole, &path)), &how);
        }
        SharedImageRef_Assign(&layer->picture, &picture);
    } else Say(line.data, 0x6FDA94);
    SharedImageRef_Destruct(&picture);
    return image != nullptr;
}

// The commands that name letters and give something for each: one that is not a single letter is passed over, but told at the end.
template <int CharData::*field> bool SetLetterNumbers(Line& line) {
    FontLayer* layer;
    OwnTexts names;
    OwnInts numbers;
    if (!line.Layer(&layer) || !line.Texts(2, &names) || !line.Ints(3, &numbers)) return line.wrongType = true;
    if (names.Count() != numbers.Count()) return line.unequal = true;
    for (int i = 0; i < names.Count(); ++i) {
        const Text& name = names.first[i];
        if (name.size == 1) FontLayer_GetCharData(layer, *LettersOf(name))->*field = numbers.first[i];
        else line.wrongType = true;
    }
    return true;
}
// With so many numbers for each. The setter answers no to end the command.
template <int kNumbers, class Set> bool ForLetters(Line& line, const Row<Text>& names, const Row<Element*>& lists, Set set) {
    for (int i = 0; i < names.Count(); ++i) {
        OwnInts numbers;
        const Text& name = names.first[i];
        if (name.size != 1 || !Parser_DataToInts(line.data, lists.first[i], &numbers) || numbers.Count() != kNumbers) line.wrongType = true;
        else if (!set(*LettersOf(name), numbers.first)) return false;
    }
    return true;
}
bool SetLetterOffsets(Line& line) {
    FontLayer* layer;
    OwnTexts names;
    OwnList places;
    if (!line.Layer(&layer) || !line.Texts(2, &names) || !Parser_DataToList(line.data, line.Part(3), places.Get())) return line.wrongType = true;
    if (names.Count() != places.Parts().Count()) return line.unequal = true;
    return ForLetters<2>(line, names, places.Parts(), [&](char letter, const int* place) {
        CharData* data = FontLayer_GetCharData(layer, letter);
        data->x = place[0];
        data->y = place[1];
        return true;
    });
}
bool SetLetterPlaces(Line& line) {
    FontLayer* layer;
    OwnTexts names;
    OwnList places;
    if (!line.Layer(&layer) || !line.Texts(2, &names) || !Parser_DataToList(line.data, line.Part(3), places.Get())) return line.wrongType = true;
    if (names.Count() != places.Parts().Count()) return line.unequal = true;
    const Image* picture = SharedImageRef_GetAsMemoryImage(&layer->picture);
    if (!picture) {
        Say(line.data, 0x6FDB94);
        return false;
    }
    const int width = picture->width, height = picture->height;
    const bool allFit = ForLetters<4>(line, names, places.Parts(), [&](char letter, const int* place) {
        const Rect rect = {place[0], place[1], place[2], place[3]};
        if (rect.x < 0 || rect.y < 0 || rect.x + rect.width > width || rect.y + rect.height > height) {
            Say(line.data, 0x6FDB74);
            return false;
        }
        FontLayer_GetCharData(layer, letter)->image = rect;
        return true;
    });
    if (!allFit) return false;
    layer->defaultHeight = 0;
    for (const auto& letter : layer->letters)
        if (letter.value.image.height + letter.value.y > layer->defaultHeight) layer->defaultHeight = letter.value.image.height + letter.value.y;
    return true;
}
bool SetKerning(Line& line) {
    FontLayer* layer;
    OwnTexts pairs;
    OwnInts distances;
    if (!line.Layer(&layer) || !line.Texts(2, &pairs) || !line.Ints(3, &distances)) return line.wrongType = true;
    if (pairs.Count() != distances.Count()) return line.unequal = true;
    for (int i = 0; i < pairs.Count(); ++i) {
        if (pairs.first[i].size != 2) {
            line.wrongType = true;
            continue;
        }
        const char* letters = LettersOf(pairs.first[i]);
        LetterNumber distance{};  // the bytes behind the letter are copied, too
        distance.letter = letters[1];
        distance.number = distances.first[i];
        TreeAdded<Tree<char, int>::Node> added;
        Kerning_Add(&FontLayer_GetCharData(layer, letters[0])->kerning, &added, &distance);
    }
    return true;
}

struct Command { std::uintptr_t name; int parts; bool (*run)(Line&); };
constexpr Command kCommands[] = {
    {0x6FD9A8, 3, DefineValue}, {0x6FD9B0, 4, CreateRow}, {0x6FD9C8, 2, SetDefaultPointSize}, {0x6FD9DC, 3, SetMapped},
    {0x6FD9E8, 2, CreateLayer}, {0x6FDA0C, 3, CreateLayerLike}, {0x6FDA1C, 3, AddTags<&FontLayer::requiredTags>}, {0x6FDA30, 3, AddTags<&FontLayer::excludedTags>},
    {0x6FDA44, 4, SetPoints}, {0x6FDA54, 3, SetNumber<&FontLayer::pointSize>}, {0x6FDA68, 3, SetNumber<&FontLayer::height>}, {0x6FDA78, 3, SetPicture},
    {0x6FDAAC, 3, SetMode}, {0x6FDAC0, 3, SetColour<&FontLayer::factor>}, {0x6FDAD4, 3, SetColour<&FontLayer::addition>}, {0x6FDAE8, 3, SetNumber<&FontLayer::ascent>},
    {0x6FDAF8, 3, SetNumber<&FontLayer::ascentPadding>}, {0x6FDB10, 3, SetNumber<&FontLayer::lineSpacingOffset>}, {0x6FDB2C, 3, SetOffset}, {0x6FDB3C, 4, SetLetterNumbers<&CharData::width>},
    {0x6FDB50, 3, SetSpacing}, {0x6FDB60, 4, SetLetterPlaces}, {0x6FDBA8, 4, SetLetterOffsets}, {0x6FDBBC, 4, SetKerning},
    {0x6FDBD4, 3, SetNumber<&FontLayer::order>}, {0x6FDBE8, 4, SetLetterNumbers<&CharData::order>}, {0x6FDBFC, 4, AddSettings}, {0x6FDC0C, 3, SetAlphaCorrection},
};
}  // namespace

// A list of four shares, or a number with the four bytes.
bool FontData_GetColorFromElement(FontData* data, const Element* element, Colour* colour) {
    constexpr double kFull = 255;
    if (!element->isList) {
        int packed = 0;
        if (!ToInteger(element->text, &packed)) return false;
        Color_ConstructFromInt(colour, packed);
        return true;
    }
    Row<double> shares;
    Doubles_Construct(&shares);
    const bool read = Parser_DataToDoubles(data, element, &shares);
    const bool good = read || shares.Count() != 4;  // a slip of the original: less than four would stop the program
    if (good) {
        const auto part = [&](int i) { return static_cast<int>(static_cast<std::int64_t>(shares.first[i] * kFull)); };
        *colour = {part(0), part(1), part(2), part(3)};
    }
    Doubles_Free(&shares);
    return good;
}
REPLACE(0x5A29F0, 8, FontData_GetColorFromElement, ecx, s0, s1)

bool FontData_HandleCommand(FontData* data, const Element* list) {
    Line line = {data, list->list};
    OwnText name;
    String_Copy(&name, &line.Part(0)->text);
    for (const Command& command : kCommands) {
        if (Library_CompareNoCase(LettersOf(name), GameText(command.name)) != 0) continue;
        if (line.parts.Count() != command.parts) line.wrongCount = true;
        else if (!command.run(line)) return false;
        std::uintptr_t message = 0;
        if (line.wrongCount) message = 0x6FBF9C;
        else if (line.wrongType) message = 0x6FBFBC;
        else if (line.unequal) message = 0x6FDC34;
        if (message) Say(data, message);
        return message == 0;
    }
    Say(data, 0x6FBFD4);
    return false;
}
REPLACE(0x5A2C20, 4, FontData_HandleCommand, ecx, s0)
}  // namespace pvzre::graphics
