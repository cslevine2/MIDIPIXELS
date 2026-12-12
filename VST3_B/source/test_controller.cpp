#include "test_controller.h"
#include "test_view.h"
#include "test_ids.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
#include "pluginterfaces/vst/ivstmidicontrollers.h"
#include "pluginterfaces/base/ibstream.h"

using namespace Steinberg;

namespace Steinberg {
namespace {
constexpr Vst::ParamID kSustainParamBase = 1000;
constexpr Vst::ParamID kPitchBendParamBase = 2000;
}


tresult PLUGIN_API TestController::getState(IBStream* state) {
    if (!state)
        return kInvalidArgument;

    const tresult baseResult = EditControllerEx1::getState(state);
    if (baseResult != kResultOk)
        return baseResult;

    // Persist the editor geometry in the controller state stored by the host project.
    struct EditorState {
        int32 magic;
        int32 width;
        int32 height;
    };
    constexpr int32 kEditorStateMagic = 0x4D505831; // "MPX1"
    const EditorState editorState{kEditorStateMagic, editorWidth_, editorHeight_};
    int32 written = 0;
    return state->write(const_cast<EditorState*>(&editorState),
                        static_cast<int32>(sizeof(editorState)), &written) == kResultOk &&
                   written == static_cast<int32>(sizeof(editorState))
        ? kResultOk : kResultFalse;
}

tresult PLUGIN_API TestController::setState(IBStream* state) {
    if (!state)
        return kInvalidArgument;

    const tresult baseResult = EditControllerEx1::setState(state);
    if (baseResult != kResultOk)
        return baseResult;

    struct EditorState {
        int32 magic;
        int32 width;
        int32 height;
    };
    constexpr int32 kEditorStateMagic = 0x4D505831; // "MPX1"
    EditorState editorState{};
    int32 bytesRead = 0;
    if (state->read(&editorState, static_cast<int32>(sizeof(editorState)),
                    &bytesRead) == kResultOk &&
        bytesRead == static_cast<int32>(sizeof(editorState)) &&
        editorState.magic == kEditorStateMagic &&
        editorState.width >= 320 && editorState.width <= 8192 &&
        editorState.height >= 180 && editorState.height <= 8192) {
        editorWidth_ = editorState.width;
        editorHeight_ = editorState.height;
    }
    return kResultOk;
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
        return new TestView(editorWidth_, editorHeight_);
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
