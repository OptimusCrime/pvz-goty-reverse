// The game checks that nobody has changed properties\partner.xml, which names the registry key and whether this is a trial version: the original by the signature beside it.
// The program of its own knows only one edition of the game, so it knows the one file that belongs to it, and refuses every other like the original.
// Stricter than the original, which would take any file that PopCap has signed, and which does not look at blanks.
#include <windows.h>
#include <bcrypt.h>
#include <algorithm>
#include <array>
#include <cstdint>
#include "pvzre/framework/misc/file_shared.h"
#include "pvzre/replace.h"

#pragma comment(lib, "bcrypt")

namespace pvzre {
struct Program;
struct Text;

namespace {
using Sha256 = std::array<std::uint8_t, 32>;
constexpr Sha256 kPartnerFile{0x4E, 0x7F, 0xF6, 0x23, 0xB4, 0x19, 0xE3, 0x6F, 0xEB, 0x57, 0x8E, 0xAC, 0xCB, 0x5E, 0x80, 0xB8,
                              0x38, 0x29, 0x0B, 0x01, 0xC2, 0xD2, 0xAE, 0x28, 0x2A, 0x06, 0x48, 0xCE, 0xCB, 0xD8, 0x02, 0x90};
}  // namespace

bool App_CheckSignature(Program*, const Buffer* file, const Text*) {
    Sha256 sum{};
    const auto size = static_cast<ULONG>(file->bytes.Count());
    const bool counted = BCryptHash(BCRYPT_SHA256_ALG_HANDLE, nullptr, 0, file->bytes.first, size, sum.data(), static_cast<ULONG>(sum.size())) >= 0;
    return counted && sum == kPartnerFile;
}
REPLACE_OWN_ANSWER(0x63A700, 8, App_CheckSignature, ecx, s0, s1)
}  // namespace pvzre
