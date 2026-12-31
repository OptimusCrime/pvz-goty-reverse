// Words that do something when they are typed: they are kept as the codes of their keys (re/app_life.md).
#include "framework/library.h"
#include "game/app/app_originals.h"

namespace pvzre {
int Key_GetCodeFromName(const Text* name);

namespace {
char LowerLetter(char letter) { return letter >= 'A' && letter <= 'Z' ? static_cast<char>(letter + ('a' - 'A')) : letter; }
void FreeLetters(Text& text) {
    if (text.capacity >= sizeof text.inside) Library_Delete(text.elsewhere);
    text.capacity = sizeof text.inside - 1;
    text.size = 0;
    text.inside[0] = 0;
}
}  // namespace

void Input_AddKey(Text* keys, char letter) {
    const char name[] = {LowerLetter(letter), 0};
    OwnText key("");
    key.inside[0] = name[0];
    key.inside[1] = 0;
    key.size = 1;
    String_AppendRepeated(keys, 1, static_cast<char>(Key_GetCodeFromName(&key)));
}
REPLACE_VOID(0x52AD80, 8, Input_AddKey, s0, s1)

void Input_AddWord(TypedWord* typed, const Text* word) {
    for (int i = 0; i < static_cast<int>(word->size); ++i) Input_AddKey(&typed->word, Letters(word)[i]);
}
REPLACE_VOID(0x52AD40, 0, Input_AddWord, ebx, edi)

TypedWord* Input_ConstructWord(TypedWord* typed, const Text* word) {
    for (Text* text : {&typed->word, &typed->typed}) {
        text->capacity = sizeof text->inside - 1;
        text->size = 0;
        text->inside[0] = 0;
    }
    Input_AddWord(typed, word);
    return typed;
}
REPLACE(0x52ACE0, 4, Input_ConstructWord, s0, edi)

TypedWord* Input_DeleteWord(TypedWord* typed) {
    FreeLetters(typed->typed);
    FreeLetters(typed->word);
    Library_Delete(typed);
    return typed;
}
REPLACE(0x453E30, 0, Input_DeleteWord, esi)
}  // namespace pvzre
