// Is DirectX 8 there? It tells the card's number and names better than the older one (re/framework_textures.md).
#include <algorithm>
#include <iterator>

#include "game_data.h"
#include "framework/graphics/direct3d_tester.h"
#include "framework/misc/windows_calls.h"

namespace pvzre::graphics {
namespace {
void*& g_library = GameVariable<void*>(0x731CCC);
void*& g_direct3D = GameVariable<void*>(0x731CD0);
}  // namespace

// Leaves library and object open for the caller to close, also when something is missing.
bool DirectX8_TestVersion(int* number, Text* driver, Text* card) {
    constexpr int kVersion = 220, kFirstCard = 0, kWithoutCertificate = 2, kIdentify = 0x14;
    g_library = windows::Call<void*>(windows::kLoadLibrary, "d3d8.dll");
    if (!g_library) return false;
    void* start = windows::Call<void*>(windows::kFunctionOfLibrary, g_library, "Direct3DCreate8");
    if (!start) return false;
    g_direct3D = CallLibrary<void*>(&start, 0, kVersion);
    if (!g_direct3D) return false;
    CardFacts facts = {};
    if (CallDirectX(g_direct3D, kIdentify, kFirstCard, kWithoutCertificate, &facts) < 0) return false;
    std::copy(std::begin(facts.number), std::end(facts.number), number);
    String_AssignLetters(driver, facts.driver);
    String_AssignLetters(card, facts.card);
    return true;
}
REPLACE(0x5BC250, 0, DirectX8_TestVersion, s0, s1, s2)

bool DirectX8_IsInstalled(int* number, Text* driver, Text* card) {
    constexpr int kFreeObject = 8;
    g_direct3D = nullptr;
    g_library = nullptr;
    const bool isThere = DirectX8_TestVersion(number, driver, card);
    if (g_direct3D) {
        CallDirectX(g_direct3D, kFreeObject);
        g_direct3D = nullptr;
    }
    if (g_library) {
        windows::Call<int>(windows::kFreeLibrary, g_library);
        g_library = nullptr;
    }
    return isThere;
}
REPLACE(0x5BC350, 0, DirectX8_IsInstalled, s0, s1, s2)
}  // namespace pvzre::graphics
