#pragma once
#include "public.sdk/source/common/pluginview.h"
#include <windows.h>

namespace Steinberg {
class TestView final : public CPluginView {
public:
    TestView();
    ~TestView() SMTG_OVERRIDE;
    tresult PLUGIN_API isPlatformTypeSupported(FIDString type) SMTG_OVERRIDE;
    tresult PLUGIN_API attached(void* parent, FIDString type) SMTG_OVERRIDE;
    tresult PLUGIN_API removed() SMTG_OVERRIDE;
    tresult PLUGIN_API getSize(ViewRect* size) SMTG_OVERRIDE;
    tresult PLUGIN_API onSize(ViewRect* size) SMTG_OVERRIDE;
private:
    HWND window_ = nullptr;
    static ATOM registerWindowClass();
    static LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
};
}
