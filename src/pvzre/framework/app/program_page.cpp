// A page for the browser out of a file with gaps: written into a new file of the folder temp and opened (re/framework_base.md).
#include "framework/tables/program_table.h"
#include "framework/app/page_files.h"
#include "framework/app/program_shared.h"
#include "framework/library.h"
#include "framework/misc/text_print.h"

namespace pvzre {
using namespace misc;
using namespace windows;
Text* File_GetFullPath(Text* result, const Text* path);
Text* String_Evaluate(Text* result, const Text* text, const TextMap* values);
namespace {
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
    PageReader from(Letters(*path));
    if (!from.IsOpen()) return false;
    DeleteOldPages();
    Library_MakeFolder("temp");
    LocalText page([](Text* t) { Text_Format(t, "temp\\tpl%04d.html", Library_Random() % kNumbers); });
    PageWriter to(Letters(page));
    if (!to.IsOpen()) return false;
    while (!from.AtEnd()) {
        char line[kLongestLine];
        from.ReadLine(line, kLongestLine);
        LocalText filled([&](Text* t) {
            LocalText gaps(line);
            String_Evaluate(t, &gaps, values);
        });
        to.WriteLine(Letters(filled));
    }
    LocalText whole([&page](Text* t) { File_GetFullPath(t, &page); });
    return CallVirtual(program, &ProgramTable::ShowOpeningBrowser, &whole, false);
}
REPLACE(0x6396F0, 8, SexyApp_OpenHtmlTemplate, ecx, s0, s1)
}  // namespace pvzre
