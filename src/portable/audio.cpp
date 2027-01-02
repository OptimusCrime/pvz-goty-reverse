// See audio.h.
#include "portable/audio.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <vector>

namespace portable {
namespace {
std::mutex g_lock;
std::array<void (*)(Mix), 2> g_sources{};
SDL_AudioStream* g_stream = nullptr;

void SDLCALL Fill(void*, SDL_AudioStream* stream, int wanted, int) {
    static std::vector<float> mixed;
    const std::size_t count = static_cast<std::size_t>(std::max(wanted, 0)) / (sizeof(float) * kSides) * kSides;
    if (count == 0) return;
    mixed.assign(count, 0.0f);
    {
        const std::scoped_lock held(g_lock);
        for (const auto add : g_sources)
            if (add) add(mixed);
    }
    for (float& sample : mixed) sample = std::clamp(sample, -1.0f, 1.0f);
    SDL_PutAudioStreamData(stream, mixed.data(), static_cast<int>(mixed.size() * sizeof(float)));
}
// Without loudspeakers SDL counts the time all the same, so that the drums still find their bar.
bool Open() {
    if (g_stream) return true;
    SDL_SetHint(SDL_HINT_AUDIO_DEVICE_SAMPLE_FRAMES, "1024");  // about 23 ms
    const SDL_AudioSpec kind{SDL_AUDIO_F32, kSides, kMixRate};
    for (const char* const driver : {static_cast<const char*>(nullptr), "dummy"}) {
        if (driver) {
            SDL_QuitSubSystem(SDL_INIT_AUDIO);
            SDL_SetHint(SDL_HINT_AUDIO_DRIVER, driver);
        }
        if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) continue;
        g_stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &kind, Fill, nullptr);
        if (g_stream) return SDL_ResumeAudioStreamDevice(g_stream);
    }
    SDL_Log("no sound: %s", SDL_GetError());
    return false;
}
}  // namespace

bool PlayFrom(Source source, void (*add)(Mix)) {
    {
        const auto held = HoldAudio();
        g_sources[static_cast<std::size_t>(source)] = add;
    }
    return Open();
}
std::unique_lock<std::mutex> HoldAudio() { return std::unique_lock(g_lock); }
}  // namespace portable
