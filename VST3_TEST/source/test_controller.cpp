#include "test_controller.h"
#include "test_view.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"

using namespace Steinberg;

namespace Steinberg {
IPlugView* PLUGIN_API TestController::createView(FIDString name) {
    if (FIDStringsEqual(name, Vst::ViewType::kEditor))
        return new TestView();
    return nullptr;
}
}
