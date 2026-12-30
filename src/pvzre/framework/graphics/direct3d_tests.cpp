// The tests themselves: the card draws squares over each other or stripes at a cut edge, and what came of it is looked at (re/framework_textures.md).
#include "framework/graphics/direct3d_tester.h"

namespace pvzre::graphics {
TestImage* D3DTestImage_ConstructSized(TestImage* image, int width, int height);
void D3DTestImage_Destruct(TestImage* image);
void D3DTester_FillBlock(TestImage* image, int x, int y, int width, int height, std::uint32_t colour);
void D3DTester_FillStripes(TestImage* image);
void D3DTester_DrawTiles(const TestImage* image, void* device, void* texture, int x, int y, std::uint32_t colour);
bool D3DTester_CompareWithExpected(const TestImage* image, std::uint32_t expected, int* wrong, int width, int height);
int D3DTester_CompareClipped(const TestImage* image, int width, int height, int left, int top);
void D3DTester_ConvertPixels32(TestImage* image, const SurfaceDescription* surface);
void D3DTester_ConvertPixels16(TestImage* image, const SurfaceDescription* surface);

namespace {
constexpr std::uint32_t kPlainLight = 0xFFFFFFFF;

// Names of the calls for error messages.
constexpr std::uintptr_t kBeginName = 0x6EB2E8, kClearName = 0x6FD71C, kBlendingName = 0x6FD724, kShareAlphaName = 0x6FD74C, kShareOppositeName = 0x6FD778, kCullingName = 0x6FD7A8, kSourceOneName = 0x6FD80C, kGroundOneName = 0x6FD834, kModulateName = 0x6FD8E4;

struct SizedImage : TestImage {
    SizedImage() { D3DTestImage_ConstructSized(this, kTile, kTile); }
    ~SizedImage() { D3DTestImage_Destruct(this); }
    SizedImage(const SizedImage&) = delete;
    SizedImage& operator=(const SizedImage&) = delete;
};

void SetState(const Tester* tester, State state, int value, std::uintptr_t name) { MustWork(CallDirectX(tester->device, kDeviceSetState, state, value), name); }
void Begin(const Tester* tester, int sourceShare, int groundShare) {
    MustWork(CallDirectX(tester->device, kDeviceBegin), kBeginName);
    MustWork(CallDirectX(tester->device, kDeviceClear, 0, nullptr, kClearPicture, kBlack, 1.0f, 0), kClearName);
    SetState(tester, kBlending, 1, kBlendingName);
    SetState(tester, kSourceShare, sourceShare, sourceShare == kShareOne ? kSourceOneName : kShareAlphaName);
    SetState(tester, kGroundShare, groundShare, groundShare == kShareOne ? kGroundOneName : kShareOppositeName);
    SetState(tester, kCulling, kNoCulling, kCullingName);
}

[[noreturn]] void Fail(std::uintptr_t words) {
    OwnText text;
    String_AssignLetters(&text, reinterpret_cast<const char*>(words));
    throw TestFailure(&text);
}

// What the card has drawn, in the tester's own picture.
void ReadBack(Tester* tester) {
    constexpr int kWait = 1;
    constexpr std::uintptr_t kLockName = 0x6FD6DC, kNot24 = 0x6FD6F0, kWrongDepth = 0x6FD708;
    SurfaceDescription locked{};
    locked.size = sizeof locked;
    MustWork(CallDirectX(tester->target, kSurfaceLock, 0, &locked, kWait, 0), kLockName);
    switch (locked.pixels.bits) {
        case 32: D3DTester_ConvertPixels32(&tester->image, &locked); break;
        case 16: D3DTester_ConvertPixels16(&tester->image, &locked); break;
        case 24: Fail(kNot24);
        default:
            CallDirectX(tester->target, kSurfaceUnlock, 0);
            Fail(kWrongDepth);
    }
    CallDirectX(tester->target, kSurfaceUnlock, 0);
}

// Draws with a small picture and reads back what came of it. If a call fails, that is the error.
template <class Prepare, class Drawing> bool DrawAndRead(Tester* tester, Prepare prepare, Drawing draw) {
    try {
        prepare();
        SizedImage picture;
        draw(picture);
        CallDirectX(tester->device, kDeviceEnd);
        ReadBack(tester);
        return true;
    } catch (const TestFailure& failure) {
        CallDirectX(tester->device, kDeviceEnd);
        return D3DTester_SetError(tester, &failure.what);
    }
}

// Two squares over each other in one way of mixing, and what must come of them.
struct Mixture {
    int sourceShare, groundShare;
    std::uint32_t first, second, secondLight;
    bool lightsAlpha;  // the light takes part in what shines through
    std::uint32_t expected;
    std::uintptr_t notEven, notSupported;  // what is said then
};
bool Test(Tester* tester, const Mixture& mixture) {
    const auto prepare = [&] {
        constexpr int kAlphaHow = 4, kMultiply = 4;  // of the texture and the light
        Begin(tester, mixture.sourceShare, mixture.groundShare);
        if (mixture.lightsAlpha) MustWork(CallDirectX(tester->device, kDeviceSetStageState, 0, kAlphaHow, kMultiply), kModulateName);
    };
    const bool drawn = DrawAndRead(tester, prepare, [&](TestImage& square) {
        D3DTester_FillBlock(&square, 0, 0, kTile, kTile, mixture.first);
        D3DTester_DrawTiles(&square, tester->device, tester->texture, 0, 0, kPlainLight);
        D3DTester_FillBlock(&square, 0, 0, kTile, kTile, mixture.second);
        D3DTester_DrawTiles(&square, tester->device, tester->texture, 0, 0, mixture.secondLight);
    });
    if (!drawn) return false;
    constexpr int kLookedAt = 10;  // so many pixels across and down
    int wrong;
    const bool even = D3DTester_CompareWithExpected(&tester->image, mixture.expected, &wrong, kLookedAt, kLookedAt);
    if (wrong != 0) return SayError(tester, mixture.notSupported);
    return even || SayNotice(tester, mixture.notEven);
}
}  // namespace

void D3DTester_CheckResult(int answer, const char* what) {
    if (answer >= 0) return;
    OwnText error, name;
    String_AssignLetters(&error, reinterpret_cast<const char*>(0x6FD6D0));
    String_AppendLetters(&error, what);
    String_AppendLetters(&error, reinterpret_cast<const char*>(0x6FD2C0));
    DirectX_GetErrorName(&name, answer);
    String_AppendString(&error, &name);
    throw TestFailure(&error);
}
REPLACE_VOID(0x570660, 0, D3DTester_CheckResult, s0, s1)

void D3DTester_ReadBackPicture(Tester* tester) { ReadBack(tester); }
REPLACE_VOID(0x5707E0, 0, D3DTester_ReadBackPicture, ecx)

bool D3DTester_TestAlpha(Tester* tester) { return Test(tester, {kShareAlpha, kShareOppositeAlpha, 0xFF0000FF, 0x80FF0000, kPlainLight, false, 0x7F007F, 0x6FD7D0, 0x6FD7F0}); }
REPLACE(0x570A00, 0, D3DTester_TestAlpha, ecx)

bool D3DTester_TestAdditive(Tester* tester) { return Test(tester, {kShareOne, kShareOne, 0xFF404040, 0xFF404040, kPlainLight, false, 0x808080, 0x6FD85C, 0x6FD880}); }
REPLACE(0x570D60, 0, D3DTester_TestAdditive, ecx)

bool D3DTester_TestAlphaAdditive(Tester* tester) { return Test(tester, {kShareAlpha, kShareOne, 0xFF404040, 0x80808080, kPlainLight, false, 0x808080, 0x6FD8A0, 0x6FD8C4}); }
REPLACE(0x5710C0, 0, D3DTester_TestAlphaAdditive, ecx)

bool D3DTester_TestModulated(Tester* tester) { return Test(tester, {kShareAlpha, kShareOppositeAlpha, 0xFF0000FF, 0xFFFF0000, 0x80FFFFFF, true, 0x7F007F, 0x6FD904, 0x6FD92C}); }
REPLACE(0x571420, 0, D3DTester_TestModulated, ecx)

// Stripes that begin outside of the picture.
bool D3DTester_TestClip(Tester* tester) {
    constexpr int kOutside = 2;
    const auto prepare = [&] { Begin(tester, kShareAlpha, kShareOppositeAlpha); };
    const bool drawn = DrawAndRead(tester, prepare, [&](TestImage& stripes) {
        D3DTester_FillStripes(&stripes);
        D3DTester_DrawTiles(&stripes, tester->device, tester->texture, -kOutside, -kOutside, kPlainLight);
    });
    if (!drawn) return false;
    return D3DTester_CompareClipped(&tester->image, kTile - kOutside, kTile - kOutside, 0, 0) == 0 || SayNotice(tester, 0x6FD950);
}
REPLACE(0x5717C0, 0, D3DTester_TestClip, ecx)

bool D3DTester_TestAll(Tester* tester) {
    return D3DTester_TestAlpha(tester) && D3DTester_TestAdditive(tester) && D3DTester_TestAlphaAdditive(tester) && D3DTester_TestModulated(tester) && D3DTester_TestClip(tester);
}
REPLACE(0x571A30, 0, D3DTester_TestAll, ecx)
}  // namespace pvzre::graphics
