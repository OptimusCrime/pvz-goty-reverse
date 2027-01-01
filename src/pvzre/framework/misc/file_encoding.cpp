// Letters read one by one from files of different encodings, with letters put back in front (re/framework_app.md).
#include "framework/containers/container_functions.h"
#include "game_data.h"
#include "framework/library.h"
#include "framework/misc/file_shared.h"
#include "framework/misc/pack_shared.h"
#include "framework/tables/our_file_tables.h"

namespace pvzre {
using namespace misc;
PackFile* PakFileXml_Open(const char* path, const char* mode);
int PakFileXml_Close(PackFile* file);
int PakFileXml_Seek(PackFile* file, int distance, int origin);
int PakFileXml_Tell(PackFile* file);
int PakFileXml_Read(void* room, int size, int count, PackFile* file);
int PakFileXml_ReadChar(PackFile* file);
int PakFileXml_UnreadChar(int letter, PackFile* file);
int PakFileXml_AtEnd(PackFile* file);
bool EncodingParser_ReadAsciiChar(EncodingParser* parser, char16_t* letter, bool*);
bool EncodingParser_ReadUtf8Char(EncodingParser* parser, char16_t* letter, bool* wrong);
bool EncodingParser_ReadUtf16Char(EncodingParser* parser, char16_t* letter, bool* wrong);
bool EncodingParser_ReadUtf16LittleChar(EncodingParser* parser, char16_t*, bool* wrong);
bool EncodingParser_ReadUtf16BigChar(EncodingParser* parser, char16_t*, bool* wrong);
namespace {
// The reader that a file has, as the original keeps it: by its address.
inline const std::uintptr_t kReadAscii = PLACE_OF(0x612F80, EncodingParser_ReadAsciiChar), kReadUtf8 = PLACE_OF(0x612FD0, EncodingParser_ReadUtf8Char), kReadUtf16 = PLACE_OF(0x6132B0, EncodingParser_ReadUtf16Char),
                            kReadUtf16Little = PLACE_OF(0x613440, EncodingParser_ReadUtf16LittleChar), kReadUtf16Big = PLACE_OF(0x613510, EncodingParser_ReadUtf16BigChar);
void SetReader(EncodingParser* parser, std::uintptr_t reader) { parser->read = reinterpret_cast<void*>(reader); }
bool Reads(const EncodingParser* parser, std::uintptr_t reader) { return parser->read == reinterpret_cast<void*>(reader); }
bool ReadLetter(EncodingParser* parser, char16_t* letter, bool* wrong) {
    if (Reads(parser, kReadAscii)) return EncodingParser_ReadAsciiChar(parser, letter, wrong);
    if (Reads(parser, kReadUtf16)) return EncodingParser_ReadUtf16Char(parser, letter, wrong);
    if (Reads(parser, kReadUtf16Little)) return EncodingParser_ReadUtf16LittleChar(parser, letter, wrong);
    if (Reads(parser, kReadUtf16Big)) return EncodingParser_ReadUtf16BigChar(parser, letter, wrong);
    return EncodingParser_ReadUtf8Char(parser, letter, wrong);
}

constexpr char16_t kMark = 0xFEFF, kMarkTurned = 0xFFFE;
constexpr int kHalfMask = 0xFC00, kFirstHalf = 0xD800, kSecondHalf = 0xDC00, kHalfBits = 0x3FF;
inline void Letters_Construct(Row<char16_t>* row) { return Same<void>(containers::LetterVector_Construct, row); }
inline void Letters_Free(Row<char16_t>* row) { return Same<void>(containers::LetterVector_Free, row); }
inline void Letters_Resize(Row<char16_t>* row, int count, char16_t fill) { return Same<void>(containers::LetterVector_Resize, row, count, fill); }
inline void Letters_Add(Row<char16_t>* row, const char16_t* letter) { return Same<void>(containers::LetterVector_AddLast, row, letter); }

char16_t Turned(char16_t letter) { return static_cast<char16_t>(letter << 8 | letter >> 8); }
bool ReadWord(EncodingParser* parser, char16_t* word) {
    *word = 0;
    return PakFileXml_Read(word, sizeof(char16_t), 1, parser->file) == 1;
}
char16_t Joined(char16_t first, char16_t second) {  // cut to the lower half: letters above ffff come out as others
    return static_cast<char16_t>(((first & kHalfBits) << 10 | (second & kHalfBits)) + 0x10000);
}
}  // namespace

EncodingParser* EncodingParser_Construct(EncodingParser* parser) {
    parser->table = kEncodingParserTable;
    Letters_Construct(&parser->ahead);
    parser->file = nullptr;
    SetReader(parser, kReadUtf8);
    parser->encodingGiven = parser->atStart = parser->bytesTurned = false;
    return parser;
}
REPLACE(0x612DB0, 0, EncodingParser_Construct, ecx)
void EncodingParser_Destruct(EncodingParser* parser) {
    parser->table = kEncodingParserTable;
    if (parser->file) PakFileXml_Close(parser->file);
    Letters_Free(&parser->ahead);
    Library_Delete(parser->ahead.owner);
}
REPLACE_VOID(0x612E50, 0, EncodingParser_Destruct, ecx)
EncodingParser* EncodingParser_Delete(EncodingParser* parser, int flags) {
    EncodingParser_Destruct(parser);
    if (flags & 1) Library_Delete(parser);
    return parser;
}
REPLACE(0x612E20, 4, EncodingParser_Delete, ecx, s0)

void EncodingParser_SetEncoding(EncodingParser* parser, Encoding encoding) {
    switch (encoding) {
        case Encoding::Ascii: SetReader(parser, kReadAscii); break;
        case Encoding::Utf8: SetReader(parser, kReadUtf8); break;
        case Encoding::Utf16: SetReader(parser, kReadUtf16); break;
        case Encoding::Utf16Little: SetReader(parser, kReadUtf16Little); break;
        case Encoding::Utf16Big: SetReader(parser, kReadUtf16Big); break;
        default: return;
    }
    parser->encodingGiven = true;
}
REPLACE_VOID(0x612EE0, 4, EncodingParser_SetEncoding, ecx, s0)

// Each reader says whether it has read a letter; wrong tells a faulty letter from the end of the file.
bool EncodingParser_ReadAsciiChar(EncodingParser* parser, char16_t* letter, bool*) {
    std::uint8_t byte = 0;
    if (PakFileXml_Read(&byte, 1, 1, parser->file) != 1) return false;
    *letter = byte;
    return true;
}
REPLACE(0x612F80, 8, EncodingParser_ReadAsciiChar, ecx, s0, s1)
bool EncodingParser_ReadUtf8Char(EncodingParser* parser, char16_t* letter, bool* wrong) {
    *wrong = true;
    std::uint8_t byte = 0;
    if (PakFileXml_Read(&byte, 1, 1, parser->file) != 1) {
        *wrong = false;
        return false;
    }
    Utf8Letter reader;
    if (!reader.Start(byte)) return false;
    while (reader.more > 0)
        if (PakFileXml_Read(&byte, 1, 1, parser->file) != 1 || !reader.Add(byte)) return false;
    if (!reader.IsGood()) return false;
    if (reader.code == kMark && parser->atStart) {
        parser->atStart = false;
        return EncodingParser_ReadUtf8Char(parser, letter, wrong);
    }
    *letter = static_cast<char16_t>(reader.code);
    *wrong = false;
    return true;
}
REPLACE(0x612FD0, 8, EncodingParser_ReadUtf8Char, ecx, s0, s1)
// The mark at the start of the file says which way round the bytes are.
bool EncodingParser_ReadUtf16Char(EncodingParser* parser, char16_t* letter, bool* wrong) {
    char16_t word, second;
    if (!ReadWord(parser, &word)) return false;
    if (parser->atStart) {
        parser->atStart = false;
        if (word == kMark || word == kMarkTurned) {
            parser->bytesTurned = word == kMarkTurned;
            return EncodingParser_ReadUtf16Char(parser, letter, wrong);
        }
    }
    if (parser->bytesTurned) word = Turned(word);
    if ((word & kHalfMask) == kFirstHalf) {
        *wrong = true;
        if (!ReadWord(parser, &second)) return false;
        if (parser->bytesTurned) second = Turned(second);
        if ((second & kHalfMask) != kSecondHalf) return false;
        *letter = Joined(word, second);
    } else *letter = word;
    *wrong = false;
    return true;
}
REPLACE(0x6132B0, 8, EncodingParser_ReadUtf16Char, ecx, s0, s1)
// Slips of the original in these two: the letter that was read is never handed over, and the first half of a pair is taken for its second, so a pair is always wrong.
namespace {
bool ReadWithoutLetter(EncodingParser* parser, bool turned, bool* wrong) {
    char16_t word, second;
    if (!ReadWord(parser, &word)) return false;
    if (turned) word = Turned(word);
    *wrong = (word & kHalfMask) == kFirstHalf;
    if (*wrong) ReadWord(parser, &second);
    return !*wrong;
}
}  // namespace
bool EncodingParser_ReadUtf16LittleChar(EncodingParser* parser, char16_t*, bool* wrong) { return ReadWithoutLetter(parser, false, wrong); }
REPLACE(0x613440, 8, EncodingParser_ReadUtf16LittleChar, ecx, s0, s1)
bool EncodingParser_ReadUtf16BigChar(EncodingParser* parser, char16_t*, bool* wrong) { return ReadWithoutLetter(parser, true, wrong); }
REPLACE(0x613510, 8, EncodingParser_ReadUtf16BigChar, ecx, s0, s1)

// Without a given encoding the first bytes decide: a mark of UTF-16 or UTF-8, else plain letters.
bool EncodingParser_OpenFile(EncodingParser* parser, const Text* path) {
    PackFile* const file = parser->file = PakFileXml_Open(Letters(*path), "r");
    if (!file) return false;
    if (!parser->encodingGiven) {
        PakFileXml_Seek(file, 0, kFromEnd);
        const int size = PakFileXml_Tell(file);
        PakFileXml_Seek(file, 0, kFromStart);
        SetReader(parser, kReadAscii);
        if (size >= 2) {
            const int first = PakFileXml_ReadChar(file), second = PakFileXml_ReadChar(file);
            if ((first == 0xFF && second == 0xFE) || (first == 0xFE && second == 0xFF)) SetReader(parser, kReadUtf16);
            PakFileXml_UnreadChar(second, file);
            PakFileXml_UnreadChar(first, file);
        }
        if (Reads(parser, kReadAscii) && size >= 3) {
            const int first = PakFileXml_ReadChar(file), second = PakFileXml_ReadChar(file), third = PakFileXml_ReadChar(file);
            if (first == 0xEF && second == 0xBB && third == 0xBF) SetReader(parser, kReadUtf8);
            PakFileXml_UnreadChar(third, file);
            PakFileXml_UnreadChar(second, file);
            PakFileXml_UnreadChar(first, file);
        }
    }
    parser->atStart = true;
    return true;
}
REPLACE(0x613610, 4, EncodingParser_OpenFile, ecx, s0)
bool EncodingParser_CloseFile(EncodingParser* parser) {
    if (!parser->file) return false;
    PakFileXml_Close(parser->file);
    parser->file = nullptr;
    return true;
}
REPLACE(0x6137E0, 0, EncodingParser_CloseFile, ecx)
bool EncodingParser_AtEnd(EncodingParser* parser) {
    if (parser->ahead.Count() != 0) return false;
    return !parser->file || PakFileXml_AtEnd(parser->file) != 0;
}
REPLACE(0x613820, 0, EncodingParser_AtEnd, ecx)

void EncodingParser_SetStringSource(EncodingParser* parser, const WideText* text) {
    const int length = Length(*text);
    Letters_Resize(&parser->ahead, length, 0);
    for (int i = 0; i < length; ++i) parser->ahead.first[i] = Letters(*text)[length - i - 1];
}
REPLACE_VOID(0x613870, 4, EncodingParser_SetStringSource, ecx, s0)
LetterResult EncodingParser_GetChar(EncodingParser* parser, char16_t* maybeLetter) {
    if (!maybeLetter) return LetterResult::End;
    if (parser->ahead.Count() != 0) {
        *maybeLetter = *--parser->ahead.behind;
        return LetterResult::Good;
    }
    if (!parser->file || PakFileXml_AtEnd(parser->file)) return LetterResult::Failed;
    bool wrong = false;
    if (ReadLetter(parser, maybeLetter, &wrong)) return LetterResult::Good;
    return wrong ? LetterResult::Wrong : LetterResult::Failed;
}
REPLACE(0x613950, 4, EncodingParser_GetChar, ecx, s0)

bool EncodingParser_PutChar(EncodingParser* parser, const char16_t* letter) {
    Letters_Add(&parser->ahead, letter);
    return true;
}
REPLACE(0x613A10, 4, EncodingParser_PutChar, ecx, s0)
bool EncodingParser_PutString(EncodingParser* parser, const WideText* text) {
    const int before = parser->ahead.Count(), length = Length(*text);
    Letters_Resize(&parser->ahead, before + length, 0);
    for (int i = 0; i < length; ++i) parser->ahead.first[before + i] = Letters(*text)[length - i - 1];
    return true;
}
REPLACE(0x613A40, 4, EncodingParser_PutString, ecx, s0)
}  // namespace pvzre
