// The music, in place of the library BASS (bass.dll is there for 32 bits and Windows only). Scores are played by libopenmpt, the one recording is unpacked by Tremor.
//
// The names and what the numbers mean are those of BASS 2.3, as far as the game uses them (framework/sound/, game/app/app_music.cpp).
#include <ivorbisfile.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iterator>
#include <libopenmpt/libopenmpt_ext.hpp>
#include <map>
#include <memory>
#include <sstream>
#include <vector>

#include "portable/audio.h"
#include "portable/functions.h"
#include "portable/paths.h"

namespace portable {
namespace {
enum class State : int { Stopped = 0, Plays = 1, Halted = 3 };
constexpr int kFull = 100;  // of a volume
constexpr int kRepeats = 4;

// Something that plays: a score or a recording.
class Piece {
public:
    virtual ~Piece() = default;
    State state = State::Stopped;
    int volume = kFull;
    bool repeats = false;
    bool isScore = false;
    float loudness = 0;  // it had last; it goes from there to a new one without a click

    virtual void SetPlace(std::int64_t place) = 0;
    virtual std::int64_t Place() const = 0;
    virtual void Read(Mix mix) = 0;  // writes what comes next; at the end it stops
};

// ---- a score
constexpr std::uint32_t kPlaceInScore = 0x80000000;
class Score final : public Piece {
    static constexpr int kChannels = 0x100;     // the numbers of settings from here on are volumes of channels
    static constexpr std::size_t kStep = 128;   // moments read at once: as finely the place in a row is known
    std::ostringstream log_;
    openmpt::module_ext module_;
    openmpt::ext::interactive* volumes_;
    openmpt::ext::interactive3* tempo_;
    std::map<int, int> channels_;               // volumes that the game has set
    int amplify_ = 50, scale_ = 1;
    std::int32_t order_ = 0, row_ = 0;
    std::size_t sinceRow_ = 0;

    void PassVolumes() {
        for (const auto& [channel, percent] : channels_)
            if (channel < module_.get_num_channels()) volumes_->set_channel_volume(channel, static_cast<double>(percent) / kFull);
    }
    void Follow(std::size_t moments) {
        const std::int32_t order = module_.get_current_order(), row = module_.get_current_row();
        sinceRow_ = order == order_ && row == row_ ? sinceRow_ + moments : 0;
        order_ = order;
        row_ = row;
    }
public:
    enum Setting : int { kAmplify = 0, kScale = 2, kTempo = 3, kSpeed = 4 };
    Score(const void* bytes, std::size_t size)
        : module_(bytes, size, log_, {{"seek.sync_samples", "0"}, {"play.at_end", "stop"}}), volumes_(static_cast<openmpt::ext::interactive*>(module_.get_interface(openmpt::ext::interactive_id))),
          tempo_(static_cast<openmpt::ext::interactive3*>(module_.get_interface(openmpt::ext::interactive3_id))) {
        constexpr int kStraight = 2;  // from one sample to the next, as BASS does it
        isScore = true;
        module_.set_render_param(openmpt::module::RENDER_INTERPOLATIONFILTER_LENGTH, kStraight);
    }
    void SetPlace(std::int64_t place) override {
        const auto where = static_cast<std::uint32_t>(place);
        module_.set_position_order_row(static_cast<std::int32_t>(where & 0xFFFF), static_cast<std::int32_t>(where >> 16 & 0x7FFF));
        PassVolumes();
        Follow(0);
        sinceRow_ = 0;
    }
    // The order below, above it the row in finer steps.
    std::int64_t Place() const override {
        const double tempo = module_.get_current_tempo2(), seconds = tempo > 0 ? module_.get_current_speed() * 2.5 / tempo : 1;
        const int finer = std::min(static_cast<int>(static_cast<double>(sinceRow_) / kMixRate / seconds * scale_), scale_ - 1);
        return order_ | static_cast<std::int64_t>(row_ * scale_ + finer) << 16;
    }
    void Read(Mix mix) override {
        module_.set_repeat_count(repeats ? -1 : 0);
        for (std::size_t from = 0; from < mix.size();) {
            const std::size_t wanted = std::min(kStep, (mix.size() - from) / kSides);
            const std::size_t read = module_.read_interleaved_stereo(kMixRate, wanted, mix.data() + from);
            if (read == 0) {
                state = State::Stopped;
                return;
            }
            Follow(read);
            from += read * kSides;
        }
    }
    void Set(int which, int value) {
        constexpr double kUsualAmplify = 50;
        if (which >= kChannels) {
            channels_[which - kChannels] = value;
            PassVolumes();
        } else if (which == kAmplify) {
            amplify_ = value;
            const double times = std::max(value, 1) / kUsualAmplify;
            module_.set_render_param(openmpt::module::RENDER_MASTERGAIN_MILLIBEL, static_cast<std::int32_t>(std::lround(2000 * std::log10(times))));
        } else if (which == kScale) scale_ = std::max(value, 1);
        else if (which == kTempo) tempo_->set_current_tempo2(value);
        else if (which == kSpeed) volumes_->set_current_speed(value);
    }
    int Get(int which) const {
        switch (which) {
            case kAmplify: return amplify_;
            case kScale: return scale_;
            case kTempo: return static_cast<int>(std::lround(module_.get_current_tempo2()));
            case kSpeed: return module_.get_current_speed();
            default: break;
        }
        const auto found = channels_.find(which - kChannels);
        return which >= kChannels ? found == channels_.end() ? kFull : found->second : -1;
    }
};

// ---- a recording; its places are bytes of its samples
class Recording final : public Piece {
    std::vector<char> bytes_;
    std::size_t at_ = 0;
    OggVorbis_File file_{};
    bool isOpen_ = false;
    int channels_ = 0;
    std::uint32_t rate_ = kMixRate;
    std::vector<std::int16_t> unpacked_;  // two sides, what was read but not played yet
    double inside_ = 0;                  // the place between its samples
    std::int64_t played_ = 0;

