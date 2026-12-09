#include "midipixels_processor.h"
#include "midipixels_controller.h"
#include "midipixels_ids.h"
#include "public.sdk/source/main/pluginfactory.h"

using namespace Steinberg;
using namespace Steinberg::Vst;

BEGIN_FACTORY_DEF("Claude-Samuel Levine", "https://www.cslevine.com", "mailto:info@cslevine.com")

DEF_CLASS2(INLINE_UID_FROM_FUID(kMIDIPixelsProcessorUID),
    PClassInfo::kManyInstances, kVstAudioEffectClass, MIDIPIXELS_VST3_NAME,
    Vst::kDistributable, MIDIPIXELS_VST3_CATEGORY, "0.1.0.3",
    kVstVersionString, MIDIPixelsProcessor::createInstance)

DEF_CLASS2(INLINE_UID_FROM_FUID(kMIDIPixelsControllerUID),
    PClassInfo::kManyInstances, kVstComponentControllerClass, "MIDIPIXELS Controller",
    0, "", "0.1.0.3", kVstVersionString, MIDIPixelsController::createInstance)

END_FACTORY
