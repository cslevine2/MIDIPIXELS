#include "midipixels_controller.h"
#include "midipixels_view.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"

using namespace Steinberg;
namespace Steinberg {
IPlugView* PLUGIN_API MIDIPixelsController::createView(FIDString name) {
    if (FIDStringsEqual(name, Vst::ViewType::kEditor)) return new MIDIPixelsView();
    return nullptr;
}
}
