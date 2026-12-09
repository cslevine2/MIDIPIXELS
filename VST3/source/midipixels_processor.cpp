#include "midipixels_processor.h"
#include "midipixels_ids.h"
#include "midipixels_shared.h"
#include "pluginterfaces/vst/ivstevents.h"

using namespace Steinberg;
using namespace Steinberg::Vst;

namespace Steinberg {
MIDIPixelsProcessor::MIDIPixelsProcessor() { setControllerClass(kMIDIPixelsControllerUID); }

tresult PLUGIN_API MIDIPixelsProcessor::initialize(FUnknown* context) {
    tresult r = AudioEffect::initialize(context);
    if (r != kResultOk) return r;

    addEventInput(STR16("MIDIPIXELS MIDI In"), 1);
    addAudioOutput(STR16("MIDIPIXELS Silent Output"), SpeakerArr::kStereo);
    return kResultOk;
}

tresult PLUGIN_API MIDIPixelsProcessor::process(ProcessData& data) {
    if (data.numOutputs > 0 && data.outputs) {
        for (int32 bus = 0; bus < data.numOutputs; ++bus) {
            AudioBusBuffers& output = data.outputs[bus];
            for (int32 channel = 0; channel < output.numChannels; ++channel) {
                if (output.channelBuffers32 && output.channelBuffers32[channel])
                    memset(output.channelBuffers32[channel], 0,
                           sizeof(Sample32) * data.numSamples);
                if (output.channelBuffers64 && output.channelBuffers64[channel])
                    memset(output.channelBuffers64[channel], 0,
                           sizeof(Sample64) * data.numSamples);
            }
        }
    }

    if (!data.inputEvents) return kResultOk;
    const int32 count = data.inputEvents->getEventCount();
    for (int32 i = 0; i < count; ++i) {
        Event e{};
        if (data.inputEvents->getEvent(i, e) != kResultOk || e.busIndex != 0) continue;
        int ch = -1;
        switch (e.type) {
        case Event::kNoteOnEvent:
            ch = e.noteOn.channel;
            if (ch < 0 || ch >= 16 || e.noteOn.pitch < 0 || e.noteOn.pitch >= 128) break;
            if (e.noteOn.velocity > 0.0f) {
                MidipixelsVst::g_state.velocity[ch][e.noteOn.pitch].store(
                    static_cast<uint8_t>(e.noteOn.velocity * 127.0f));
                MidipixelsVst::g_state.notes[ch][e.noteOn.pitch].store(1);
            } else {
                MidipixelsVst::g_state.notes[ch][e.noteOn.pitch].store(0);
            }
            break;
        case Event::kNoteOffEvent:
            ch = e.noteOff.channel;
            if (ch >= 0 && ch < 16 && e.noteOff.pitch >= 0 && e.noteOff.pitch < 128)
                MidipixelsVst::g_state.notes[ch][e.noteOff.pitch].store(0);
            break;
        case Event::kLegacyMIDICCOutEvent:
            ch = e.midiCCOut.channel;
            if (ch < 0 || ch >= 16) break;
            if (e.midiCCOut.controlNumber == 64)
                MidipixelsVst::g_state.sustain[ch].store(e.midiCCOut.value);
            else if (e.midiCCOut.controlNumber == 11)
                MidipixelsVst::g_state.expression[ch].store(e.midiCCOut.value);
            else if (e.midiCCOut.controlNumber == 10)
                MidipixelsVst::g_state.pan[ch].store(e.midiCCOut.value);
            break;
        default:
            break;
        }
    }
    return kResultOk;
}
}
