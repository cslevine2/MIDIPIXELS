#pragma once
#include "public.sdk/source/vst/vsteditcontroller.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"

namespace Steinberg {
class TestController final : public Vst::EditControllerEx1, public Vst::IMidiMapping {
public:
    static FUnknown* createInstance(void*) {
        return static_cast<Vst::IEditController*>(new TestController);
    }
    tresult PLUGIN_API initialize(FUnknown* context) SMTG_OVERRIDE;
    tresult PLUGIN_API getState(IBStream* state) SMTG_OVERRIDE;
    tresult PLUGIN_API setState(IBStream* state) SMTG_OVERRIDE;
    IPlugView* PLUGIN_API createView(FIDString name) SMTG_OVERRIDE;
    tresult PLUGIN_API getMidiControllerAssignment(
        int32 busIndex, int16 channel, Vst::CtrlNumber midiControllerNumber,
        Vst::ParamID& id) SMTG_OVERRIDE;

    // IMidiMapping is a second FUnknown interface: delegate reference counting
    // to the EditController implementation, as in Steinberg's AGain example.
    DELEGATE_REFCOUNT(Vst::EditController)
    tresult PLUGIN_API queryInterface(const char* iid, void** obj) SMTG_OVERRIDE;
private:
    // Keep the editor dimensions in the controller, which survives editor close/reopen.
    int32 editorWidth_ = 0;
    int32 editorHeight_ = 0;
    int32 percussionColor_ = static_cast<int32>(RGB(255, 255, 255));
    int32 percussionColor_ = static_cast<int32>(RGB(255, 255, 255));
};
}
