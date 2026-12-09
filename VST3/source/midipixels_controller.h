#pragma once
#include "public.sdk/source/vst/vsteditcontroller.h"

namespace Steinberg {
class MIDIPixelsController final : public Vst::EditControllerEx1 {
public:
    static FUnknown* createInstance(void*) {
        return static_cast<Vst::IEditController*>(new MIDIPixelsController);
    }
    IPlugView* PLUGIN_API createView(FIDString name) SMTG_OVERRIDE;
};
}
