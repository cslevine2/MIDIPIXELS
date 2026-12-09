#pragma once
#include "public.sdk/source/common/pluginview.h"
#include <windows.h>

namespace Steinberg {
class MIDIPixelsView final : public CPluginView {
public:
    MIDIPixelsView();
    ~MIDIPixelsView() SMTG_OVERRIDE;
    tresult PLUGIN_API isPlatformTypeSupported(FIDString type) SMTG_OVERRIDE;
    tresult PLUGIN_API attached(void* parent, FIDString type) SMTG_OVERRIDE;
    tresult PLUGIN_API removed() SMTG_OVERRIDE;
    tresult PLUGIN_API getSize(ViewRect* size) SMTG_OVERRIDE;
    tresult PLUGIN_API onSize(ViewRect* newSize) SMTG_OVERRIDE;
private:
    HWND window_ = nullptr;
    static LRESULT CALLBACK WindowProc(HWND, UINT, WPARAM, LPARAM);
    static ATOM RegisterWindowClass();
};
}
