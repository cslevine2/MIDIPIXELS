#pragma once
#include <array>
#include <atomic>

namespace Steinberg {
// MIDI channel (0..15), then note number (0..127).
inline std::array<std::array<std::atomic<float>, 128>, 16> g_channelNotes{};
inline std::atomic<int> g_lastMidiChannel{-1};
inline std::atomic<int> g_lastMidiNote{-1};
}
