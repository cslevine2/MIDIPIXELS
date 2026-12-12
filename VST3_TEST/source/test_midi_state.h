#pragma once
#include <array>
#include <atomic>

namespace Steinberg {
// MIDI channel (0..15), then note number (0..127).
inline std::array<std::array<std::atomic<float>, 128>, 16> g_channelNotes{};
inline std::array<std::array<std::atomic<bool>, 128>, 16> g_sustainHeld{};
inline std::array<std::atomic<bool>, 16> g_sustain{};
inline std::array<std::atomic<int>, 16> g_pitchBend{}; // -8192..+8191
}
