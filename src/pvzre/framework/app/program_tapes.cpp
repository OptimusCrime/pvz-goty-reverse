// The file of a recording, and what the command line says about recordings (re/framework_app.md).
#include "framework/tables/program_table.h"
#include "framework/containers/container_functions.h"
#include "framework/app/program_shared.h"
#include "framework/library.h"
#include "framework/misc/pack_shared.h"
#include "framework/misc/text_print.h"

namespace pvzre {
using namespace misc;
Text* AppData_GetFolder(Text* result);
Text* String_CopyForPath(Text* result, const Text* text);
bool Buffer_AtEnd(Buffer* buffer);
void Buffer_SeekFront(Buffer* buffer);
void Random_GlobalSeed(std::uint32_t seed);
struct Text; int SexyAppBase_RemoveOldDemos(const Text* start, int kept, bool removes);
namespace {
inline int Program_RemoveOldDemos(const Text* start, int kept, bool removes) { return Same<int>(SexyAppBase_RemoveOldDemos, start, kept, removes); }
struct Marker { Text name; int update; };  // a place in the recording with a name
inline void Markers_Insert(Ring<Marker>* markers, void* owner, RingNode<Marker>* before, const Marker* marker) { pvzre::containers::StringNumberList_Insert(reinterpret_cast<containers::StringNumberList*>(markers), containers::PlaceAt<containers::StringNumberList::Place>(owner, before), reinterpret_cast<const containers::StringNumberList::Value*>(marker)); }
constexpr std::uint32_t kMark = 0x42BEEF78;
constexpr int kVersion = 2, kWithMarkers = 2;
constexpr const char* kInvalid = "Invalid demo file.";

struct DiskFile {
    void* file;
    ~DiskFile() { Close(); }
    void Close() { if (file) Library_CloseFile(file); file = nullptr; }
    template <class T> void Write(const T& value) const { Library_WriteFile(&value, sizeof value, 1, file); }
    template <class T> void Read(T& value) const { Library_ReadFile(&value, sizeof value, 1, file); }
};
Ring<Marker>& MarkersOf(Program* program) { return *reinterpret_cast<Ring<Marker>*>(&program->marks); }
}  // namespace

void SexyAppBase_WriteDemoBuffer(Program* program) {
    if (!program->records) return;
    DiskFile to{Library_OpenFile(Letters(program->recordingPath), "w+b")};
    if (!to.file) return;
    to.Write(kMark);
    to.Write(kVersion);
    to.Write(program->seed);
    const auto length = static_cast<std::uint16_t>(Length(program->version));
    to.Write(length);
    Library_WriteFile(Letters(program->version), 1, Length(program->version), to.file);
    LocalBuffer markers;
    const Ring<Marker>& ring = MarkersOf(program);
    Buffer_WriteLong(&markers, ring.count);
    for (const RingNode<Marker>* at = ring.end->next; at != ring.end; at = at->next) {
        Buffer_WriteString(&markers, &at->value.name);
        Buffer_WriteLong(&markers, at->value.update);
    }
    const int size = Buffer_GetLength(&markers);
    to.Write(size);
    Library_WriteFile(Buffer_GetData(&markers), size, 1, to.file);
    const int updates = program->updates;
    to.Write(updates);
    const int recorded = Buffer_GetLength(&program->recording);
    Library_WriteFile(Buffer_GetData(&program->recording), 1, recorded, to.file);
    to.Close();
}
REPLACE_VOID(0x5CDCA0, 0, SexyAppBase_WriteDemoBuffer, ecx)

bool SexyAppBase_ReadDemoBuffer(Program* program, Text* error) {
    const DiskFile from{Library_OpenFile(Letters(program->recordingPath), "rb")};
    if (!from.file) {
        LocalText said([program](Text* t) { String_ConcatLetters(t, "Demo file not found: ", &program->recordingPath); });
        String_AssignString(error, &said);
        return false;
    }
    const auto invalid = [error] {
        String_AssignC(error, kInvalid);
        return false;
    };
    std::uint32_t mark, version;
    from.Read(mark);
    if (mark != kMark) return invalid();
    from.Read(version);
    from.Read(program->seed);
    Random_GlobalSeed(program->seed);
    constexpr std::uint16_t kLongest = 255;
    std::uint16_t length = 4;
    from.Read(length);
    if (length > kLongest) length = kLongest;
    char name[kLongest + 1];
    Library_ReadFile(name, 1, length, from.file);
    name[length] = 0;
    if (!Equal(program->version, name)) {
        LocalText other(static_cast<const char*>(name));
        LocalText start([&](Text* t) { String_ConcatLetters(t, "This demo file appears to be for '", &other); });
        LocalText whole([&](Text* t) { String_Concat(t, &start, "'"); });
        String_AssignString(error, &whole);
        return false;
    }
    const int place = Library_TellFile(from.file);
    Library_SeekFile(from.file, 0, kFromEnd);
    int left = Library_TellFile(from.file) - place;
    Library_SeekFile(from.file, place, kFromStart);
    if (version >= kWithMarkers) {
        int size;
        from.Read(size);
        left -= sizeof size;
        if (size >= left) return invalid();
        LocalBuffer markers;
        auto* const data = static_cast<std::uint8_t*>(Library_NewArray(size));
        Library_ReadFile(data, 1, size, from.file);
        Buffer_WriteBytes(&markers, data, size);
        Buffer_SeekFront(&markers);
        const int count = Buffer_ReadLong(&markers);
        int read = 0;
        for (; read < count && !Buffer_AtEnd(&markers); ++read) {
            Ring<Marker>& ring = MarkersOf(program);
            {
                struct Fresh { LocalText name; int update = 0; } fresh;
                Markers_Insert(&ring, ring.owner, ring.end, reinterpret_cast<const Marker*>(&fresh));
            }
            Marker& marker = ring.end->before->value;
            {
                LocalText called([&](Text* t) { Buffer_ReadString(&markers, t); });
                String_AssignString(&marker.name, &called);
            }
            marker.update = Buffer_ReadLong(&markers);
        }
        if (read != count) return invalid();  // slip of the original: the room is not given back
        left -= size;
        Library_DeleteArray(data);
    }
    from.Read(program->recordedLength);
    left -= sizeof program->recordedLength;
    if (left <= 0) return invalid();
    auto* const data = static_cast<std::uint8_t*>(Library_NewArray(left));
    Library_ReadFile(data, 1, left, from.file);
    Buffer_WriteBytes(&program->recording, data, left);
    Buffer_SeekFront(&program->recording);
    Library_DeleteArray(data);
    return true;
}
REPLACE(0x5CD540, 4, SexyAppBase_ReadDemoBuffer, ecx, s0)

namespace {
// The number goes into the start of the name: demo7.dmo
void NameRecording(Program* program, int number) {
    LocalText pattern([program](Text* t) { String_Concat(t, &program->recordingStart, "%d.dmo"); });
    LocalText narrow([&](Text* t) { String_CopyForPath(t, &pattern); });
    LocalText named([&](Text* t) { Text_Format(t, Letters(static_cast<const Text&>(narrow)), number); });
    LocalText path([&](Text* t) { String_CopyForPath(t, &named); });
    String_AssignString(&program->recordingPath, &path);
}
// One without a folder lies in that for the program's data.
void PutIntoFolder(Program* program) {
    Text& path = program->recordingPath;
    if (Length(path) >= 2 && (Letters(path)[1] == ':' || Letters(path)[2] == '\\')) return;
    LocalText folder([](Text* t) { AppData_GetFolder(t); });
    LocalText whole([&](Text* t) { String_ConcatText(t, &folder, &path); });
    String_AssignString(&path, &whole);
}
void Choose(Program* program, bool records) {
    program->records = records;
    program->replays = !records;
}
}  // namespace
void SexyAppBase_CommandLineArgument(Program* program, const Text* name, const Text* value) {
    constexpr int kKeptWithoutNumber = 5;
    if (Equal(*name, "-play")) Choose(program, false);
    else if (Equal(*name, "-recnum")) {
        int kept = Library_ToNumber(Letters(*value));
        if (kept <= 0) kept = kKeptWithoutNumber;
        NameRecording(program, Program_RemoveOldDemos(&program->recordingStart, kept, 1) + 1);
        PutIntoFolder(program);
        Choose(program, true);
    } else if (Equal(*name, "-playnum")) {
        int back = Library_ToNumber(Letters(*value)) - 1;
        if (back < 0) back = 0;
        NameRecording(program, Program_RemoveOldDemos(&program->recordingStart, back, 0) - back);
        Choose(program, false);
    } else if (Equal(*name, "-record")) Choose(program, true);
    else if (Equal(*name, "-demofile")) {
        String_AssignString(&program->recordingPath, value);
        PutIntoFolder(program);
    } else if (Equal(*name, "-crash")) *reinterpret_cast<volatile char*>(0) = '!';  // on purpose
    else if (Equal(*name, "-screensaver")) program->screenSaver = true;
    else if (Equal(*name, "-changedir")) String_AssignString(&program->folder, value);
    else {
        {
            LocalText otherwise("Invalid command line parameter: ");
            LocalText key("INVALID_COMMANDLINE_PARAM");
            LocalText shown([name](Text* t) { String_CopyForPath(t, name); });
            LocalText start([&](Text* t) { SexyAppBase_GetString(program, t, &key, &otherwise); });
            LocalText whole([&](Text* t) { String_ConcatText(t, &start, &shown); });
            CallVirtual(program, &ProgramTable::Popup, &whole);
        }
        SexyAppBase_ExitProgram(program, 0);
    }
}
REPLACE_VOID(0x5DE990, 8, SexyAppBase_CommandLineArgument, ecx, s0, s1)
}  // namespace pvzre
