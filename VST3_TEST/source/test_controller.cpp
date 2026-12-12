#include "test_controller.h"
#include "test_view.h"
#include "test_ids.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
#include "pluginterfaces/vst/ivstmidicontrollers.h"

using namespace Steinberg;

namespace Steinberg {
namespace {
constexpr Vst::ParamID kSustainParamBase = 1000;
constexpr Vst::ParamID kPitchBendParamBase = 2000;
}

tresult PLUGIN_API TestController::initialize(FUnknown* context) {
    const tresult result = EditControllerEx1::initialize(context);
    if (result != kResultOk)
        return result;

    // VST3 hosts translate incoming MIDI controllers into parameter changes.
    // Keep one parameter per MIDI channel so all 16 channels remain independent.
    for (int32 channel = 0; channel < 16; ++channel) {
        const int32 sustainId = kSustainParamBase + channel;
        const int32 pitchBendId = kPitchBendParamBase + channel;
        const String128 sustainTitle = {};
        (void)sustainTitle;
        parameters.addParameter(
            STR16("Sustain"), nullptr, Vst::kStepCountToggle, 0.0,
            Vst::ParameterInfo::kCanAutomate, sustainId);
        parameters.addParameter(
            STR16("Pitch Bend"), nullptr, Vst::kStepCountContinuous, 0.5,
            Vst::ParameterInfo::kCanAutomate, pitchBendId);
    }
    return result;
}

IPlugView* PLUGIN_API TestController::createView(FIDString name) {
    if (FIDStringsEqual(name, Vst::ViewType::kEditor))
        return new TestView();
    return nullptr;
}

tresult PLUGIN_API TestController::getMidiControllerAssignment(
    int32 busIndex, int16 channel, Vst::CtrlNumber midiControllerNumber,
    Vst::ParamID& id) {
    if (busIndex != 0 || channel < 0 || channel >= 16)
        return kResultFalse;

    if (midiControllerNumber == Vst::kCtrlSustainOnOff) {
        id = kSustainParamBase + channel;
        return kResultTrue;
    }
    if (midiControllerNumber == Vst::kPitchBend) {
        id = kPitchBendParamBase + channel;
        return kResultTrue;
    }
    return kResultFalse;
}

tresult PLUGIN_API TestController::queryInterface(const char* iid, void** obj) {
    QUERY_INTERFACE(iid, obj, Vst::IMidiMapping::iid, Vst::IMidiMapping)
    return EditControllerEx1::queryInterface(iid, obj);
}
}