    static std::size_t ReadBytes(void* to, std::size_t size, std::size_t count, void* self) {
        auto& recording = *static_cast<Recording*>(self);
        const std::size_t whole = size ? std::min(count, (recording.bytes_.size() - recording.at_) / size) : 0;
        std::memcpy(to, recording.bytes_.data() + recording.at_, whole * size);
        recording.at_ += whole * size;
        return whole;
    }
    static int Seek(void* self, ogg_int64_t offset, int from) {
        auto& recording = *static_cast<Recording*>(self);
        const std::int64_t start = from == SEEK_SET ? 0 : static_cast<std::int64_t>(from == SEEK_CUR ? recording.at_ : recording.bytes_.size()), place = start + offset;
        if (place < 0 || place > static_cast<std::int64_t>(recording.bytes_.size())) return -1;
        recording.at_ = static_cast<std::size_t>(place);
        return 0;
    }
    static long Tell(void* self) { return static_cast<long>(static_cast<Recording*>(self)->at_); }

    std::size_t BytesASample() const { return sizeof(std::int16_t) * static_cast<std::size_t>(channels_); }
    bool ReadMore() {
        char part[4096];
        int section = 0;
        const long read = ov_read(&file_, part, sizeof part, &section);
        if (read <= 0) return false;
        for (std::size_t at = 0; at + BytesASample() <= static_cast<std::size_t>(read); at += BytesASample()) {
            std::int16_t left, right;
            std::memcpy(&left, part + at, sizeof left);
            std::memcpy(&right, part + at + (channels_ > 1 ? sizeof left : 0), sizeof right);
            unpacked_.push_back(left);
            unpacked_.push_back(right);
        }
        return true;
    }
public:
    explicit Recording(std::vector<char> bytes) : bytes_(std::move(bytes)) {
        isOpen_ = ov_open_callbacks(this, &file_, nullptr, 0, {ReadBytes, Seek, nullptr, Tell}) == 0;
        if (!isOpen_) return;
        const vorbis_info* const info = ov_info(&file_, -1);
        channels_ = info->channels;
        rate_ = static_cast<std::uint32_t>(info->rate);
    }
    ~Recording() override { if (isOpen_) ov_clear(&file_); }
    Recording(const Recording&) = delete;
    Recording& operator=(const Recording&) = delete;
    bool IsGood() const { return isOpen_ && channels_ > 0; }

