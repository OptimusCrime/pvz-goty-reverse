// Random numbers, checksums, proportions, names of keys, measuring time (re/framework_small.md, re/framework.md).
#include <intrin.h>

#include "framework/misc/file_shared.h"
#include "framework/misc/text_shared.h"
#include "framework/misc/windows_calls.h"

namespace pvzre {
using namespace misc;
// Mersenne twister of 624 numbers with 31 bits each.
struct Random {
    static constexpr int kNumbers = 624;
    std::uint32_t numbers[kNumbers];
    int used;
};
namespace {
constexpr int kShift = 397, kUsualSeed = 4357;
constexpr std::uint32_t kUpperBit = 0x80000000, kLowerBits = 0x7FFFFFFF, kTurn = 0x9908B0DF;
constexpr double kHighest = 2147483647.0;
Random* const g_random = reinterpret_cast<Random*>(0x7E2E00);
int& g_randomForbidden = *reinterpret_cast<int*>(0x731D70);  // counted, never asked for

std::uint32_t Mixed(std::uint32_t upper, std::uint32_t lower) {
    const std::uint32_t both = (upper & kUpperBit) | (lower & kLowerBits);
    return both >> 1 ^ (both & 1 ? kTurn : 0);
}
}  // namespace

void Random_Seed(Random* random, std::uint32_t seed) {
    random->numbers[0] = seed ? seed : kUsualSeed;
    for (random->used = 1; random->used < Random::kNumbers; ++random->used) {
        const std::uint32_t before = random->numbers[random->used - 1];
        random->numbers[random->used] = (before >> 30 ^ before) * 0x6C078965 + random->used;
    }
}
REPLACE_VOID(0x5FD5B0, 4, Random_Seed, ecx, s0)
Random* Random_ConstructSeeded(Random* random, std::uint32_t seed) { Random_Seed(random, seed); return random; }
REPLACE(0x5FD530, 4, Random_ConstructSeeded, ecx, s0)
Random* Random_Construct(Random* random) { Random_Seed(random, kUsualSeed); return random; }
REPLACE(0x5FD550, 0, Random_Construct, ecx)

int Random_Next(Random* random) {
    std::uint32_t* const n = random->numbers;
    if (random->used >= Random::kNumbers) {
        for (int i = 0; i < Random::kNumbers; ++i) n[i] = Mixed(n[i], n[(i + 1) % Random::kNumbers]) ^ n[(i + kShift) % Random::kNumbers];
        random->used = 0;
    }
    std::uint32_t value = n[random->used++];
    value ^= value >> 11;
    value ^= value << 7 & 0x9D2C5680;
    value ^= value << 15 & 0xEFC60000;
    value ^= value >> 18;
    return static_cast<int>(value & kLowerBits);
}
REPLACE(0x5FD690, 0, Random_Next, ecx)
int Random_NextUnchecked(Random* random) { return Random_Next(random); }
REPLACE(0x5FD670, 0, Random_NextUnchecked, ecx)
int Random_NextBelow(Random* random, std::uint32_t limit) { return static_cast<int>(static_cast<std::uint32_t>(Random_Next(random)) % limit); }
REPLACE(0x5FD840, 4, Random_NextBelow, ecx, s0)
int Random_NextBelowPublic(Random* random, std::uint32_t limit) { return Random_NextBelow(random, limit); }
REPLACE(0x5FD860, 4, Random_NextBelowPublic, ecx, s0)
float Random_NextFloatBelow(Random* random, float limit) { return static_cast<float>(Random_Next(random) / kHighest * limit); }
REPLACE_VOID(0x5FD880, 4, Random_NextFloatBelow, ecx, s0)
float Random_NextFloatBelowPublic(Random* random, float limit) { return Random_NextFloatBelow(random, limit); }
REPLACE_VOID(0x5FD8C0, 4, Random_NextFloatBelowPublic, ecx, s0)
int Random_GlobalNext() { return Random_NextUnchecked(g_random); }
REPLACE(0x6052E0, 0, Random_GlobalNext, eax)
int Random_GlobalBelow(std::uint32_t limit) { return Random_NextBelowPublic(g_random, limit); }
REPLACE(0x6052F0, 0, Random_GlobalBelow, s0)
float Random_GlobalFloatBelow(float limit) { return Random_NextFloatBelowPublic(g_random, limit); }
REPLACE_VOID(0x605310, 0, Random_GlobalFloatBelow, s0)
void Random_GlobalSeed(std::uint32_t seed) { Random_Seed(g_random, seed); }
REPLACE_VOID(0x605330, 0, Random_GlobalSeed, s0)
void Random_CountForbidden(bool leaves) {
    if (!leaves) ++g_randomForbidden;
    else if (g_randomForbidden > 0) --g_randomForbidden;
}
REPLACE_VOID(0x5FD570, 0, Random_CountForbidden, s0)

// A proportion in lowest terms.
struct Ratio { int over, under; };
Ratio* Ratio_Construct(Ratio* ratio) { *ratio = {1, 1}; return ratio; }
REPLACE(0x6122F0, 0, Ratio_Construct, ecx)
void Ratio_Set(Ratio* ratio, int over, int under) {
    int common = over;
    for (int rest = under; rest != 0;) {
        const int next = common % rest;
        common = rest;
        rest = next;
    }
    *ratio = {over / common, under / common};
}
REPLACE_VOID(0x612320, 8, Ratio_Set, ecx, s0, s1)

// The number Windows gives a key, by its name or its letter.
int Key_GetCodeFromName(const Text* name) {
    constexpr int kMostLetters = 10, kKeys = 87;
    struct Key { char name[12]; int code; };
    static_assert(sizeof(Key) == 16);
    const Key* const keys = reinterpret_cast<const Key*>(0x7231D8);
    if (Length(*name) > kMostLetters) return 0;
    char letters[kMostLetters + 1];
    int length = 0;
    for (const char* from = Letters(*name); from[length]; ++length) letters[length] = from[length] >= 'a' && from[length] <= 'z' ? static_cast<char>(from[length] - 'a' + 'A') : from[length];
    letters[length] = 0;
    if (Length(*name) == 1) {
        const auto letter = static_cast<signed char>(letters[0]);
        if (letter >= '0' && letter <= 'Z') return static_cast<std::uint8_t>(letter);
        if (letter >= '3' && letter <= '`') return static_cast<std::uint8_t>(letter) + 0x80;
    }
    for (int i = 0; i < kKeys; ++i)
        if (Same(letters, keys[i].name)) return keys[i].code;
    return 0;
}
REPLACE(0x5FD8E0, 0, Key_GetCodeFromName, s0)

// Steps of the processor's clock in a second: counted for a hundredth of one, with nothing else in the way.
std::int64_t PerfTimer_MeasureCPUSpeed() {
    constexpr int kAboveOthers = 2, kPartOfSecond = 100;
    const int usual = windows::Call<int>(windows::kThreadPriority, windows::Call<void*>(windows::kCurrentThread));
    windows::Call<int>(windows::kSetThreadPriority, windows::Call<void*>(windows::kCurrentThread), kAboveOthers);
    std::int64_t perSecond, end, now;
    if (!windows::Call<int>(windows::kCounterRate, &perSecond)) return 0;  // the thread stays above the others, as the original leaves it
    windows::Call<int>(windows::kCounter, &end);
    end += perSecond / kPartOfSecond;
    const std::uint64_t begun = __rdtsc();
    do windows::Call<int>(windows::kCounter, &now); while (now < end);
    const std::uint64_t steps = __rdtsc() - begun;
    windows::Call<int>(windows::kSetThreadPriority, windows::Call<void*>(windows::kCurrentThread), usual);
    return static_cast<std::int64_t>(steps * kPartOfSecond);
}
REPLACE(0x5FCBC0, 0, PerfTimer_MeasureCPUSpeed, eax)

// Time between two moments in milliseconds.
struct Stopwatch { std::int64_t started; double duration; bool runs; };
namespace {
std::int64_t& g_processorSpeed = *reinterpret_cast<std::int64_t*>(0x731D58);
}  // namespace
Stopwatch* PerfTimer_Construct(Stopwatch* watch) {
    watch->duration = 0;
    watch->started = 0;
    watch->runs = false;
    return watch;
}
REPLACE(0x5FCC90, 0, PerfTimer_Construct, ecx)
void PerfTimer_CalcDuration(Stopwatch* watch) {
    std::int64_t now, perSecond;
    windows::Call<int>(windows::kCounter, &now);
    windows::Call<int>(windows::kCounterRate, &perSecond);
    watch->duration = static_cast<double>((now - watch->started) * 1000) / static_cast<double>(perSecond);
}
REPLACE_VOID(0x5FCCC0, 0, PerfTimer_CalcDuration, ecx)
void PerfTimer_Start(Stopwatch* watch) { watch->runs = true; windows::Call<int>(windows::kCounter, &watch->started); }
REPLACE_VOID(0x5FCD20, 0, PerfTimer_Start, ecx)
void PerfTimer_Stop(Stopwatch* watch) {
    if (!watch->runs) return;
    PerfTimer_CalcDuration(watch);
    watch->runs = false;
}
REPLACE_VOID(0x5FCD40, 0, PerfTimer_Stop, ecx)
double PerfTimer_GetDuration(Stopwatch* watch) {
    if (watch->runs) PerfTimer_CalcDuration(watch);
    return watch->duration;
}
REPLACE_VOID(0x5FCD70, 0, PerfTimer_GetDuration, ecx)
std::int64_t PerfTimer_GetCPUSpeed() {
    if (g_processorSpeed <= 0) {
        g_processorSpeed = PerfTimer_MeasureCPUSpeed();
        if (g_processorSpeed <= 0) g_processorSpeed = 1;
    }
    return g_processorSpeed;
}
REPLACE(0x5FCDA0, 0, PerfTimer_GetCPUSpeed, eax)

// The lock of a thread, made by Windows.
void* CriticalSection_Construct(void* section) { windows::Call<void>(windows::kInitSection, section); return section; }
REPLACE(0x6052A0, 0, CriticalSection_Construct, ecx)
void CriticalSection_Destruct(void* section) { windows::Call<void>(windows::kDeleteSection, section); }
REPLACE_VOID(0x6052C0, 0, CriticalSection_Destruct, ecx)

// MD5 (RFC 1321)
struct Md5 { std::uint32_t state[4], bits[2]; std::uint8_t rest[64]; };
namespace {
constexpr int kBlock = 64;
constexpr std::uint32_t kStart[4] = {0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476};
constexpr int kTurns[4][4] = {{7, 12, 17, 22}, {5, 9, 14, 20}, {4, 11, 16, 23}, {6, 10, 15, 21}};
constexpr std::uint32_t kSines[64] = {
    0xD76AA478, 0xE8C7B756, 0x242070DB, 0xC1BDCEEE, 0xF57C0FAF, 0x4787C62A, 0xA8304613, 0xFD469501, 0x698098D8, 0x8B44F7AF, 0xFFFF5BB1, 0x895CD7BE, 0x6B901122, 0xFD987193, 0xA679438E, 0x49B40821,
    0xF61E2562, 0xC040B340, 0x265E5A51, 0xE9B6C7AA, 0xD62F105D, 0x02441453, 0xD8A1E681, 0xE7D3FBC8, 0x21E1CDE6, 0xC33707D6, 0xF4D50D87, 0x455A14ED, 0xA9E3E905, 0xFCEFA3F8, 0x676F02D9, 0x8D2A4C8A,
    0xFFFA3942, 0x8771F681, 0x6D9D6122, 0xFDE5380C, 0xA4BEEA44, 0x4BDECFA9, 0xF6BB4B60, 0xBEBFBC70, 0x289B7EC6, 0xEAA127FA, 0xD4EF3085, 0x04881D05, 0xD9D4D039, 0xE6DB99E5, 0x1FA27CF8, 0xC4AC5665,
    0xF4292244, 0x432AFF97, 0xAB9423A7, 0xFC93A039, 0x655B59C3, 0x8F0CCC92, 0xFFEFF47D, 0x85845DD1, 0x6FA87E4F, 0xFE2CE6E0, 0xA3014314, 0x4E0811A1, 0xF7537E82, 0xBD3AF235, 0x2AD7D2BB, 0xEB86D391};
void CopyBytes(void* to, const void* from, std::uint32_t count) {
    for (std::uint32_t i = 0; i < count; ++i) static_cast<std::uint8_t*>(to)[i] = static_cast<const std::uint8_t*>(from)[i];
}
}  // namespace
void Md5_Transform(std::uint32_t* state, const std::uint32_t* block) {
    std::uint32_t a = state[0], b = state[1], c = state[2], d = state[3];
    for (int i = 0; i < 64; ++i) {
        std::uint32_t mixed;
        int word;
        switch (i / 16) {
            case 0: mixed = d ^ (b & (c ^ d)); word = i; break;
            case 1: mixed = c ^ (d & (b ^ c)); word = (5 * i + 1) % 16; break;
            case 2: mixed = b ^ c ^ d; word = (3 * i + 5) % 16; break;
            default: mixed = c ^ (b | ~d); word = 7 * i % 16; break;
        }
        const std::uint32_t sum = a + mixed + block[word] + kSines[i];
        const int turn = kTurns[i / 16][i % 4];
        a = d; d = c; c = b;
        b += sum << turn | sum >> (32 - turn);
    }
    state[0] += a; state[1] += b; state[2] += c; state[3] += d;
}
REPLACE_VOID(0x6452D0, 0, Md5_Transform, s0, s1)
void Md5_Init(Md5* sum) {
    for (int i = 0; i < 4; ++i) sum->state[i] = kStart[i];
    sum->bits[0] = sum->bits[1] = 0;
}
REPLACE_VOID(0x645070, 0, Md5_Init, s0)
void Md5_Update(Md5* sum, const std::uint8_t* from, std::uint32_t count) {
    const std::uint32_t before = sum->bits[0];
    sum->bits[0] += count << 3;
    if (sum->bits[0] < before) ++sum->bits[1];
    sum->bits[1] += count >> 29;
    const auto transform = [&] { Md5_Transform(sum->state, reinterpret_cast<const std::uint32_t*>(sum->rest)); };
    if (const std::uint32_t used = before >> 3 & (kBlock - 1)) {
        const std::uint32_t room = kBlock - used;
        CopyBytes(sum->rest + used, from, count < room ? count : room);
        if (count < room) return;
        transform();
        from += room;
        count -= room;
    }
    for (; count >= kBlock; from += kBlock, count -= kBlock) {
        CopyBytes(sum->rest, from, kBlock);
        transform();
    }
    CopyBytes(sum->rest, from, count);
}
REPLACE_VOID(0x6450B0, 0, Md5_Update, s0, s1, s2)
void Md5_Finish(std::uint8_t* result, Md5* sum) {
    constexpr int kLengthAt = kBlock - 8;
    int used = sum->bits[0] >> 3 & (kBlock - 1);
    const auto transform = [&] { Md5_Transform(sum->state, reinterpret_cast<const std::uint32_t*>(sum->rest)); };
    sum->rest[used++] = 0x80;
    if (used > kLengthAt) {
        while (used < kBlock) sum->rest[used++] = 0;
        transform();
        used = 0;
    }
    while (used < kLengthAt) sum->rest[used++] = 0;
    CopyBytes(sum->rest + kLengthAt, sum->bits, sizeof sum->bits);
    transform();
    CopyBytes(result, sum->state, sizeof sum->state);
    sum->state[0] = 0;  // meant to wipe all of it
}
REPLACE_VOID(0x6451E0, 0, Md5_Finish, s0, s1)
}  // namespace pvzre
