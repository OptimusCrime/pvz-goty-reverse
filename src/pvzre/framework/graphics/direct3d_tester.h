#pragma once
// What the files about the test of the graphics card share (re/framework_textures.md).
#include "framework/graphics/direct3d_shared.h"

namespace pvzre::graphics {
constexpr int kTile = 64;  // the side of the texture
constexpr std::uint32_t kBlack = 0xFF000000;
inline bool& g_takes8888 = *reinterpret_cast<bool*>(0x731CC9);  // else 4444

THIS_AND(0x405F00, Text*, String_FromLetters, (Text* text, const char* letters), STACK(1))
THIS_AND(0x405880, void, String_AssignString, (Text* text, const Text* from), STACK(1))
THIS_AND(0x421880, void, String_AppendString, (Text* text, const Text* more), STACK(1))
ORIGINAL(0x421FE0, void, String_AppendLetters, (Text* text, const char* letters), STACK(0) REG(edx, 1))

// What DirectX tells of a card, the older and the newer one alike.
struct CardFacts { char driver[0x200], card[0x200]; int driverVersion[2], maker[4], number[4], isCertified; };
static_assert(sizeof(CardFacts) == 0x42C);
// With the card's number (four parts) and the names; no if DirectX 8 is not there.
bool DirectX8_IsInstalled(int* number, Text* driver, Text* card);

// A call into DirectX went wrong in the middle of a test: thrown, and caught by the test itself.
struct TestFailure {
    Text what;
    explicit TestFailure(const Text* text) { MakeEmpty(what); String_AssignString(&what, text); }
    TestFailure(const TestFailure& other) : TestFailure(&other.what) {}
    TestFailure& operator=(const TestFailure&) = delete;
    ~TestFailure() { String_Free(&what); }
};
void D3DTester_CheckResult(int answer, const char* what);
inline void MustWork(int answer, std::uintptr_t what) { D3DTester_CheckResult(answer, reinterpret_cast<const char*>(what)); }

bool D3DTester_SetError(Tester* tester, const Text* error);
bool D3DTester_SetNotice(Tester* tester, const Text* notice);
// The same with words of the original's own data.
template <bool (*set)(Tester*, const Text*)> bool Say(Tester* tester, std::uintptr_t words) {
    OwnText text;
    String_AssignLetters(&text, reinterpret_cast<const char*>(words));
    return set(tester, &text);
}
inline bool SayError(Tester* tester, std::uintptr_t words) { return Say<D3DTester_SetError>(tester, words); }
inline bool SayNotice(Tester* tester, std::uintptr_t words) { return Say<D3DTester_SetNotice>(tester, words); }
}  // namespace pvzre::graphics