    void SetPlace(std::int64_t place) override {
        played_ = place / static_cast<std::int64_t>(BytesASample());
        ov_pcm_seek(&file_, played_);
        unpacked_.clear();
        inside_ = 0;
    }
    std::int64_t Place() const override { return played_ * static_cast<std::int64_t>(BytesASample()); }
    void Read(Mix mix) override {
        const double step = static_cast<double>(rate_) / kMixRate;
        std::size_t here = 0;  // of the unpacked ones, in moments
        for (std::size_t i = 0; i < mix.size(); i += kSides) {
            while ((here + 2) * kSides > unpacked_.size()) {
                if (ReadMore()) continue;
                if (!repeats) {
                    state = State::Stopped;
                    SetPlace(0);
                    return;
                }
                ov_pcm_seek(&file_, 0);
                played_ = -static_cast<std::int64_t>(unpacked_.size() / kSides - here);
            }
            for (int side = 0; side < kSides; ++side) {
                const auto at = [&](std::size_t moment) { return static_cast<double>(unpacked_[moment * kSides + static_cast<std::size_t>(side)]); };
                mix[i + static_cast<std::size_t>(side)] = static_cast<float>((at(here) * (1 - inside_) + at(here + 1) * inside_) / 32768);
            }
            inside_ += step;
            const auto whole = static_cast<std::size_t>(inside_);
            inside_ -= static_cast<double>(whole);
            here += whole;
            played_ += static_cast<std::int64_t>(whole);
        }
        unpacked_.erase(unpacked_.begin(), unpacked_.begin() + static_cast<std::ptrdiff_t>(std::min(here * kSides, unpacked_.size())));
    }
};

// ---- all of them, by the number the game got
std::map<std::uint32_t, std::unique_ptr<Piece>> g_pieces;
std::uint32_t g_last = 0;
int g_scoreVolume = kFull, g_recordingVolume = kFull;

Piece* Find(std::uint32_t handle) {
    const auto found = g_pieces.find(handle);
    return found == g_pieces.end() ? nullptr : found->second.get();
}
Score* FindScore(std::uint32_t handle) { return dynamic_cast<Score*>(Find(handle)); }
std::uint32_t Add(std::unique_ptr<Piece> piece) {
    const auto held = HoldAudio();
    g_pieces.emplace(++g_last, std::move(piece));
    return g_last;
}
void AddMusic(Mix mix) {
    static std::vector<float> one;
    for (const auto& [handle, piece] : g_pieces) {
        if (piece->state != State::Plays) continue;
        one.assign(mix.size(), 0.0f);
        piece->Read(one);
        const float wanted = static_cast<float>(piece->volume * (piece->isScore ? g_scoreVolume : g_recordingVolume)) / (kFull * kFull);
        const float change = (wanted - piece->loudness) / static_cast<float>(mix.size() / kSides);
        for (std::size_t i = 0; i < mix.size(); ++i) {
            if (i % kSides == 0) piece->loudness += change;
            mix[i] += one[i] * piece->loudness;
        }
        piece->loudness = wanted;
    }
}

int Start(int, int, int, void*, const void*) { return PlayFrom(Source::Music, AddMusic); }
int Yes() { return 1; }
int No() { return 0; }
int SetVolumeOfAll(int which, int percent) {
    constexpr int kRecordings = 5, kScores = 6;
    const auto held = HoldAudio();
    if (which == kRecordings) g_recordingVolume = percent;
    else if (which == kScores) g_scoreVolume = percent;
    return 1;
}

int Play(std::uint32_t handle, int fromStart) {
    const auto held = HoldAudio();
    Piece* const piece = Find(handle);
    if (!piece) return 0;
    if (fromStart) piece->SetPlace(0);
    if (piece->state == State::Stopped) piece->loudness = 0;
    piece->state = State::Plays;
    return 1;
}
int SetState(std::uint32_t handle, State state) {
    const auto held = HoldAudio();
    Piece* const piece = Find(handle);
    if (!piece) return 0;
    piece->state = state;
    return 1;
}
int Stop(std::uint32_t handle) { return SetState(handle, State::Stopped); }
int Halt(std::uint32_t handle) { return SetState(handle, State::Halted); }
int StateOf(std::uint32_t handle) {
    const auto held = HoldAudio();
    const Piece* const piece = Find(handle);
    return static_cast<int>(piece ? piece->state : State::Stopped);
}
int SetSound(std::uint32_t handle, int, int percent, int) {  // at which rate and on which side: the game always leaves both
    constexpr int kAsItIs = -1;
    const auto held = HoldAudio();
    Piece* const piece = Find(handle);
    if (!piece) return 0;
    if (percent != kAsItIs) piece->volume = std::clamp(percent, 0, kFull);
    return 1;
}
int SetFlags(std::uint32_t handle, std::uint32_t flags) {
    const auto held = HoldAudio();
    Piece* const piece = Find(handle);
    if (!piece) return 0;
    piece->repeats = (flags & kRepeats) != 0;
    return 1;
}
int SetPlace(std::uint32_t handle, std::int64_t place) {
    const auto held = HoldAudio();
    Piece* const piece = Find(handle);
    if (!piece) return 0;
    if (piece->isScore && !(static_cast<std::uint32_t>(place) & kPlaceInScore)) return 0;  // in bytes: not for scores
    piece->SetPlace(place);
    return 1;
}
std::int64_t PlaceOf(std::uint32_t handle) {
    const auto held = HoldAudio();
    const Piece* const piece = Find(handle);
    return piece ? piece->Place() : -1;
}

std::uint32_t LoadScore(int, const void* bytes, std::uint32_t, std::uint32_t size, std::uint32_t flags, std::uint32_t) {
    try {
        auto score = std::make_unique<Score>(bytes, size);
        score->repeats = (flags & kRepeats) != 0;
        return Add(std::move(score));
    } catch (const openmpt::exception&) {
        return 0;
    }
}
std::uint32_t LoadRecording(int isMemory, const char* data, std::uint32_t, std::uint32_t size, std::uint32_t flags) {
    std::vector<char> bytes;
    if (isMemory) bytes.assign(data, data + size);
    else {
        std::ifstream file(SystemPath(data), std::ios::binary);
        bytes.assign(std::istreambuf_iterator<char>(file), {});
    }
    auto recording = std::make_unique<Recording>(std::move(bytes));
    if (!recording->IsGood()) return 0;
    recording->repeats = (flags & kRepeats) != 0;
    return Add(std::move(recording));
}
int Unload(std::uint32_t handle) {
    const auto held = HoldAudio();
    return g_pieces.erase(handle) != 0;
}
int SetSetting(std::uint32_t handle, int which, int value) {
    const auto held = HoldAudio();
    Score* const score = FindScore(handle);
    if (score) score->Set(which, value);
    return score != nullptr;
}
int SettingOf(std::uint32_t handle, int which) {
    const auto held = HoldAudio();
    const Score* const score = FindScore(handle);
    return score ? score->Get(which) : -1;
}
int PlaceInScore(std::uint32_t handle) {
    const auto held = HoldAudio();
    const Score* const score = FindScore(handle);
    return score ? static_cast<int>(score->Place()) : -1;
}
}  // namespace

Functions MusicLibrary() {
    static const Named kFunctions[] = {
        {"BASS_Init", Start}, {"BASS_Free", Yes}, {"BASS_Stop", Yes}, {"BASS_Start", Yes}, {"BASS_SetVolume", Yes}, {"BASS_SetConfig", SetVolumeOfAll}, {"BASS_ErrorGetCode", No},
        {"BASS_ChannelPlay", Play}, {"BASS_ChannelStop", Stop}, {"BASS_ChannelPause", Halt}, {"BASS_ChannelIsActive", StateOf}, {"BASS_ChannelSetAttributes", SetSound},
        {"BASS_ChannelSetFlags", SetFlags}, {"BASS_ChannelSetPosition", SetPlace}, {"BASS_ChannelGetPosition", PlaceOf}, {"BASS_MusicLoad", LoadScore}, {"BASS_MusicFree", Unload},
        {"BASS_MusicSetAttribute", SetSetting}, {"BASS_MusicGetAttribute", SettingOf}, {"BASS_MusicGetOrderPosition", PlaceInScore}, {"BASS_StreamCreateFile", LoadRecording},
        {"BASS_StreamFree", Unload},
        // The game looks whether these are there, too, but never calls them.
        {"BASS_GetConfig", No}, {"BASS_GetVolume", No}, {"BASS_GetInfo", No}, {"BASS_GetVersion", No}, {"BASS_ChannelGetAttributes", No}, {"BASS_ChannelSlideAttributes", No},
        {"BASS_ChannelIsSliding", No}, {"BASS_ChannelGetLevel", No}, {"BASS_ChannelSetSync", No}, {"BASS_ChannelRemoveSync", No}, {"BASS_ChannelGetData", No}, {"BASS_FXSetParameters", No},
        {"BASS_FXGetParameters", No}, {"BASS_ChannelSetFX", No}, {"BASS_ChannelRemoveFX", No}, {"BASS_MusicGetOrders", No}, {"BASS_SampleLoad", No}, {"BASS_SampleFree", No},
        {"BASS_SampleSetInfo", No}, {"BASS_SampleGetInfo", No}, {"BASS_SampleGetChannel", No}, {"BASS_SampleStop", No}, {"BASS_PluginLoad", No}, {"BASS_ChannelGetLength", No}, {"BASS_ChannelPreBuf", No},
    };
    return kFunctions;
}
}  // namespace portable
