#include "test_view.h"
#include <cstring>

using namespace Steinberg;

namespace {
constexpr int kEditorWidth = 640;
constexpr int kEditorHeight = 360;
constexpr wchar_t kWindowClass[] = L"MIDIPIXEL_TEST_VST3_WINDOW";
}

namespace Steinberg {
TestView::TestView() : CPluginView() {
    setRect(ViewRect(0, 0, kEditorWidth, kEditorHeight));
}

TestView::~TestView() {
    if (window_)
        removed();
}

ATOM TestView::registerWindowClass() {
    static const ATOM atom = []() -> ATOM {
        WNDCLASSW wc{};
        wc.lpfnWndProc = TestView::windowProc;
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.lpszClassName = kWindowClass;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
        return RegisterClassW(&wc);
    }();
    return atom;
}

tresult PLUGIN_API TestView::isPlatformTypeSupported(FIDString type) {
    return type && std::strcmp(type, kPlatformTypeHWND) == 0 ? kResultTrue : kResultFalse;
}

tresult PLUGIN_API TestView::attached(void* parent, FIDString type) {
    if (!parent || isPlatformTypeSupported(type) != kResultTrue)
        return kResultFalse;

    if (CPluginView::attached(parent, type) != kResultOk)
        return kResultFalse;

    if (!registerWindowClass()) {
        CPluginView::removed();
        return kResultFalse;
    }

    window_ = CreateWindowExW(
        0, kWindowClass, L"MIDIPIXEL test VST3",
        WS_CHILD | WS_VISIBLE,
        0, 0, kEditorWidth, kEditorHeight,
        static_cast<HWND>(parent), nullptr,
        GetModuleHandleW(nullptr), this);

    if (!window_) {
        CPluginView::removed();
        return kResultFalse;
    }

    InvalidateRect(window_, nullptr, TRUE);
    return kResultOk;
}

tresult PLUGIN_API TestView::removed() {
    if (window_) {
        DestroyWindow(window_);
        window_ = nullptr;
    }
    return CPluginView::removed();
}

tresult PLUGIN_API TestView::getSize(ViewRect* size) {
    if (!size)
        return kResultFalse;
    *size = ViewRect(0, 0, kEditorWidth, kEditorHeight);
    return kResultOk;
}

tresult PLUGIN_API TestView::onSize(ViewRect* size) {
    if (!size || !window_)
        return kResultFalse;
    SetWindowPos(window_, nullptr, 0, 0, size->getWidth(), size->getHeight(),
                 SWP_NOZORDER | SWP_NOACTIVATE);
    return kResultOk;
}

LRESULT CALLBACK TestView::windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == WM_PAINT) {
        PAINTSTRUCT paint{};
        HDC dc = BeginPaint(hwnd, &paint);

        RECT area{};
        GetClientRect(hwnd, &area);
        HBRUSH background = CreateSolidBrush(RGB(50, 50, 50));
        FillRect(dc, &area, background);
        DeleteObject(background);

        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(245, 245, 245));

        RECT titleRect = area;
        titleRect.top = area.bottom - 64;
        titleRect.bottom = area.bottom - 36;
        DrawTextW(dc, L"MIDIPIXEL test VST3", -1, &titleRect,
                  DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        RECT versionRect = area;
        versionRect.top = area.bottom - 34;
        versionRect.bottom = area.bottom - 10;
        DrawTextW(dc, L"vA0.04", -1, &versionRect,
                  DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        EndPaint(hwnd, &paint);
        return 0;
    }

    if (message == WM_ERASEBKGND)
        return 1;

    return DefWindowProcW(hwnd, message, wParam, lParam);
}
}
