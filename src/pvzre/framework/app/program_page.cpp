// A page for the browser out of a file with gaps: written into a new file of the folder temp and opened (re/framework_base.md).
#include "framework/app/program_shared.h"

namespace pvzre {
using namespace misc;
using namespace windows;
Text* File_GetFullPath(Text* result, const Text* path);
Text* String_Evaluate(Text* result, const Text* text, const TextMap* values);
namespace {
struct Stream;
ORIGINAL(0x5E3F50, Stream*, Stream_Open, (Stream* stream, const char* path, int mode, int sharing, int alsoCommon), STACK(4) STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x5E40F0, void, Stream_Destruct, (void* common), REG(ecx, 0))
ORIGINAL(0x5E2090, void, Common_Destruct, (void* common), REG(ecx, 0))
ORIGINAL(0x5F2270, char, Common_Letter, (void* common, char letter), STACK(1) REG(ecx, 0))
ORIGINAL(0x6171C0, void*, Stream_ReadLine, (Stream* stream, char* room, int size, char end), STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x5F2A60, void*, Output_Write, (void* output, const char* letters), STACK(1) STACK(0))
ORIGINAL(0x5E1DA0, void*, Output_WriteLetter, (void* output, char letter), STACK(1) REG(ecx, 0))
ORIGINAL(0x5E1FA0, void*, Output_Flush, (void* output), REG(ecx, 0))
ORIGINAL(0x607010, Text*, Text_FormatNumber, (Text* result, const char* pattern, int number), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6A6543, int, Library_MakeFolder, (const char* path), STACK(0))
ORIGINAL(0x6A20FD, int, Library_Random, (), )

// The library's stream for reading and writing a file.
enum class Opened : int { Reading = 1, Writing = 2 };
struct Stream {
    union { alignas(4) char room[0x90];
        const int* parts;  // the second number says where the common part is
        AT(0x8, char, output);  AT(0x58, void*, file);  AT(0x5C, char, common);
    };
    Stream(const char* path, Opened mode) {
        constexpr int kAnyoneMayUseIt = 0x40;
        Stream_Open(this, path, static_cast<int>(mode), kAnyoneMayUseIt, 1);
    }
    Stream(const Stream&) = delete; Stream& operator=(const Stream&) = delete;
    ~Stream() {
        Stream_Destruct(&common);
        Common_Destruct(&common);
    }
    char* Common() { return room + parts[1]; }
    bool AtEnd() {
        constexpr int kState = 8, kEnd = 1;
        return *reinterpret_cast<const int*>(Common() + kState) & kEnd;
    }
};
static_assert(sizeof(Stream) == 0x90);

// Slip of the original: Windows says -1 when nothing was found, not 0; then a file without a proper name is deleted.
void DeleteOldPages() {
    FoundFile found;
    const Handle search = Call<Handle>(kFindFirst, "temp\\tpl*.html", &found);
    if (!search) return;
    do {
        LocalText path([&found](Text* t) {
            LocalText folder("temp\\");
            String_Concat(t, &folder, found.name);
        });
        Call<int>(kDeleteFile, Letters(path));
    } while (Call<int>(kFindNext, search, &found));
    Call<int>(kFindClose, search);
}
}  // namespace

bool SexyApp_OpenHtmlTemplate(Program* program, const Text* path, const TextMap* values) {
    constexpr int kLongestLine = 0x1000, kNumbers = 10000;
    Stream from(Letters(*path), Opened::Reading);
    if (!from.file) return false;
    DeleteOldPages();
    Library_MakeFolder("temp");
    LocalText page([](Text* t) { Text_FormatNumber(t, "temp\\tpl%04d.html", Library_Random() % kNumbers); });
    Stream to(Letters(page), Opened::Writing);
    if (!to.file) return false;
    while (!from.AtEnd()) {
        char line[kLongestLine];
        Stream_ReadLine(&from, line, kLongestLine, Common_Letter(from.Common(), '\n'));
        LocalText filled([&](Text* t) {
            LocalText gaps(line);
            String_Evaluate(t, &gaps, values);
        });
        void* const output = Output_Write(&to.output, Letters(filled));
        Output_WriteLetter(output, '\n');
        Output_Flush(output);
    }
    LocalText whole([&page](Text* t) { File_GetFullPath(t, &page); });
    return CallVirtual<bool>(program, slot::OpenPage + 4, static_cast<Text*>(&whole), false);
}
REPLACE(0x6396F0, 8, SexyApp_OpenHtmlTemplate, ecx, s0, s1)
}  // namespace pvzre
