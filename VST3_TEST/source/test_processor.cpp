#include "test_processor.h"
#include "test_ids.h"
#include "test_midi_state.h"
#include "pluginterfaces/vst/ivstevents.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include <algorithm>
#include <cmath>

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
    // MIDI CC64 and pitch bend arrive through the host's parameter mapping,
    // not as kLegacyMIDICCOutEvent. Apply the latest value for each channel.
    if (data.inputParameterChanges) {
        const int32 queueCount = data.inputParameterChanges->getParameterCount();
        for (int32 i = 0; i < queueCount; ++i) {
            IParamValueQueue* queue = data.inputParameterChanges->getParameterData(i);
            if (!queue || queue->getPointCount() <= 0)
                continue;

            ParamValue normalized = 0.0;
            int32 sampleOffset = 0;
            if (queue->getPoint(queue->getPointCount() - 1, sampleOffset, normalized) != kResultOk)
                continue;

            const ParamID id = queue->getParameterId();
            if (id >= 1000 && id < 1016) {
                const int channel = id - 1000;
                const bool sustainOn = normalized >= 0.5;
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
            } else if (id >= 2000 && id < 2016) {
                const int channel = id - 2000;
                const int bend14 = static_cast<int>(std::lround(
                    std::clamp(normalized, 0.0, 1.0) * 16383.0));
                g_pitchBend[channel].store(bend14 - 8192, std::memory_order_relaxed);
            }
        }
    }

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
