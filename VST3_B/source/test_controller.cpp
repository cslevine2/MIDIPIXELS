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

    // Own versioned controller state. EditControllerEx1 does not implement
    // state serialization; do not delegate to its kNotImplemented stub.
    struct PluginState {
        int32 magic;
        int32 version;
        int32 flags;
        int32 width;
        int32 height;
        int32 percussionColor;
    };
    constexpr int32 kStateMagic = 0x4D505832; // "MPX2"
    constexpr int32 kHasGeometry = 1;
    constexpr int32 kHasPercussionColor = 2;
    const PluginState saved{
        kStateMagic, 2, kHasGeometry | kHasPercussionColor,
        editorWidth_, editorHeight_, percussionColor_
    };
    int32 written = 0;
    const tresult result = state->write(
        const_cast<PluginState*>(&saved),
        static_cast<int32>(sizeof(saved)), &written);
    return result == kResultOk && written == static_cast<int32>(sizeof(saved))
        ? kResultOk : kResultFalse;
}

tresult PLUGIN_API TestController::setState(IBStream* state) {
    if (!state)
        return kInvalidArgument;

    int32 magic = 0;
    int32 bytesRead = 0;
    if (state->read(&magic, sizeof(magic), &bytesRead) != kResultOk ||
        bytesRead != sizeof(magic))
        return kResultOk; // Empty/unknown state: keep INI-derived defaults.

    constexpr int32 kStateMagicV1 = 0x4D505831; // "MPX1"
    constexpr int32 kStateMagicV2 = 0x4D505832; // "MPX2"
    if (magic == kStateMagicV1) {
        struct LegacyEditorState { int32 width; int32 height; } legacy{};
        bytesRead = 0;
        if (state->read(&legacy, sizeof(legacy), &bytesRead) == kResultOk &&
            bytesRead == sizeof(legacy)) {
            if (legacy.width >= 320 && legacy.width <= 8192) editorWidth_ = legacy.width;
            if (legacy.height >= 180 && legacy.height <= 8192) editorHeight_ = legacy.height;
        }
        return kResultOk;
    }
    if (magic != kStateMagicV2)
        return kResultOk;

    struct PluginStateTail {
        int32 version;
        int32 flags;
        int32 width;
        int32 height;
        int32 percussionColor;
    } saved{};
    bytesRead = 0;
    if (state->read(&saved, sizeof(saved), &bytesRead) != kResultOk ||
        bytesRead != sizeof(saved) || saved.version != 2)
        return kResultOk;

    if ((saved.flags & 1) != 0) {
        if (saved.width >= 320 && saved.width <= 8192) editorWidth_ = saved.width;
        if (saved.height >= 180 && saved.height <= 8192) editorHeight_ = saved.height;
    }
    if ((saved.flags & 2) != 0)
        percussionColor_ = saved.percussionColor;
    return kResultOk;
}

tresult PLUGIN_API TestController::initialize(FUnknown* context) {
    const tresult result = EditControllerEx1::initialize(context);
    if (result != kResultOk)
        return result;

    // First-instance fallback: read the INI once. Host-restored state, when present, overrides it.\n    percussionColor_ = getIniPercussionColor();\n\n    // VST3 hosts translate incoming MIDI controllers into parameter changes.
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
        return new TestView(editorWidth_, editorHeight_, percussionColor_);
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
