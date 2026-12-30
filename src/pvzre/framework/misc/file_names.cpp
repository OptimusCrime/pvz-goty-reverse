// Names of files and folders: taking them apart and putting them together (re/framework_app.md).
#include "framework/misc/text_shared.h"

namespace pvzre {
using namespace misc;
namespace {
int LastSlash(const Text& path) {
    const int back = LastIndexOf(path, '\\'), forward = LastIndexOf(path, '/');
    return back > forward ? back : forward;
}
int FirstSlash(const Text& path) {
    const int back = IndexOf(path, '\\'), forward = IndexOf(path, '/');
    return back == kNotFound || (forward != kNotFound && forward < back) ? forward : back;
}
bool HasDrive(const Text& path) { return Length(path) >= 2 && Letters(path)[1] == ':'; }
bool EndsWithSlash(const Text& path) { return Length(path) > 0 && IsSlash(Letters(path)[Length(path) - 1]); }
}  // namespace

Text* File_GetFileNameHelper(Text* result, const Text* path, bool withoutEnding) {
    const int slash = LastSlash(*path);
    if (withoutEnding) {
        const int dot = LastIndexOf(*path, '.');
        if (dot > slash) return String_Part(result, path, slash + 1, dot - slash - 1);
    }
    return slash == kNotFound ? String_Copy(result, path) : String_Part(result, path, slash + 1, kWhole);
}
REPLACE(0x626270, 0, File_GetFileNameHelper, s0, s1, s2)
Text* File_GetFileName(Text* result, const Text* path, bool withoutEnding) { return File_GetFileNameHelper(result, path, withoutEnding); }
REPLACE(0x606C70, 0, File_GetFileName, s0, s1, s2)

Text* File_GetFolderHelper(Text* result, const Text* path, bool withSlash) {
    const int slash = LastSlash(*path);
    if (slash == kNotFound) return String_FromC(result, "");
    return String_Part(result, path, 0, withSlash ? slash + 1 : slash);
}
REPLACE(0x626390, 0, File_GetFolderHelper, s0, s1, s2)
Text* File_GetFolder(Text* result, const Text* path, bool withSlash) { return File_GetFolderHelper(result, path, withSlash); }
REPLACE(0x606CA0, 0, File_GetFolder, s0, s1, s2)

Text* File_RemoveTrailingSlash(Text* result, const Text* path) {
    return EndsWithSlash(*path) ? String_Part(result, path, 0, Length(*path) - 1) : String_Copy(result, path);
}
REPLACE(0x606CD0, 0, File_RemoveTrailingSlash, s0, s1)

Text* File_AddTrailingSlash(Text* result, const Text* path, bool backwards) {
    if (Length(*path) == 0) return String_FromC(result, "");
    return EndsWithSlash(*path) ? String_Copy(result, path) : String_ConcatLetter(result, path, backwards ? '\\' : '/');
}
REPLACE(0x606D60, 0, File_AddTrailingSlash, s0, s1, s2)

// A path seen from a folder, with .. and . worked in at its start. Slashes come out of one kind: backwards if either text has one.
Text* File_GetPathFromHelper(Text* result, const Text* path, const Text* folder) {
    LocalText drive;
    LocalText from(folder);
    if (HasDrive(*path)) return String_Copy(result, path);
    const char slash = IndexOf(*path, '\\') != kNotFound || IndexOf(*folder, '\\') != kNotFound ? '\\' : '/';
    if (HasDrive(from)) {
        LocalText start([&](Text* t) { String_Part(t, &from, 0, 2); });
        String_AssignString(&drive, &start);
        String_Erase(&from, 0, 2);
    }
    if (Length(from) > 0 && !EndsWithSlash(from)) String_AddChar(&from, slash);
    LocalText rest(path);
    while (Length(from) != 0) {
        const int end = FirstSlash(rest);
        if (end == kNotFound) break;
        LocalText step([&](Text* t) { String_Part(t, &rest, 0, end); });
        String_Erase(&rest, 0, end + 1);
        if (Equal(step, "..")) {
            int start = Length(from) - 1;
            while (start > 0 && !IsSlash(Letters(from)[start - 1])) --start;
            LocalText last([&](Text* t) { String_Part(t, &from, start, Length(from) - start - 1); });
            if (Equal(last, "..")) {  // one more level up than there is
                String_AppendC(&from, "..");
                String_AddChar(&from, slash);
            } else String_Erase(&from, start, Length(from) - start);
        } else if (Equal(step, "")) {  // begins at the root
            String_SetRepeated(&from, 1, slash);
            break;
        } else if (!Equal(step, ".")) {
            LocalText joined([&](Text* t) { String_ConcatLetter(t, &step, slash); });
            String_AppendString(&from, &joined);
            break;
        }
    }
    {
        LocalText start([&](Text* t) { String_ConcatText(t, &drive, &from); });
        LocalText whole([&](Text* t) { String_ConcatText(t, &start, &rest); });
        String_AssignString(&from, &whole);
    }
    const char other = slash == '/' ? '\\' : '/';
    for (int i = 0; i < Length(from); ++i)
        if (Letters(from)[i] == other) Letters(from)[i] = slash;
    return String_Copy(result, &from);
}
REPLACE(0x625A70, 0, File_GetPathFromHelper, s0, s1, s2)
Text* File_GetPathFrom(Text* result, const Text* path, const Text* folder) { return File_GetPathFromHelper(result, path, folder); }
REPLACE(0x606670, 0, File_GetPathFrom, s0, s1, s2)

Text* File_GetFullPath(Text* result, const Text* path) {
    LocalText here([](Text* t) { File_GetCurrentFolder(t); });
    return File_GetPathFrom(result, path, &here);
}
REPLACE(0x6065E0, 0, File_GetFullPath, s0, s1)

// Paths need no change on Windows.
Text* String_CopyForPath(Text* result, const Text* text) { return String_Copy(result, text); }
REPLACE(0x605BF0, 0, String_CopyForPath, s0, s1)
Text* String_CopyForward(Text* result, const Text* text) { return String_CopyForPath(result, text); }
REPLACE(0x605C50, 0, String_CopyForward, s0, s1)
}  // namespace pvzre
