#pragma once
// v0.09: static interface is cached; only live MIDI data is redrawn.
// Cache lifetime is scoped to this editor instance.
#include "public.sdk/source/common/pluginview.h"
#include <windows.h>

namespace Steinberg { int32 getIniPercussionColor(); }

namespace Steinberg { int32 getIniPercussionColor(); }

namespace Steinberg {
class TestView final : public CPluginView {
public:
    TestView(int32& savedWidth, int32& savedHeight, int32& savedPercussionColor);
    ~TestView() SMTG_OVERRIDE;
    tresult PLUGIN_API isPlatformTypeSupported(FIDString type) SMTG_OVERRIDE;
    tresult PLUGIN_API attached(void* parent, FIDString type) SMTG_OVERRIDE;
    tresult PLUGIN_API removed() SMTG_OVERRIDE;
    tresult PLUGIN_API getSize(ViewRect* size) SMTG_OVERRIDE;
    tresult PLUGIN_API onSize(ViewRect* size) SMTG_OVERRIDE;
    tresult PLUGIN_API canResize() SMTG_OVERRIDE;
    tresult PLUGIN_API checkSizeConstraint(ViewRect* rect) SMTG_OVERRIDE;
private:
    static constexpr int kMinimumWidth = 320;
    static constexpr int kMinimumHeight = 180;
    int32& savedWidth_;
    int32& savedHeight_;
    int32& savedPercussionColor_;
    int32& savedPercussionColor_;
    int width_ = 640;
    int height_ = 360;
    HWND window_ = nullptr;
    HBITMAP staticBitmap_ = nullptr;
    int staticWidth_ = 0;
    int staticHeight_ = 0;
    static ATOM registerWindowClass();
    static LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
};
}
