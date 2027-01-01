// Reading a font's description, and what is said about its mistakes (re/framework_fonts.md).
#include "framework/tables/file_tables.h"
#include "framework/containers/container_functions.h"
#include "framework/texts.h"
#include "game_data.h"
#include "framework/graphics/font_shared.h"
#include "framework/library.h"
#include "framework/misc/text_print.h"

namespace pvzre {  // written elsewhere
struct WideText; Text* String_FromWide(Text* result, const WideText* text, bool* maybeFits);
}  // namespace pvzre

namespace pvzre::graphics {
namespace {
constexpr GameTextAt kFontError{0x6FD990};
constexpr GameTextAt kNumber{0x6FBF88};
constexpr GameTextAt kOnLine{0x6FBF90};
constexpr GameTextAt kDescriptor{0x6FDC48};
constexpr GameTextAt kLineEnd{0x6FBF44};


struct LetterPair { char from, to; };
inline void Mapped_Add(FontData::LetterMap* map, TreeAdded<FontData::LetterMap::Node>* added, const LetterPair* pair) { return Same<void>(containers::LetterMap_Add, map, added, pair); }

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
    void* const kShowMessage = WindowsFunction(0x6D52A4);  // of Windows
    OwnText whole;
    String_ConcatText(&whole, &data->errorHeading, message);
    const WideText& line = reinterpret_cast<const WideText&>(data->command);
    if (line.size > 0) {
        OwnText letters, number, numbered, place;
        String_FromWide(&letters, &line, nullptr);
        Text_Format(&number, kNumber, data->line);
        String_ConcatLetters(&numbered, kOnLine, &number);
        String_ConcatText(&place, &numbered, &letters);
        String_AppendString(&whole, &place);
    }
    CallLibrary<int>(kShowMessage, 0, 0, LettersOf(whole), kFontError.Letters(), 0);
    return false;
}
REPLACE(0x5A26B0, 4, FontData_Error, ecx, s0)

// Whether it was read now: whatever the reading brought. A second time nothing happens.
bool FontData_Load(FontData* data, void* program, const Text* file) {
    const char16_t* const kNothing = GameWideText(0x6FBF84);
    if (data->loaded) return false;
    data->program = program;
    WideString_AssignLetters(reinterpret_cast<WideText*>(&data->command), kNothing, Library_WideLength(kNothing));
    {
        OwnText named, heading;
        String_ConcatLetters(&named, kDescriptor, file);
        String_Concat(&heading, &named, kLineEnd);
        String_AssignString(&data->errorHeading, &heading);
    }
    String_AssignString(&data->file, file);
    data->loaded = CallVirtual(data, &CommandParserTable::LoadDescriptor, file);
    return true;
}
REPLACE(0x5A70E0, 8, FontData_Load, ecx, s0, s1)

// The older kind: one picture with the letters side by side, and a file with their widths.
bool FontData_LoadLegacy(FontData* data, Image* picture, const Text* file) {
    const char* const kMain = GameText(0x6FDC64);
    const char* const kRead = GameText(0x6F9FC0);
    const char* const kTwoNumbers = GameText(0x6FDC6C);
    const char* const kLetterAndNumber = GameText(0x6FDC74);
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
    void* const widths = Library_OpenFile(LettersOf(*file), kRead);
    if (!widths) return false;
    String_AssignString(&data->file, file);
    Library_ReadTwoNumbers(widths, kTwoNumbers, &FontLayer_GetCharData(layer, ' ')->width, &layer->ascent);
    int x = 0;
    while (!Library_FileAtEnd(widths)) {
        char letter[2] = {};
        int width = 0;
        Library_ReadLetterAndNumber(widths, kLetterAndNumber, letter, &width);
        if (!letter[0]) break;
        CharData* shape = FontLayer_GetCharData(layer, letter[0]);
        shape->image = {x, 0, width, SharedImageRef_GetAsMemoryImage(&layer->picture)->height};
        shape->width = width;
        x += width;
    }
    MapMissing(data, layer, 'A', 'Z', kToSmall);
    MapMissing(data, layer, 'a', 'z', -kToSmall);
    data->loaded = true;
    Library_CloseFile(widths);
    return true;
}
REPLACE(0x5A7250, 8, FontData_LoadLegacy, ecx, s0, s1)
}  // namespace pvzre::graphics
