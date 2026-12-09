#pragma once
#include <atomic>
#include <cstdint>

namespace MidipixelsVst {
struct SharedState {
    std::atomic<uint8_t> notes[16][128]{};
    std::atomic<uint8_t> velocity[16][128]{};
    std::atomic<int> pitchBend[16]{};
    std::atomic<uint8_t> sustain[16]{};
    std::atomic<uint8_t> expression[16]{};
    std::atomic<uint8_t> pan[16]{};
};
inline SharedState g_state;
}
