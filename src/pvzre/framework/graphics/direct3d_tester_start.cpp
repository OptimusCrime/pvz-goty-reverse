// What the test of the card needs: the card's name, its memory and driver, a device of Direct3D and two textures (re/framework_textures.md).
#include <algorithm>
#include <cstdint>
#include <iterator>
#include <string_view>

#include "framework/graphics/direct3d_tester.h"
#include "framework/graphics/directdraw_shared.h"

namespace pvzre::graphics {
void D3DTestImage_Create(TestImage* image, int width, int height);
void D3DTester_CleanUp(Tester* tester);
bool D3DTester_ReadResults(Tester* tester);
bool D3DTester_CheckCardLists(Tester* tester, const char* card);

namespace {
constexpr int kKeep = 4;  // the second function of all objects of DirectX: one more user
enum NewDrawingCall : int { kFreeMemory = 0x5C, kIdentifyCard = 0x6C };
const char* Letters(std::uintptr_t address) { return reinterpret_cast<const char*>(address); }
template <class Result = int, class... Arguments> Result AskWindows(std::uintptr_t function, Arguments... arguments) { return CallLibrary<Result>(reinterpret_cast<void*>(function), 0, arguments...); }

ORIGINAL(0x606CD0, Text*, File_RemoveTrailingSlash, (Text* result, const Text* path), STACK(1) STACK(0))
ORIGINAL(0x606D60, Text*, File_AddTrailingSlash, (Text* result, const Text* path, bool backwards), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x607010, Text*, Text_FormatOne, (Text* result, const char* pattern, const char* word), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x421F40, Text*, String_ConcatText, (Text* result, const Text* first, const Text* second), STACK(2) STACK(1) REG(esi, 0))
ORIGINAL(0x421E90, Text*, String_Concat, (Text* result, const Text* first, const char* second), STACK(1) REG(esi, 0) REG(edi, 2))
ORIGINAL(0x4498A0, Text*, String_ConcatCText, (Text* result, const char* first, const Text* second), STACK(2) REG(esi, 0) REG(edi, 1))
ORIGINAL(0x5BC350, bool, DirectX8_IsInstalled, (int* card, Text* driver, Text* cardName), STACK(2) STACK(1) STACK(0))

void OpenSettings(Tester* tester) {
    constexpr std::uintptr_t kMakeKey = 0x6D5004;
    constexpr std::uint32_t kCurrentUser = 0x80000001, kAllRights = 0xF003F;
    constexpr int kRegistryKey = 0x7C;  // of the program
    OwnText path;
    {
        OwnText full, folder;
        String_ConcatCText(&full, Letters(0x6FD538), reinterpret_cast<const Text*>(reinterpret_cast<const char*>(g_newRecordsApp) + kRegistryKey));
        File_RemoveTrailingSlash(&folder, &full);
        String_Concat(&path, &folder, Letters(0x6FD530));
    }
    AskWindows(kMakeKey, kCurrentUser, LettersOf(path), 0, &kEmpty, 0, kAllRights, nullptr, &tester->settings, nullptr);
}

// The program's DirectDraw, or one of its own.
bool TakeDirectDraw(Tester* tester, void* directDraw) {
    if (directDraw) {
        CallDirectX(directDraw, kKeep);
        tester->directDraw = directDraw;
        return true;
    }
    constexpr std::uintptr_t kFindFunction = 0x6D50C8, kStarterName = 0x6FCF20, kNoStarter = 0x6FD544;
    void* starter = AskWindows<void*>(kFindFunction, *reinterpret_cast<void**>(0x731CE0), Letters(kStarterName));
    if (!starter) return SayError(tester, kNoStarter);
    MustWork(CallLibrary<int>(&starter, 0, nullptr, &tester->directDraw, reinterpret_cast<const void*>(0x6FCEBC), nullptr), kStarterName);
    return true;
}

void Identify(Tester* tester) {
    if (DirectX8_IsInstalled(tester->card, &tester->driver, &tester->cardName)) return;
    struct { char driver[512], card[512]; int driverVersion[2], maker[4], number[4], isCertified; } facts;
    static_assert(sizeof facts == 0x42C);
    MustWork(CallDirectX(tester->directDraw, kIdentifyCard, &facts, 0), 0x6FD55C);
    std::copy(std::begin(facts.number), std::end(facts.number), tester->card);
    String_AssignLetters(&tester->driver, facts.driver);
    String_AssignLetters(&tester->cardName, facts.card);
}

// The card's memory with what the screen shows of it; false if that is too little.
bool HasMemory(Tester* tester) {
    enum Measure : int { kWidth = 8, kHeight = 10, kBits = 12 };
    constexpr std::uintptr_t kGetTools = 0x6D52D0, kAskTools = 0x6D505C, kGiveBackTools = 0x6D52C8, kNotFound = 0x6FD570, kTooLittle = 0x6FD590, kFew = 0x6FD5AC;
    constexpr int kInCard = 0x4000, kMegabyteShift = 20;
    int wanted[] = {kInCard, 0, 0, 0};
    void* const tools = AskWindows<void*>(kGetTools, nullptr);
    const int width = AskWindows(kAskTools, tools, kWidth), height = AskWindows(kAskTools, tools, kHeight), bits = AskWindows(kAskTools, tools, kBits);
    AskWindows(kGiveBackTools, nullptr, tools);
    std::uint32_t total, unused;
    const int answer = CallDirectX(tester->directDraw, kFreeMemory, wanted, &total, &unused);
    if (answer < 0) {
        OwnText name, notice;
        DirectX_GetErrorName(&name, answer);
        Text_FormatOne(&notice, Letters(kNotFound), LettersOf(name));
        return D3DTester_SetNotice(tester, &notice);
    }
    total = (total + static_cast<std::uint32_t>(bits / 8 * width * height)) >> kMegabyteShift;
    if (total < static_cast<std::uint32_t>(tester->leastMemory)) return SayError(tester, kTooLittle);
    return total >= static_cast<std::uint32_t>(tester->wantedMemory) || SayNotice(tester, kFew);
}

// The year in which the driver's file was written; without a folder it lies in that of Windows.
void ReadDriverYear(Tester* tester, Text& path) {
    constexpr std::uintptr_t kFindSystemFolder = 0x6D50E0, kOpenFile = 0x6D50D0, kFileTimes = 0x6D50E8, kToDate = 0x6D50DC, kClose = 0x6D50EC;
    constexpr std::uint32_t kToRead = 0x80000000;
    constexpr int kOthersMayRead = 1, kMustExist = 3, kLongestPath = 0x104;
    String_AssignString(&path, &tester->driver);
    const std::string_view letters(LettersOf(path), path.size);
    char folder[kLongestPath];
    if (letters.find_first_of("/\\") == letters.npos && AskWindows(kFindSystemFolder, folder, kLongestPath) != 0) {
        OwnText start, full, joined;
        String_AssignLetters(&start, folder);
        File_AddTrailingSlash(&full, &start, true);
        String_ConcatText(&joined, &full, &path);
        String_AssignString(&path, &joined);
    }
    void* const kNoFile = reinterpret_cast<void*>(-1);
    void* const file = AskWindows<void*>(kOpenFile, LettersOf(path), kToRead, kOthersMayRead, nullptr, kMustExist, 0, nullptr);
    if (file == kNoFile) return;
    std::uint32_t written[2]{};
    std::uint16_t date[8];  // the year first
    if (AskWindows(kFileTimes, file, nullptr, nullptr, written) != 0 && AskWindows(kToDate, written, date) != 0) tester->driverYear = date[0];
    AskWindows(kClose, file);
}

void MakeDevice(Tester* tester, void* window) {
    constexpr int kSide = 100;  // of what is drawn into
    const void* const kDirect3D = reinterpret_cast<const void*>(0x6FCEEC);
    const void* const kByHardware = reinterpret_cast<const void*>(0x6FCEFC);
    MustWork(CallDirectX(tester->directDraw, kAskFor, kDirect3D, &tester->direct3D), call_name::MakeDirect3D);
    MustWork(CallDirectX(tester->directDraw, kSetCooperation, window, kOrdinaryWindow), 0x6FD5E0);
    const SurfaceDescription target = Describe(kSide, kSide, kOffScreen | kFor3D);
    MustWork(CallDirectX(tester->directDraw, kDrawMakeSurface, &target, &tester->target, nullptr), 0x6FD5F4);
    D3DTestImage_Create(&tester->image, kSide, kSide);
    MustWork(CallDirectX(tester->direct3D, kD3DMakeDevice, kByHardware, tester->target, &tester->device), 0x6FD60C);
}

// Which pixels the textures have; false if the card knows none of the two ways.
bool ChooseFormat(Tester* tester) {
    constexpr std::uintptr_t kNo8888 = 0x6FD630, kNone = 0x6FD658;
    void* const kCollectFormat = reinterpret_cast<void*>(0x5704C0);  // D3DTester_CollectTextureFormat, as DirectX calls it
    int formats = kNoFormat;
    MustWork(CallDirectX(tester->device, kDeviceListFormats, kCollectFormat, &formats), 0x6FD61C);
    if (formats & k8888) return g_takes8888 = true;
    SayNotice(tester, kNo8888);
    if (!(formats & k4444)) return SayError(tester, kNone);
    g_takes8888 = false;
    return true;
}

void MakeTextures(Tester* tester) {
    constexpr int kTexture = 0x1000, kKeptByCard = 0x10, kColoursAndAlpha = 0x41;
    SurfaceDescription wanted = Describe(kTile, kTile, kTexture);
    wanted.flags |= kHasPixels;
    wanted.abilities2 = kKeptByCard;
    wanted.pixels = g_takes8888 ? SurfacePixels{sizeof(SurfacePixels), kColoursAndAlpha, 0, 32, 0xFF0000, 0xFF00, 0xFF, static_cast<int>(0xFF000000)} : SurfacePixels{sizeof(SurfacePixels), kColoursAndAlpha, 0, 16, 0xF00, 0xF0, 0xF, 0xF000};
    MustWork(CallDirectX(tester->directDraw, kDrawMakeSurface, &wanted, &tester->texture, nullptr), 0x6FD690);
    MustWork(CallDirectX(tester->directDraw, kDrawMakeSurface, &wanted, &tester->otherTexture, nullptr), 0x6FD6B0);
}

bool Prepare(Tester* tester, void* window, void* directDraw) {
    if (!TakeDirectDraw(tester, directDraw)) return false;
    Identify(tester);
    if (!HasMemory(tester)) return false;
    if (tester->mayKeepResults) {
        if (D3DTester_ReadResults(tester)) return false;  // no test is needed
        tester->hasNewResults = true;
    }
    String_AssignLetters(&tester->error, &kEmpty);
    String_AssignLetters(&tester->notice, &kEmpty);
    OwnText driver;
    ReadDriverYear(tester, driver);
    if (!D3DTester_CheckCardLists(tester, LettersOf(tester->cardName))) {
        OwnText notice;
        Text_FormatOne(&notice, Letters(0x6FD5C4), LettersOf(tester->cardName));
        D3DTester_SetNotice(tester, &notice);
    }
    MakeDevice(tester, window);
    if (!ChooseFormat(tester)) return false;
    MakeTextures(tester);
    return true;
}
}  // namespace

// Whether there is something to test now.
bool D3DTester_Init(Tester* tester, void* window, void* directDraw) {
    D3DTester_CleanUp(tester);
    tester->driverYear = 0;
    if (tester->mayKeepResults) OpenSettings(tester);
    try {
        return Prepare(tester, window, directDraw);
    } catch (const TestFailure& failure) {
        return D3DTester_SetError(tester, &failure.what);
    }
}
REPLACE(0x56F8A0, 8, D3DTester_Init, ecx, s0, s1)
}  // namespace pvzre::graphics
