// Two small windows while a recording is played: the list of its marks (key L) and the question for a time (key J), made of Windows' own parts (re/framework_app.md).
#include "framework/app/program_shared.h"

namespace pvzre {
using namespace misc;
using namespace windows;
Text* File_RemoveTrailingSlash(Text* result, const Text* path);
namespace {
ORIGINAL(0x607010, Text*, Text_FormatTime, (Text* result, const char* pattern, const char* name, int hours, int minutes, int seconds), STACK(5) STACK(4) STACK(3) STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6A5C25, char*, Library_NextWord, (char* text, const char* between), STACK(1) STACK(0))
ORIGINAL(0x6A0E1B, int, Library_Number, (const char* letters), STACK(0))
constexpr std::uint32_t kPartOfWindow = 0x6D5334, kGetCanvas = 0x6D52D0, kSend = 0x6D53D4, kSelect = 0x6D5040, kLetterMeasures = 0x6D5028, kTextSize = 0x6D5048, kLetCanvasGo = 0x6D52C8, kEndDialog = 0x6D5330, kSetWords = 0x6D5300, kGetWords = 0x6D5354, kFreeRoom = 0x6D511C, kRunDialog = 0x6D52F4;
constexpr std::uint32_t kMarksAnswers = 0x5D6380, kTimeAnswers = 0x5D6A20;  // the two functions for the messages below
enum WindowMessage : std::uint32_t { Closes = 0x10, Begins = 0x110, Command = 0x111, SelectLetters = 0xB1, GetFont = 0x31, AddLine = 0x180, GetChosen = 0x188, SetWidest = 0x194, GetNumber = 0x199, SetNumber = 0x19A };
constexpr int kMain = 100;  // number of the list, or of the line to write in
constexpr const char* kKept = "DemoJumpTime";
constexpr int kSecond = 1000;

struct Mark { Text name; int update; };
struct LetterMeasures { union { char all[0x38]; AT(0x14, int, average); }; };
struct WindowEdges { int left, top, right, bottom; };
struct TextSize { int width, height; };

template <class Number> int Send(void* window, WindowMessage message, int what, Number where) { return Call<int>(kSend, window, message, what, where); }
void* PartOf(void* window) { return Call<void*>(kPartOfWindow, window, kMain); }
void End(void* window) { Call<int>(kEndDialog, window, 0); }

// The marks that are still to come, each with the time left until the end; the list scrolls as far as its longest line.
void FillMarks(void* window) {
    constexpr int kEdge = 10, kMinute = 60, kHour = 3600;
    void* const list = PartOf(window);
    int widest = 0;
    void* const canvas = Call<void*>(kGetCanvas, list);
    void* const font = reinterpret_cast<void*>(Send(list, GetFont, 0, 0));
    void* const fontBefore = Call<void*>(kSelect, canvas, font);
    LetterMeasures letters;
    Call<int>(kLetterMeasures, canvas, &letters);
    WindowEdges area;
    Call<int>(kClientArea, window, &area);
    Call<int>(kMoveWindow, list, kEdge, kEdge, area.right - area.left - 2 * kEdge, area.bottom - area.top - 2 * kEdge, 0);
    auto* const end = reinterpret_cast<Ring<Mark>*>(&TheProgram()->marks)->end;
    for (auto* node = end->next; node != end; node = node->next) {
        const Program* const program = TheProgram();
        const Mark& mark = node->value;
        if (mark.update <= program->updates) continue;
        const int seconds = (program->recordedLength - mark.update) * program->stepTime / kSecond;
        LocalText line([&](Text* t) { Text_FormatTime(t, "%s (%02d:%02d:%02d)", Letters(mark.name), seconds / kHour, seconds / kMinute % kMinute, seconds % kMinute); });
        TextSize size;
        Call<int>(kTextSize, canvas, Letters(line), Length(line), &size);
        if (size.width + letters.average > widest) widest = size.width + letters.average;
        Send(list, SetWidest, widest, 0);
        const int place = Send(list, AddLine, 0, Letters(line));
        Send(list, SetNumber, place, mark.update);
    }
    Call<void*>(kSelect, canvas, fontBefore);
    Call<int>(kLetCanvasGo, list, canvas);
}
void GoToMark(void* window) {
    void* const list = PartOf(window);
    const int chosen = Send(list, GetChosen, 0, 0);
    if (chosen < 0) return;
    const int update = Send(list, GetNumber, chosen, 0);
    if (update <= TheProgram()->updates) return;
    TheProgram()->skipTo = update;
    End(window);
}

// Where the last time is kept, under the program's own key.
struct KeptTimes {
    static constexpr std::uint32_t kOfUser = 0x80000001, kReadAndWrite = 0x2001F;
    LocalText path;
    void* key;
    bool isOpen;
    KeptTimes() : path([](Text* t) {
        LocalText whole([](Text* w) { String_ConcatCText(w, "SOFTWARE\\", &TheProgram()->registryKey); });
        File_RemoveTrailingSlash(t, &whole);
    }), isOpen(Call<int>(kRegistryOpen, kOfUser, Letters(path), 0, kReadAndWrite, &key) == 0) {}
    void Close() { Call<int>(kRegistryClose, key); }
};
// Slip of the original: a text as long as its room would be ended behind it.
void ShowLastTime(void* window) {
    constexpr int kRoom = 1000;
    void* const line = PartOf(window);
    KeptTimes times;
    if (!times.isOpen) return;
    int size = kRoom, kind = 1;
    char words[kRoom];
    if (Call<int>(kRegistryRead, times.key, kKept, 0, &kind, words, &size) == 0) {
        words[size] = 0;
        Call<int>(kSetWords, line, words);
        Send(line, SelectLetters, 0, -1);
    }
    times.Close();
}
// Hours, minutes and seconds before the end of the recording.
void GoToTime(void* window) {
    constexpr int kRoom = 500, kText = 1, kSixty = 60;
    constexpr const char* kBetween = ":";
    void* const line = PartOf(window);
    char words[kRoom];
    Call<int>(kGetWords, line, words, kRoom);
    KeptTimes times;
    if (times.isOpen) {
        Call<int>(kRegistrySet, times.key, kKept, 0, kText, words, Length(words) + 1);
        times.Close();
    }
    int seconds = 0;
    for (const char* word = Library_NextWord(words, kBetween); word; word = Library_NextWord(nullptr, kBetween)) seconds = seconds * kSixty + Library_Number(word);
    ++seconds;
    Program* const program = TheProgram();
    program->skipTo = program->recordedLength - seconds * kSecond / program->stepTime;
}
}  // namespace

int SexyAppBase_MarkerListDialogProc(void* window, std::uint32_t message, std::uint32_t what, int) {
    constexpr std::uint32_t kTwice = 2;  // a line was clicked twice
    switch (message) {
        case Begins: FillMarks(window); return true;
        case Closes: End(window); return true;
        case Command:
            if (what >> 16 != kTwice) return false;
            GoToMark(window);
            return true;
        default: return false;
    }
}
REPLACE(0x5D6380, 16, SexyAppBase_MarkerListDialogProc, s0, s1, s2, s3)

int SexyAppBase_JumpToTimeDialogProc(void* window, std::uint32_t message, std::uint32_t what, int) {
    constexpr std::uint32_t kPressed = 0, kGood = 1;
    switch (message) {
        case Begins: ShowLastTime(window); return true;
        case Closes: End(window); return true;
        case Command:
            if (what >> 16 != kPressed) return false;
            if ((what & 0xFFFF) == kGood) GoToTime(window);
            End(window);
            return true;
        default: return false;
    }
}
REPLACE(0x5D6A20, 16, SexyAppBase_JumpToTimeDialogProc, s0, s1, s2, s3)

std::uint16_t* SexyAppBase_AlignDialogTemplate(std::uint16_t* at) { return reinterpret_cast<std::uint16_t*>((reinterpret_cast<std::uintptr_t>(at) + 3) / 4 * 4); }
REPLACE(0x5D67D0, 0, SexyAppBase_AlignDialogTemplate, s0)

namespace {
enum class Kind : std::uint16_t { Button = 0x80, Line = 0x81, List = 0x83 };
struct Box { std::int16_t x, y, width, height; };
constexpr std::uint32_t kEdged = 0x200, kVisible = 0x50000000, kFirstButton = 1, kListStyle = 0x300001;  // scrolls, tells of clicks

// Writes the description of a window as Windows wants it, into room that is already empty.
class Description {
public:
    explicit Description(void* room) : at_(static_cast<std::uint16_t*>(room)) {}
    void Window(int parts, const Box& box, const char* title) {
        constexpr std::uint32_t kStyle = 0x80C800C0;  // with title, frame, close button and a letter of its own
        constexpr std::uint16_t kLetterSize = 8;
        *reinterpret_cast<std::uint32_t*>(at_) = kStyle;
        at_[4] = static_cast<std::uint16_t>(parts);
        Place(at_ + 5, box);
        at_ += 9;
        *at_++ = 0;  // no menu
        *at_++ = 0;  // the usual kind of window
        Words(title);
        *at_++ = kLetterSize;
        Words("Tahoma");
    }
    void Part(Kind kind, std::uint32_t style, const Box& box, int number, bool isEdged = false) {
        constexpr std::uint16_t kKnownKind = 0xFFFF;
        at_ = SexyAppBase_AlignDialogTemplate(at_);
        Place(at_ + 4, box);
        at_[8] = static_cast<std::uint16_t>(number);
        *reinterpret_cast<std::uint32_t*>(at_) = style;
        if (isEdged) *reinterpret_cast<std::uint32_t*>(at_ + 2) = kEdged;
        at_ += 9;
        *at_++ = kKnownKind;
        *at_++ = static_cast<std::uint16_t>(kind);
    }
    void NoWords() { *at_++ = 0; *at_++ = 0; }
    void Button(const char* words, std::uint32_t style, const Box& box, int number) {
        Part(Kind::Button, style, box, number);
        Words(words);
        at_ = SexyAppBase_AlignDialogTemplate(at_);
        *at_++ = 0;
    }
private:
    static void Place(std::uint16_t* to, const Box& box) {
        to[0] = box.x; to[1] = box.y; to[2] = box.width; to[3] = box.height;
    }
    void Words(const char* words) {
        constexpr int kUntilItsEnd = -1, kMost = 50;
        at_ += Call<int>(kToWide, 0, 0, words, kUntilItsEnd, at_, kMost);
    }
    std::uint16_t* at_;
};
template <class Fill> int RunDialog(std::uint32_t answers, Fill fill) {
    constexpr int kMovableAndEmpty = 0x40, kRoom = 0x400;
    void* const room = Call<void*>(kNewRoom, kMovableAndEmpty, kRoom);
    if (!room) return -1;
    fill(Description(Call<void*>(kLockRoom, room)));
    Call<int>(kUnlockRoom, room);
    const int answer = Call<int>(kRunDialog, *reinterpret_cast<void**>(0x731320), room, TheProgram()->window, answers, 0);
    Call<void*>(kFreeRoom, room);
    TheProgram()->lastDrawn = Call<std::uint32_t>(kTime);
    return answer;
}
}  // namespace

int SexyAppBase_ShowMarkerList() {
    return RunDialog(kMarksAnswers, [](Description to) {
        to.Window(1, {10, 10, 200, 200}, "Marker List");
        to.Part(Kind::List, kVisible | kListStyle, {5, 5, 190, 195}, kMain, true);
        to.NoWords();
    });
}
REPLACE(0x5D6800, 0, SexyAppBase_ShowMarkerList, ecx)
int SexyAppBase_ShowJumpToTime() {
    constexpr int kGood = 1, kCancel = 2;
    return RunDialog(kTimeAnswers, [](Description to) {
        to.Window(3, {10, 10, 200, 50}, "Jump To Time");
        to.Part(Kind::Line, kVisible, {5, 5, 190, 15}, kMain, true);
        to.NoWords();
        to.Button("Ok", kVisible | kFirstButton, {30, 25, 60, 15}, kGood);
        to.Button("Cancel", kVisible, {100, 25, 60, 15}, kCancel);
    });
}
REPLACE(0x5D6DE0, 0, SexyAppBase_ShowJumpToTime, ecx)
}  // namespace pvzre
