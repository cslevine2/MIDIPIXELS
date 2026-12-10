#pragma once
#include "public.sdk/source/vst/vstaudioeffect.h"

namespace Steinberg {
class TestProcessor final : public Vst::AudioEffect {
public:
    TestProcessor();
    static FUnknown* createInstance(void*) {
        return static_cast<Vst::IAudioProcessor*>(new TestProcessor);
    }
    tresult PLUGIN_API initialize(FUnknown* context) SMTG_OVERRIDE;
    tresult PLUGIN_API process(Vst::ProcessData& data) SMTG_OVERRIDE;
};
}
