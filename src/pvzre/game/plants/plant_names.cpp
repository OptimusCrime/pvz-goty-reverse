// What a plant is called: looked up in the game's own texts by the name of its kind.
#include "game/plants/plant_parts.h"

namespace pvzre {
ORIGINAL(0x69FD0A, void, FreeBlock, (void* block), STACK(0))
ORIGINAL(0x405A10, void, String_AssignPart, (Text* text, const Text* from, int start, int length), STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x405DD0, void, String_AssignLetters, (Text* text, const char* letters, int length), STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x607010, Text*, Text_FormatWord, (Text* result, const char* pattern, const char* word), STACK(2) STACK(1) STACK(0))
Text* Text_Lookup(Text* result, const Text* text);
Text* Text_Translate(Text* result, const char* name);
Text* Text_ReplaceName(Text* result, const Text* in, const char* name, const Text* by);

namespace {
// A text that the original makes in place; it is given back at the end.
struct OwnedText : Text { OwnedText() { capacity = 0; } ~OwnedText() { if (capacity >= 16) FreeBlock(elsewhere); } };
void MakeEmpty(Text* text) { text->capacity = 15; text->size = 0; text->inside[0] = 0; }
const char* LettersOf(const Text& text) { return text.capacity >= 16 ? text.elsewhere : text.inside; }
// Patterns and names in the original's data.
const char* const kNamePattern = reinterpret_cast<const char*>(0x6EB498);
const char* const kToolTipPattern = reinterpret_cast<const char*>(0x6F2D44);
const char* const kImitatedText = reinterpret_cast<const char*>(0x6F2D30);
const char* const kPlantMark = reinterpret_cast<const char*>(0x6F2D28);

void LookUp(Text* result, Text* key, const char* pattern, PlantKind type) {
    Text_FormatWord(key, pattern, g_plantRows[static_cast<int>(type)].name);
    Text_Lookup(result, key);
}
}  // namespace

// The one that imitates is called after what it imitates.
Text* Plant_Name(Text* result, PlantKind type, PlantKind copied) {
    OwnedText key, name;  // the order in which texts are given back is the original's
    LookUp(&name, &key, kNamePattern, type);
    if (type == PlantKind::Imitater && copied != PlantKind::None) {
        OwnedText foundKey, found, whole;
        LookUp(&found, &foundKey, kNamePattern, copied);
        {
            OwnedText other, words;
            const char* letters = LettersOf(found);
            int length = 0;
            while (letters[length]) ++length;
            MakeEmpty(&other);
            String_AssignLetters(&other, letters, length);
            Text_ReplaceName(&whole, Text_Translate(&words, kImitatedText), kPlantMark, &other);
        }
        MakeEmpty(result);
        String_AssignPart(result, &whole, 0, -1);
    } else {
        MakeEmpty(result);
        String_AssignPart(result, &name, 0, -1);
    }
    return result;
}
REPLACE(0x46E0A0, 0, Plant_Name, s0, ecx, s1)

Text* Plant_ToolTipText(Text* result, PlantKind type) {
    OwnedText key;
    LookUp(result, &key, kToolTipPattern, type);
    return result;
}
REPLACE(0x46E320, 0, Plant_ToolTipText, ecx, s0)
}  // namespace pvzre
