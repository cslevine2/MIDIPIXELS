#include "test_processor.h"
#include "test_ids.h"
#include "test_midi_state.h"
#include "pluginterfaces/vst/ivstevents.h"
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

    addEventInput(STR16("MIDI In"), 1);
    addAudioOutput(STR16("Stereo Out"), SpeakerArr::kStereo);
    return kResultOk;
}

tresult PLUGIN_API TestProcessor::process(ProcessData& data) {
    // Record incoming MIDI note events for the editor's test LED.
    if (data.inputEvents) {
        const int32 eventCount = data.inputEvents->getEventCount();
        for (int32 i = 0; i < eventCount; ++i) {
            Event event{};
            if (data.inputEvents->getEvent(i, event) != kResultOk)
                continue;

            if (event.type == Event::kNoteOnEvent && event.noteOn.pitch >= 0 &&
                event.noteOn.pitch < 128) {
                const int note = event.noteOn.pitch;
                if (event.noteOn.velocity > 0.0f) {
                    g_midiNotes[note].store(true, std::memory_order_relaxed);
                    g_lastMidiNote.store(note, std::memory_order_relaxed);
                } else {
                    g_midiNotes[note].store(false, std::memory_order_relaxed);
                }
            } else if (event.type == Event::kNoteOffEvent && event.noteOff.pitch >= 0 &&
                       event.noteOff.pitch < 128) {
                g_midiNotes[event.noteOff.pitch].store(false, std::memory_order_relaxed);
            }
        }
    }

    // This is a silent instrument: clear every output sample.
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
