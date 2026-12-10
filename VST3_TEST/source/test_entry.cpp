#include "test_processor.h"
#include "test_controller.h"
#include "test_ids.h"
#include "public.sdk/source/main/pluginfactory.h"

using namespace Steinberg;
using namespace Steinberg::Vst;

BEGIN_FACTORY_DEF("Claude-Samuel Levine", "https://www.cslevine.com", "mailto:info@cslevine.com")

DEF_CLASS2(INLINE_UID_FROM_FUID(kTestProcessorUID),
    PClassInfo::kManyInstances, kVstAudioEffectClass, "MIDIPIXEL test VST3",
    Vst::kDistributable, "Instrument", "0.1.0.8",
    kVstVersionString, TestProcessor::createInstance)

DEF_CLASS2(INLINE_UID_FROM_FUID(kTestControllerUID),
    PClassInfo::kManyInstances, kVstComponentControllerClass, "MIDIPIXEL Test Controller",
    0, "", "0.1.0.8", kVstVersionString, TestController::createInstance)

END_FACTORY
