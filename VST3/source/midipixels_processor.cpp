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
    addEventInput(STR16("MIDIPIXELS"), 16);
    return kResultOk;
}

tresult PLUGIN_API MIDIPixelsProcessor::process(ProcessData& data) {
    if (!data.inputEvents) return kResultOk;
    const int32 count = data.inputEvents->get再EventCount();
    for (int32 i = 0; i < count; ++i) {
        Event e{};
        if (data.inputEvents->getEvent(i, e) != kResultOk) continue;
        if (e.busIndex != 0 || e.channel < 0 || e.channel >= 16) continue;
        const int ch = e.channel;
        switch (e.type) {
        case Event::kNoteOnEvent:
            if (e.noteOn.pitch < 128) {
                if (e.noteOn.velocity > 0.0f) {
                    MidipixelsVst::g_state.velocity[ch][e.noteOn.pitch].store(
                        static_cast<uint8_t>(e.noteOn.velocity * 127.0f));
                    MidipixelsVst::g_state.notes[ch][e.noteOn.pitch].store(1);
                } else MidipixelsVst::g_state.notes[ch][e.noteOn.pitch].store(0);
            }
            break;
        case Event::kNoteOffEvent:
            if (e.noteOff.pitch < 128) MidipixelsVst::g_state.notes[ch][e.noteOff.pitch].store(0);
            break;
        case Event::kLegacyMIDICCOutEvent: {
            const int cc = e.midiCCOut.controlNumber;
            const int value = e.midiCCOut.value;
            if (cc == 64) MidipixelsVst::g_state.sustain[ch].store(value);
            else if (cc == 11) MidipixelsVst::g_state.expression[ch].store(value);
            else if (cc == 10) MidipixelsVst::g_state.pan[ch].store(value);
            break;
        }
        case Event::kDataEvent:
            break;
        default:
            break;
        }
    }
    return kResultOk;
}
}
