#pragma once
// Fonts of pictures: a description read from a file (FontData), its layers, and what one size of it draws (re/framework_fonts.md).
#include <cstring>

#include "layout.h"
#include "framework/containers/container_functions.h"
#include "framework/texts.h"
#include "framework/graphics/graphics_shared.h"
#include "framework/graphics/graphics_trees.h"

namespace pvzre {  // written elsewhere
Text* String_ToUpper(Text* result, const Text* text);
}  // namespace pvzre

namespace pvzre::graphics {
// One letter of a layer.
struct CharData {
    Rect image;         // its place in the layer's picture
    int x, y;
    Tree<char, int> kerning;  // more distance to the letter behind it
    int width, order;
};
static_assert(In32Bits(offsetof(CharData, kerning) == 0x18 && sizeof(CharData) == 0x40));
using CharMap = Tree<char, CharData>;
struct NamedChar { char letter; CharData data; };

// A piece of the description: a word, or a list of pieces in brackets.
struct Element { void* table; bool isList; union { Text text; Row<Element*> list; }; Element() = delete; };
struct NamedElement { Text name; Element* value; };

struct FontData;
struct FontLayer {
    FontData* data;
    Tree<int, int> settings;  // texts by name; nothing looks into it
    Text name;
    Row<Text> requiredTags, excludedTags;
    CharMap letters;
    Colour factor, addition;
    SharedImageRef picture;
    Text pictureName;
    int mode;                 // -1: the canvas's
    int x, y;
    int spacing;
    int minPoint, maxPoint;   // sizes the layer is for; -1: no limit
    int pointSize;
    int ascent, ascentPadding, height, defaultHeight, lineSpacingOffset;
    int order;
    bool alphaCorrection;
};
static_assert(In32Bits(offsetof(FontLayer, letters) == 0x70 && offsetof(FontLayer, mode) == 0xD8 && offsetof(FontLayer, order) == 0x108 && sizeof(FontLayer) == 0x110));
constexpr int kNoLimit = -1, kModeOfCanvas = -1;

struct FontData {
    using LetterMap = Tree<char, char>;
    void* table;                              // 0x0
    char unknown4[0x44];
    int lineNumber;                           // 0x48: of the description
    char lineText;                            // 0x4c: wide letters
    char unknown4D[0x1b];
    char defines;                             // 0x68: values by name
    char unknown69[0x1f];
    bool loaded;                              // 0x88
    int users;                                // 0x8c
    void* program;                            // 0x90
    int defaultPointSize;                     // 0x94
    LetterMap mapped;                         // 0x98: letters drawn as others
    Chain<FontLayer> layers;                  // 0xb8
    char layersByName;                        // 0xd4
    char unknownD5[0x1f];
    Text file;                                // 0xf4
    Text errorHeading;                        // 0x110
};
static_assert(In32Bits(sizeof(FontData) == 0x12C));

// A layer in the size that is drawn.
struct ActiveFontLayer {
    void* table;
    FontLayer* layer;
    Image* picture;
    bool ownsPicture;
    Tree<char, Rect> places;       // of the letters in the picture
};
static_assert(In32Bits(sizeof(ActiveFontLayer) == 0x30));

struct ImageFont : Font {
    FontData* data;
    int pointSize;
    Row<Text> tags;
    bool allLayers;                // whatever tags they ask for
    bool activeValid;
    Chain<ActiveFontLayer> active;
    double scale;
    bool whitePictures;            // scaled pictures keep only their alpha
};
static_assert(In32Bits(offsetof(ImageFont, active) == 0x38 && offsetof(ImageFont, scale) == 0x58 && sizeof(ImageFont) == 0x68));
enum ImageFontSlot : int { kFontDrawStringEx = 0x34, kFontHasTag = 0x50, kFontPrepare = 0x58, kFontGenerate = 0x30 };
enum PictureSlot : int { kPictureCreate = 0x78, kPictureBits = 0x7C, kPictureSetMode = 0x80, kPictureBitsChanged = 0x88 };
enum ParserSlot : int { kParserError = 0x24, kParserDereference = 0x28 };

// Lists and texts of the original's that stay calls.

inline void Texts_Construct(Row<Text>* row) { return Same<void>(containers::AddressVector_ConstructEmpty, row); }
inline void Texts_ConstructCopy(Row<Text>* row, const Row<Text>* from) { return Same<void>(containers::StringVector_ConstructCopy, row, from); }
inline void Texts_Free(Row<Text>* row) { return Same<void>(containers::StringVector_Destruct, row); }
inline void Texts_AddLast(Row<Text>* row, const Text* text) { return Same<void>(containers::StringVector_AddLast, row, text); }
struct TextPlace { void* owner; Text* text; };
inline void Texts_Remove(Row<Text>* row, TextPlace* after, void* owner, Text* text) { pvzre::containers::StringVector_EraseOne(reinterpret_cast<containers::StringVector*>(row), reinterpret_cast<containers::StringVectorPlace*>(after), containers::PlaceAt<containers::StringVectorPlace>(owner, text)); }

inline bool IsSame(const Text& a, const Text& b) { return a.size == b.size && std::memcmp(LettersOf(a), LettersOf(b), a.size) == 0; }
inline const Text* FindText(const Row<Text>& row, const Text& text) {  // or the end
    const Text* place = row.first;
    while (place != row.behind && !IsSame(*place, text)) ++place;
    return place;
}
CharData* CharData_Construct(CharData* data);
void CharData_Destruct(CharData* data);
CharData* FontLayer_GetCharData(FontLayer* layer, char letter);
FontLayer* FontLayer_ConstructCopy(FontLayer* layer, const FontLayer* from);
FontLayer* FontLayer_Construct(FontLayer* layer, FontData* data);
void FontLayer_Destruct(FontLayer* layer);

ImageFont* ImageFont_Construct(ImageFont* font);
FontData* FontData_Construct(FontData* data);
bool FontData_DataToLayer(FontData* data, const Element* element, FontLayer** layer);
bool FontData_GetColorFromElement(FontData* data, const Element* element, Colour* colour);
FontData* FontData_Ref(FontData* data);
void FontData_DeRef(FontData* data);
bool FontData_Load(FontData* data, void* program, const Text* file);
bool FontData_LoadLegacy(FontData* data, Image* picture, const Text* file);
FontLayer* FontData_AddLayer(FontData* data, const FontLayer* like);
bool FontData_NameLayer(FontData* data, FontLayer* layer, const Text& name);

ActiveFontLayer* ActiveFontLayer_Construct(ActiveFontLayer* active);
void ActiveFontLayer_Destruct(ActiveFontLayer* active);

void ImageFont_GenerateActiveFontLayers(ImageFont* font);
std::uint8_t ImageFont_GetMappedChar(const ImageFont* font, char letter);
}  // namespace pvzre::graphics
