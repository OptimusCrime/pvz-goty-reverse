// Fonts in the memory shared with other games (re/framework_fonts.md). The game switches that off at its start.
#include "framework/containers/container_functions.h"
#include "framework/graphics/font_shared.h"
#include "framework/library.h"
#include "framework/misc/shared_cache.h"

namespace pvzre {
Text* String_CopyForward(Text* result, const Text* text);
}
namespace pvzre::graphics {
using misc::EntryReader;
using misc::EntryWriter;
using misc::LocalText;
namespace {
struct LetterPair { char from, to; };
struct LetterNumber { char letter; int number; };
inline void Mapped_Add(FontData::LetterMap* map, TreeAdded<FontData::LetterMap::Node>* added, const LetterPair* pair) { return Same<void>(containers::LetterMap_Add, map, added, pair); }
inline void Kerning_Add(Tree<char, int>* map, TreeAdded<Tree<char, int>::Node>* added, const LetterNumber* distance) { return Same<void>(containers::KerningMap_Add, map, added, distance); }
inline void CharData_ConstructCopy(CharData* data, const CharData* from) { return Same<void>(containers::CharData_Copy, data, from); }
inline void Letters_Add(CharMap* map, TreeAdded<CharMap::Node>* added, const NamedChar* letter) { return Same<void>(containers::CharDataMap_Add, map, added, letter); }

constexpr const char* kKind = "ImageFontAscii:";
constexpr const char* kKindOfRequest = "ImageFont2:";
constexpr const char* kNoVariant = "";

// Takes what a writer takes, and only counts it.
class EntrySize {
public:
    void Words(const Text& text) { bytes_ += static_cast<int>(sizeof(int) + text.size); }
    void Path(const Text& path) { Words(path); }
    template <class... Values> void Write(const Values&... values) { bytes_ += static_cast<int>((sizeof values + ...)); }
    template <class Value> void Pairs(const Tree<char, Value>& pairs) {
        Write(pairs.count);
        bytes_ += pairs.count * static_cast<int>(sizeof(char) + sizeof(Value));
    }
    int Bytes() const { return bytes_; }
private:
    int bytes_ = 0;
};
class FontWriter : public EntryWriter {
public:
    using EntryWriter::EntryWriter;
    void Path(const Text& path) {
        const LocalText copy([&](Text* t) { String_CopyForPath(t, &path); });
        Words(copy);
    }
    template <class Value> void Pairs(const Tree<char, Value>& pairs) {
        Write(pairs.count);
        for (const auto& pair : pairs) Write(pair.key, pair.value);
    }
};

template <class Out> void PutTexts(Out& out, const Row<Text>& texts) {
    const int count = texts.Count();
    out.Write(count);
    for (int i = 0; i < count; ++i) out.Words(texts.first[i]);
}
template <class Out> void PutLetter(Out& out, char letter, const CharData& data) {
    out.Write(letter, data.image, data.x, data.y);
    out.Pairs(data.kerning);
    out.Write(data.width, data.order);
}
template <class Out> void PutLayer(Out& out, const FontLayer& layer) {
    out.Words(layer.name);
    PutTexts(out, layer.requiredTags);
    PutTexts(out, layer.excludedTags);
    out.Write(layer.letters.count);
    for (const auto& letter : layer.letters) PutLetter(out, letter.key, letter.value);
    out.Write(layer.factor, layer.addition);
    out.Words(layer.pictureName);
    out.Write(layer.mode, layer.x, layer.y, layer.spacing, layer.minPoint, layer.maxPoint, layer.pointSize, layer.ascent, layer.ascentPadding, layer.height, layer.defaultHeight, layer.lineSpacingOffset, layer.order);
}
// The whole entry, for the size as for the content.
template <class Out> void PutFont(Out& out, const ImageFont& font) {
    const FontData& data = *font.data;
    out.Write(font.ascent, font.ascentPadding, font.height, font.lineSpacingOffset, data.loaded, data.defaultPointSize);
    out.Pairs(data.mapped);
    out.Write(data.layers.count);
    for (const auto* node = data.layers.First(); node != data.layers.end; node = node->next) PutLayer(out, node->value);
    out.Words(data.file);
    out.Path(data.errorHeading);
    out.Write(font.pointSize);
    PutTexts(out, font.tags);
    out.Write(font.scale, font.whitePictures, font.allLayers);
}

void ReadTexts(EntryReader& from, Row<Text>* texts) {
    const int count = from.Number();
    for (int i = 0; i < count; ++i) {
        LocalText text;
        from.Words(&text);
        Texts_AddLast(texts, &text);
    }
}
struct LocalCharData : CharData {
    LocalCharData() { CharData_Construct(this); }
    ~LocalCharData() { CharData_Destruct(this); }
    LocalCharData(const LocalCharData&) = delete; LocalCharData& operator=(const LocalCharData&) = delete;
};
void ReadLetter(EntryReader& from, CharMap* letters) {
    char letter;
    from.Read(letter);
    LocalCharData data;
    from.Read(data.image, data.x, data.y);
    const int pairs = from.Number();
    for (int i = 0; i < pairs; ++i) {
        LetterNumber distance{};  // the bytes behind the letter are copied, too
        from.Read(distance.letter, distance.number);
        TreeAdded<Tree<char, int>::Node> added;
        Kerning_Add(&data.kerning, &added, &distance);
    }
    from.Read(data.width, data.order);
    NamedChar named{};
    named.letter = letter;
    CharData_ConstructCopy(&named.data, &data);
    TreeAdded<CharMap::Node> added;
    Letters_Add(letters, &added, &named);
    CharData_Destruct(&named.data);
}
void ReadPicture(EntryReader& from, FontLayer* layer) {
    constexpr int kProgramGetPicture = 0x10C;
    from.Words(&layer->pictureName);
    const LocalText variant(kNoVariant);
    SharedImageRef picture;
    bool* const isNew = nullptr;  // nobody asks
    CallVirtual<void*>(g_newRecordsApp, kProgramGetPicture, &picture, static_cast<const Text*>(&layer->pictureName), static_cast<const Text*>(&variant), isNew);
    SharedImageRef_Assign(&layer->picture, &picture);
    SharedImageRef_Destruct(&picture);
}
void ReadLayer(EntryReader& from, FontData* data) {
    FontLayer* const layer = FontData_AddLayer(data, nullptr);
    from.Words(&layer->name);
    FontData_NameLayer(data, layer, layer->name);
    ReadTexts(from, &layer->requiredTags);
    ReadTexts(from, &layer->excludedTags);
    const int letters = from.Number();
    for (int i = 0; i < letters; ++i) ReadLetter(from, &layer->letters);
    from.Read(layer->factor, layer->addition);
    ReadPicture(from, layer);
    from.Read(layer->mode, layer->x, layer->y, layer->spacing, layer->minPoint, layer->maxPoint, layer->pointSize, layer->ascent, layer->ascentPadding, layer->height, layer->defaultHeight, layer->lineSpacingOffset, layer->order);
}
}  // namespace

// Nothing if the font is not there. The order is that of PutFont.
ImageFont* ImageFont_ReadFromCache(const Text* path, const Text* name) {
    std::uint8_t* entry;
    int size;
    {
        const LocalText kind([=](Text* t) { String_ConcatLetters(t, kKind, name); });
        if (!SharedCache_OpenRead(g_sharedCache, path, &kind, &entry, &size)) return nullptr;
    }
    ImageFont* const font = ImageFont_Construct(static_cast<ImageFont*>(Library_New(sizeof(ImageFont))));
    FontData* const data = font->data;
    EntryReader from(entry);
    from.Read(font->ascent, font->ascentPadding, font->height, font->lineSpacingOffset);
    data->program = g_newRecordsApp;
    from.Read(data->loaded, data->defaultPointSize);
    const int mapped = from.Number();
    for (int i = 0; i < mapped; ++i) {
        LetterPair pair;
        from.Read(pair.from, pair.to);
        TreeAdded<FontData::LetterMap::Node> added;
        Mapped_Add(&data->mapped, &added, &pair);
    }
    const int layers = from.Number();
    for (int i = 0; i < layers; ++i) ReadLayer(from, data);
    from.Words(&data->file);
    LocalText heading;
    from.Words(&heading);
    {
        const LocalText copy([&](Text* t) { String_CopyForward(t, &heading); });
        String_AssignString(&data->errorHeading, &copy);
    }
    from.Read(font->pointSize);
    ReadTexts(from, &font->tags);
    from.Read(font->scale, font->whitePictures, font->allLayers);
    font->activeValid = false;
    SharedCache_CloseRead(g_sharedCache, entry);
    return font;
}
REPLACE(0x5AA750, 0, ImageFont_ReadFromCache, s0, s1)

void ImageFont_WriteToCache(const ImageFont* font, const Text* path, const Text* name) {
    if (!SharedCache_IsConnected(g_sharedCache)) return;
    EntrySize size;
    PutFont(size, *font);
    std::uint8_t* entry;
    {
        const LocalText kind([=](Text* t) { String_ConcatLetters(t, kKind, name); });
        entry = SharedCache_OpenWrite(g_sharedCache, path, &kind, size.Bytes());
    }
    if (!entry) return;
    FontWriter to(entry);
    PutFont(to, *font);
    SharedCache_Announce(g_sharedCache, entry);
    SharedCache_CloseWrite(g_sharedCache, entry);
    const LocalText kind([=](Text* t) { String_ConcatLetters(t, kKindOfRequest, name); });
    SharedCache_SendRequest(g_sharedCache, path, &kind, path);
}
REPLACE_VOID(0x5AB190, 8, ImageFont_WriteToCache, ecx, s0, s1)
}  // namespace pvzre::graphics
