#pragma once
#include <array>
#include <atomic>

namespace Steinberg {
inline std::array<std::atomic<bool>, 128> g_midiNotes{};
inline std::atomic<int> g_lastMidiNote{-1};
}
