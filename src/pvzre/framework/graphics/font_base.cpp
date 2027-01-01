// The plain font every other one is made from: heights only, letters without a width (re/framework_textures.md).
#include "framework/tables/font_tables.h"
#include "game_data.h"
#include "framework/graphics/graphics_shared.h"
#include "framework/tables/our_graphics_tables.h"

namespace pvzre::graphics {
namespace {
}

Font* Font_Construct(Font* font) {
    *font = {kFontTable, 0, 0, 0, 0};
    return font;
}
REPLACE(0x59E3C0, 0, Font_Construct, ecx)

Font* Font_ConstructCopy(Font* font, const Font* from) {
    *font = {kFontTable, from->ascent, from->ascentPadding, from->height, from->lineSpacingOffset};
    return font;
}
REPLACE(0x59E430, 4, Font_ConstructCopy, ecx, s0)

void Font_Destruct(Font* font) { font->table = kFontTable; }
REPLACE_VOID(0x59E480, 0, Font_Destruct, ecx)

Font* Font_Delete(Font* font, int how) { return DeleteWith(font, how, Font_Destruct); }
REPLACE(0x59E400, 4, Font_Delete, ecx, s0)

// The first field of any record; a system font asks a colour for its red with it.
int Record_ReadField0(const int* record) { return *record; }
REPLACE(0x567E10, 0, Record_ReadField0, ecx)

int Font_GetAscent(const Font* font) { return font->ascent; }
REPLACE(0x567E20, 0, Font_GetAscent, ecx)

// Another class, a loaded picture, has its height and its pixels in these two places and shares the functions.
int Font_GetAscentPadding(const Font* font) { return font->ascentPadding; }
REPLACE(0x632070, 0, Font_GetAscentPadding, ecx)

int Font_GetHeight(const Font* font) { return font->height; }
REPLACE(0x632090, 0, Font_GetHeight, ecx)

int Font_GetDescent(const Font* font) { return font->height - font->ascent; }
REPLACE(0x59E4A0, 0, Font_GetDescent, ecx)

int Font_GetLineSpacingOffset(const Font* font) { return font->lineSpacingOffset; }
REPLACE(0x59E4C0, 0, Font_GetLineSpacingOffset, ecx)

int Font_GetLineSpacing(const Font* font) { return font->height + font->lineSpacingOffset; }
REPLACE(0x59E4E0, 0, Font_GetLineSpacing, ecx)

int Font_StringWidth(const Font* /*font*/, const Text* /*text*/) { return 0; }
REPLACE(0x59E500, 4, Font_StringWidth, ecx, s0)

// By way of a text of one letter.
int Font_CharWidth(Font* font, char letter) {
    OwnText text;
    String_AddChar(&text, letter);
    return CallVirtual(font, &FontTable::StringWidth, &text);
}
REPLACE(0x59E510, 4, Font_CharWidth, ecx, s0)

int Font_CharWidthKern(Font* font, char letter, char /*before*/) { return CallVirtual(font, &FontTable::CharWidth, letter); }
REPLACE(0x59E5A0, 8, Font_CharWidthKern, ecx, s0, s1)
}  // namespace pvzre::graphics
