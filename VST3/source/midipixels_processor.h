#pragma once
#include "public.sdk/source/vst/vstaudioeffect.h"
#include <cstring>

namespace Steinberg {
class MIDIPixelsProcessor final : public Vst::AudioEffect {
public:
    MIDIPixelsProcessor();
    static FUnknown* createInstance(void*) { return static_cast<Vst::IAudioProcessor*>(new MIDIPixelsProcessor); }
    tresult PLUGIN_API initialize(FUnknown* context) SMTG_OVERRIDE;
    tresult PLUGIN_API process(Vst::ProcessData& data) SMTG_OVERRIDE;
};
}
