#pragma once
#include "pluginterfaces/base/funknown.h"
#include "pluginterfaces/vst/vsttypes.h"

namespace Steinberg {
static const FUID kMIDIPixelsProcessorUID (0x4D505831, 0xA0014A11, 0x923A0101, 0x00000001);
static const FUID kMIDIPixelsControllerUID (0x4D505832, 0xA0014A11, 0x923A0101, 0x00000001);
}
#define MIDIPIXELS_VST3_CATEGORY "Fx|Analyzer"
#define MIDIPIXELS_VST3_NAME "MIDIPIXELS"
