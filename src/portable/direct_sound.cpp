// The short sounds, in place of DirectSound: every buffer is one playing copy of some samples, and all are added together.
#include <algorithm>
#include <cmath>
#include <cstring>
#include <memory>
#include <set>
#include <vector>

#include "portable/audio.h"
#include "portable/objects.h"

namespace portable {
namespace {
struct Format {
    std::uint16_t kind, channels;
    std::uint32_t rate, bytesASecond;
    std::uint16_t bytesASample, bits;  // a sample: of all channels at one moment
};
struct Wish { std::uint32_t size, flags, bytes, unused; const Format* format; };  // for a new buffer
constexpr int kBothSidesEqual = 0;

struct Buffer : Object {
    std::shared_ptr<std::vector<std::uint8_t>> bytes;  // the same for all copies of one sound
    Format format;
    std::uint32_t rate;    // at which it is played
    double place = 0;      // in samples
    bool plays = false, repeats = false;
    float left = 1, right = 1;
    int volume = 0, side = kBothSidesEqual;  // hundredths of a decibel
    Buffer(std::shared_ptr<std::vector<std::uint8_t>> bytes, const Format& format);
    std::size_t Count() const { return format.bytesASample ? bytes->size() / format.bytesASample : 0; }
    float At(std::size_t sample, int channel) const {
        const std::uint8_t* const from = bytes->data() + sample * format.bytesASample;
        if (format.bits == 8) return (static_cast<float>(from[channel]) - 128.0f) / 128.0f;
        std::int16_t value;
        std::memcpy(&value, from + channel * sizeof value, sizeof value);
        return static_cast<float>(value) / 32768.0f;
    }
    void Weigh() {
        const auto share = [](int hundredths) { return hundredths <= -10000 ? 0.0f : std::pow(10.0f, static_cast<float>(hundredths) / 2000.0f); };
        left = share(volume) * (side > 0 ? share(-side) : 1.0f);
        right = share(volume) * (side < 0 ? share(side) : 1.0f);
    }
};
std::set<Buffer*> g_playing;

// Between two samples it goes straight from one to the other.
void AddOne(Buffer& buffer, Mix mix) {
    const std::size_t count = buffer.Count();
    const double step = static_cast<double>(buffer.rate) / kMixRate;
    const int second = buffer.format.channels > 1 ? 1 : 0;
    for (std::size_t i = 0; i < mix.size(); i += kSides) {
        if (buffer.place >= static_cast<double>(count)) {
            buffer.place = count && buffer.repeats ? std::fmod(buffer.place, static_cast<double>(count)) : 0;
            if (!buffer.repeats || !count) {
                buffer.plays = false;
                return;
            }
        }
        const auto here = static_cast<std::size_t>(buffer.place);
        const std::size_t next = here + 1 < count ? here + 1 : buffer.repeats ? 0 : here;
        const auto between = static_cast<float>(buffer.place - static_cast<double>(here));
        const auto at = [&](int channel) { return buffer.At(here, channel) * (1 - between) + buffer.At(next, channel) * between; };
        mix[i] += at(0) * buffer.left;
        mix[i + 1] += at(second) * buffer.right;
        buffer.place += step;
    }
}
void AddSounds(Mix mix) {
    for (Buffer* const buffer : g_playing) AddOne(*buffer, mix);
    std::erase_if(g_playing, [](const Buffer* buffer) { return !buffer->plays; });
}

// ---- a buffer
int Play(Buffer* buffer, int, int, int how) {
    constexpr int kRepeats = 1;
    const auto held = HoldAudio();
    buffer->plays = true;
    buffer->repeats = (how & kRepeats) != 0;
    g_playing.insert(buffer);
    return kWentWell;
}
int Stop(Buffer* buffer) {
    const auto held = HoldAudio();
    buffer->plays = false;
    g_playing.erase(buffer);
    return kWentWell;
}
int SetPlace(Buffer* buffer, std::uint32_t bytes) {
    const auto held = HoldAudio();
    buffer->place = buffer->format.bytesASample ? bytes / buffer->format.bytesASample : 0;
    return kWentWell;
}
int SetVolume(Buffer* buffer, int volume) {
    const auto held = HoldAudio();
    buffer->volume = volume;
    buffer->Weigh();
    return kWentWell;
}
int SetSide(Buffer* buffer, int side) {
    const auto held = HoldAudio();
    buffer->side = side;
    buffer->Weigh();
    return kWentWell;
}
int SetRate(Buffer* buffer, std::uint32_t rate) {
    const auto held = HoldAudio();
    buffer->rate = rate ? rate : buffer->format.rate;
    return kWentWell;
}
int TellRate(Buffer* buffer, std::uint32_t* rate) {
    *rate = buffer->rate;
    return kWentWell;
}
int TellState(Buffer* buffer, std::uint32_t* state) {
    constexpr std::uint32_t kPlays = 1, kRepeats = 4;
    const auto held = HoldAudio();
    *state = !buffer->plays ? 0 : buffer->repeats ? kPlays | kRepeats : kPlays;
    return kWentWell;
}
int TellFormat(Buffer* buffer, Format* format, std::uint32_t room, std::uint32_t* written) {
    const std::uint32_t size = std::min(room, static_cast<std::uint32_t>(sizeof *format));
    if (format) std::memcpy(format, &buffer->format, size);
    if (written) *written = format ? size : static_cast<std::uint32_t>(sizeof *format);
    return kWentWell;
}
int SetFormat(Buffer*, const Format*) { return kWentWell; }  // of the one that all are added into: it stays as it is (audio.h)
int Lock(Buffer* buffer, std::uint32_t from, std::uint32_t length, void** first, std::uint32_t* firstLength, void** second, std::uint32_t* secondLength, int) {
    const auto size = static_cast<std::uint32_t>(buffer->bytes->size());
    if (from > size) return kFailed;
    *first = buffer->bytes->data() + from;
    *firstLength = std::min(length, size - from);
    if (second) *second = nullptr;
    if (secondLength) *secondLength = 0;
    return kWentWell;
}
int Unlock(Buffer*, void*, std::uint32_t, void*, std::uint32_t) { return kWentWell; }

void EndBuffer(Object* object) {
    auto* const buffer = static_cast<Buffer*>(object);
    Stop(buffer);
    delete buffer;
}
void* const* BufferTable() {
    static const auto table = MakeTable<21>({
        {kAskFor, AnswerSelf}, {kHold, Hold}, {kLeave, LeaveObject}, {0x14, TellFormat}, {0x20, TellRate}, {0x24, TellState}, {0x2C, Lock}, {0x30, Play}, {0x34, SetPlace}, {0x38, SetFormat},
        {0x3C, SetVolume}, {0x40, SetSide}, {0x44, SetRate}, {0x48, Stop}, {0x4C, Unlock},
    });
    return table.data();
}
Buffer::Buffer(std::shared_ptr<std::vector<std::uint8_t>> bytes, const Format& format) : Object(BufferTable(), EndBuffer), bytes(std::move(bytes)), format(format), rate(format.rate) {}

// ---- the device
int MakeBuffer(Object*, const Wish* wish, void** buffer, void*) {
    constexpr Format kUsual{1, kSides, kMixRate, kMixRate * 4, 4, 16};
    const Format& format = wish->format ? *wish->format : kUsual;
    const std::uint8_t silence = format.bits == 8 ? 0x80 : 0;
    *buffer = new Buffer(std::make_shared<std::vector<std::uint8_t>>(wish->bytes, silence), format);
    return kWentWell;
}
int CopyBuffer(Object*, const Buffer* from, void** copy) {
    auto* const made = new Buffer(from->bytes, from->format);
    made->volume = from->volume;
    made->side = from->side;
    made->Weigh();
    *copy = made;
    return kWentWell;
}
int Cooperate(Object*, void*, int) { return kWentWell; }
int Start(const void*, void** device, void*) {
    static const auto table = MakeTable<11>({{kAskFor, AnswerSelf}, {kHold, Hold}, {kLeave, LeaveObject}, {0xC, MakeBuffer}, {0x14, CopyBuffer}, {0x18, Cooperate}});
    if (!PlayFrom(Source::Sounds, AddSounds)) return kFailed;
    *device = new Object(table.data(), [](Object* ended) { delete ended; });
    return kWentWell;
}
}  // namespace

Functions DirectSoundLibrary() {
    static const Named kFunctions[] = {{"DirectSoundCreate", Start}};
    return kFunctions;
}
}  // namespace portable
