#pragma once
// The one way to the loudspeakers. Sounds (direct_sound.cpp) and music (music.cpp) each add theirs to what is heard next, on a thread of SDL.
#include <mutex>
#include <span>

namespace portable {
constexpr int kMixRate = 44100, kSides = 2;
using Mix = std::span<float>;  // left and right in turn, loudest 1

enum class Source { Sounds, Music };
// `add` is called with the lock held whenever more is needed. The loudspeakers are opened with the first. False: there are none, and nothing ever is asked for.
bool PlayFrom(Source source, void (*add)(Mix));

// Held by whoever changes something that is being played.
std::unique_lock<std::mutex> HoldAudio();
}  // namespace portable
