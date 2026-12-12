#include "test_processor.h"
#include "test_ids.h"
#include "test_midi_state.h"
#include "pluginterfaces/vst/ivstevents.h"
#include "pluginterfaces/vst/ivstmidicontrollers.h"
#include <algorithm>

using namespace Steinberg;
using namespace Steinberg::Vst;

namespace Steinberg {
TestProcessor::TestProcessor() {
    setControllerClass(kTestControllerUID);
}

tresult PLUGIN_API TestProcessor::initialize(FUnknown* context) {
    const tresult result = AudioEffect::initialize(context);
    if (result != kResultOk)
        return result;

    // One VST3 event bus carrying all 16 MIDI channels (channel indices 0..15).
    addEventInput(STR16("MIDI In"), 16);
    addAudioOutput(STR16("Stereo Out"), SpeakerArr::kStereo);
    return kResultOk;
}

tresult PLUGIN_API TestProcessor::process(ProcessData& data) {
    if (data.inputEvents) {
        const int32 eventCount = data.inputEvents->getEventCount();
        for (int32 i = 0; i < eventCount; ++i) {
            Event event{};
            if (data.inputEvents->getEvent(i, event) != kResultOk)
                continue;

            if (event.type == Event::kNoteOnEvent) {
                const int channel = event.noteOn.channel;
                const int note = event.noteOn.pitch;
                if (channel >= 0 && channel < 16 && note >= 0 && note < 128) {
                    const float velocity = event.noteOn.velocity;
                    g_sustainHeld[channel][note].store(false, std::memory_order_relaxed);
                    g_channelNotes[channel][note].store(
                        velocity > 0.0f ? velocity : 0.0f, std::memory_order_relaxed);
                }
            } else if (event.type == Event::kNoteOffEvent) {
                const int channel = event.noteOff.channel;
                const int note = event.noteOff.pitch;
                if (channel >= 0 && channel < 16 && note >= 0 && note < 128) {
                    if (g_sustain[channel].load(std::memory_order_relaxed)) {
                        g_sustainHeld[channel][note].store(true, std::memory_order_relaxed);
                    } else {
                        g_sustainHeld[channel][note].store(false, std::memory_order_relaxed);
                        g_channelNotes[channel][note].store(0.0f, std::memory_order_relaxed);
                    }
                }
            } else if (event.type == Event::kLegacyMIDICCOutEvent) {
                const int channel = event.midiCCOut.channel;
                const int controller = event.midiCCOut.controlNumber;
                if (channel < 0 || channel >= 16)
                    continue;

                if (controller == kCtrlSustainOnOff) {
                    const bool sustainOn = event.midiCCOut.value >= 65;
                    const bool wasOn = g_sustain[channel].exchange(
                        sustainOn, std::memory_order_relaxed);
                    if (wasOn && !sustainOn) {
                        for (int note = 0; note < 128; ++note) {
                            if (g_sustainHeld[channel][note].exchange(
                                    false, std::memory_order_relaxed))
                                g_channelNotes[channel][note].store(
                                    0.0f, std::memory_order_relaxed);
                        }
                    }
                } else if (controller == kPitchBend) {
                    const int bend14 = (static_cast<int>(event.midiCCOut.value2 & 0x7f) << 7) |
                                       static_cast<int>(event.midiCCOut.value & 0x7f);
                    g_pitchBend[channel].store(bend14 - 8192, std::memory_order_relaxed);
                } else if (controller == kCtrlAllSoundsOff ||
                           controller == kCtrlAllNotesOff) {
                    for (int note = 0; note < 128; ++note) {
                        g_sustainHeld[channel][note].store(false, std::memory_order_relaxed);
                        g_channelNotes[channel][note].store(0.0f, std::memory_order_relaxed);
                    }
                    g_sustain[channel].store(false, std::memory_order_relaxed);
                }
            }
        }
    }

    // Silent stereo output: the plugin is a MIDI monitor, not a sound generator.
    if (!data.outputs)
        return kResultOk;

    for (int32 bus = 0; bus < data.numOutputs; ++bus) {
        AudioBusBuffers& output = data.outputs[bus];
        for (int32 channel = 0; channel < output.numChannels; ++channel) {
            if (data.symbolicSampleSize == kSample32 && output.channelBuffers32 &&
                output.channelBuffers32[channel]) {
                std::fill_n(output.channelBuffers32[channel], data.numSamples, 0.0f);
            } else if (data.symbolicSampleSize == kSample64 && output.channelBuffers64 &&
                       output.channelBuffers64[channel]) {
                std::fill_n(output.channelBuffers64[channel], data.numSamples, 0.0);
            }
        }
    }
    return kResultOk;
}
}
