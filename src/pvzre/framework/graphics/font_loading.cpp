// Reading a font's description, and what is said about its mistakes (re/framework_fonts.md).
#include "framework/graphics/font_shared.h"

namespace pvzre::graphics {
namespace {
const char* const kFontError = reinterpret_cast<const char*>(0x6FD990);
const char* const kNumber = reinterpret_cast<const char*>(0x6FBF88);
const char* const kOnLine = reinterpret_cast<const char*>(0x6FBF90);
const char* const kDescriptor = reinterpret_cast<const char*>(0x6FDC48);
const char* const kLineEnd = reinterpret_cast<const char*>(0x6FBF44);
constexpr int kParserLoad = 0x30;

struct WideText { int unused; char16_t inside[8]; std::uint32_t size, capacity; };  // letters of two bytes
THIS_AND(0x5C1E10, void, Wide_AssignLetters, (WideText* text, const char16_t* letters, int count), STACK(2) STACK(1))
ORIGINAL(0x6A502D, int, Wide_Length, (const char16_t* letters), STACK(0))
ORIGINAL(0x605A80, Text*, String_FromWide, (Text* text, const WideText* wide, bool* lost), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x607010, Text*, Text_FormatNumber, (Text* result, const char* pattern, int number), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x421F40, Text*, String_Joined, (Text* result, const Text* first, const Text* second), STACK(2) STACK(1) REG(esi, 0))
ORIGINAL(0x4498A0, Text*, String_LettersAndText, (Text* result, const char* letters, const Text* text), STACK(2) REG(edi, 1) REG(esi, 0))
ORIGINAL(0x421E90, Text*, String_TextAndLetters, (Text* result, const Text* text, const char* letters), STACK(1) REG(edi, 2) REG(esi, 0))
THIS_AND(0x421880, void, String_AppendString, (Text* text, const Text* more), STACK(1))
THIS_AND(0x405880, void, String_AssignString, (Text* text, const Text* from), STACK(1))

ORIGINAL(0x6A0FA1, void*, File_Open, (const char* name, const char* way), STACK(1) STACK(0))
ORIGINAL(0x6A102F, int, File_Close, (void* file), STACK(0))
ORIGINAL(0x6A4B8F, int, File_AtEnd, (void* file), STACK(0))
ORIGINAL(0x6A4B6F, int, File_ReadNumbers, (void* file, const char* pattern, int* first, int* second), STACK(3) STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6A4B6F, int, File_ReadLetter, (void* file, const char* pattern, char* letter, int* number), STACK(3) STACK(2) STACK(1) STACK(0))
struct LetterPair { char from, to; };
THIS_AND(0x5BE1D0, void, Mapped_Add, (FontData::LetterMap* map, TreeAdded<FontData::LetterMap::Node>* added, const LetterPair* pair), STACK(2) STACK(1))

// A letter without a width is drawn as its small or big one, if that has a width.
void MapMissing(FontData* data, FontLayer* layer, char first, char last, int toOther) {
    const auto hasWidth = [layer](char letter) { return FontLayer_GetCharData(layer, letter)->width != 0; };
    for (char letter = first; letter <= last; ++letter) {
        const char other = static_cast<char>(letter + toOther);
        if (hasWidth(letter) || !hasWidth(other)) continue;
        const LetterPair pair = {letter, other};
        TreeAdded<FontData::LetterMap::Node> added;
        Mapped_Add(&data->mapped, &added, &pair);
    }
}
}  // namespace

// A box with the message, the file and the line. The answer is no, so that reading ends.
bool FontData_Error(FontData* data, const Text* message) {
    void* const kShowMessage = reinterpret_cast<void*>(0x6D52A4);  // of Windows
    OwnText whole;
    String_Joined(&whole, &data->errorHeading, message);
    const WideText& line = reinterpret_cast<const WideText&>(data->lineText);
    if (line.size > 0) {
        OwnText letters, number, numbered, place;
        String_FromWide(&letters, &line, nullptr);
        Text_FormatNumber(&number, kNumber, data->lineNumber);
        String_LettersAndText(&numbered, kOnLine, &number);
        String_Joined(&place, &numbered, &letters);
        String_AppendString(&whole, &place);
    }
    CallLibrary<int>(kShowMessage, 0, 0, LettersOf(whole), kFontError, 0);
    return false;
}
REPLACE(0x5A26B0, 4, FontData_Error, ecx, s0)

// Whether it was read now: whatever the reading brought. A second time nothing happens.
bool FontData_Load(FontData* data, void* program, const Text* file) {
    const char16_t* const kNothing = reinterpret_cast<const char16_t*>(0x6FBF84);
    if (data->loaded) return false;
    data->program = program;
    Wide_AssignLetters(reinterpret_cast<WideText*>(&data->lineText), kNothing, Wide_Length(kNothing));
    {
        OwnText named, heading;
        String_LettersAndText(&named, kDescriptor, file);
        String_TextAndLetters(&heading, &named, kLineEnd);
        String_AssignString(&data->errorHeading, &heading);
    }
    String_AssignString(&data->file, file);
    data->loaded = CallVirtual<bool>(data, kParserLoad, file);
    return true;
}
REPLACE(0x5A70E0, 8, FontData_Load, ecx, s0, s1)

// The older kind: one picture with the letters side by side, and a file with their widths.
bool FontData_LoadLegacy(FontData* data, Image* picture, const Text* file) {
    const char* const kMain = reinterpret_cast<const char*>(0x6FDC64);
    const char* const kRead = reinterpret_cast<const char*>(0x6F9FC0);
    const char* const kTwoNumbers = reinterpret_cast<const char*>(0x6FDC6C);
    const char* const kLetterAndNumber = reinterpret_cast<const char*>(0x6FDC74);
    constexpr char kToSmall = 'a' - 'A';
    if (data->loaded) return false;
    FontLayer* layer = FontData_AddLayer(data, nullptr);
    {
        OwnText name;
        String_FromC(&name, kMain);
        FontData_NameLayer(data, layer, name);
    }
    SharedImageRef_AssignImage(&layer->picture, picture);
    layer->defaultHeight = SharedImageRef_GetAsMemoryImage(&layer->picture)->height;
    layer->ascent = SharedImageRef_GetAsMemoryImage(&layer->picture)->height;
    void* const widths = File_Open(LettersOf(*file), kRead);
    if (!widths) return false;
    String_AssignString(&data->file, file);
    File_ReadNumbers(widths, kTwoNumbers, &FontLayer_GetCharData(layer, ' ')->width, &layer->ascent);
    int x = 0;
    while (!File_AtEnd(widths)) {
        char letter[2] = {};
        int width = 0;
        File_ReadLetter(widths, kLetterAndNumber, letter, &width);
        if (!letter[0]) break;
        CharData* shape = FontLayer_GetCharData(layer, letter[0]);
        shape->image = {x, 0, width, SharedImageRef_GetAsMemoryImage(&layer->picture)->height};
        shape->width = width;
        x += width;
    }
    MapMissing(data, layer, 'A', 'Z', kToSmall);
    MapMissing(data, layer, 'a', 'z', -kToSmall);
    data->loaded = true;
    File_Close(widths);
    return true;
}
REPLACE(0x5A7250, 8, FontData_LoadLegacy, ecx, s0, s1)
}  // namespace pvzre::graphics
