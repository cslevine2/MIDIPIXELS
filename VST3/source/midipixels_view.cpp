#include "midipixels_view.h"
#include "midipixels_shared.h"
#include "pluginterfaces/gui/iplugview.h"
#include <windowsx.h>
#include <cstring>

using namespace Steinberg;

namespace {
constexpr int kWidth = 760;
constexpr int kHeight = 430;
const wchar_t* kClassName = L"MIDIPIXELS_VST3_EDITOR";
}

namespace Steinberg {
MIDIPixelsView::MIDIPixelsView() : CPluginView() { setRect(ViewRect(0, 0, kWidth, kHeight)); }
MIDIPixelsView::~MIDIPixelsView() { if (window_) removed(); }

ATOM MIDIPixelsView::RegisterWindowClass() {
    static ATOM atom = []() -> ATOM {
        WNDCLASSW wc{};
        wc.lpfnWndProc = MIDIPixelsView::WindowProc;
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.lpszClassName = kClassName;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
        return RegisterClassW(&wc);
    }();
    return atom;
}

tresult PLUGIN_API MIDIPixelsView::isPlatformTypeSupported(FIDString type) {
    return strcmp(type, kPlatformTypeHWND) == 0 ? kResultTrue : kResultFalse;
}

tresult PLUGIN_API MIDIPixelsView::attached(void* parent, FIDString type) {
    OutputDebugStringW(L"MIDIPIXELS: attached() entered.\n");
    if (!parent || !isPlatformTypeSupported(type)) {
        OutputDebugStringW(L"MIDIPIXELS: invalid parent or platform type.\n");
        return kResultFalse;
    }

    // Let Steinberg's base class record the parent and attachment state.
    if (CPluginView::attached(parent, type) != kResultOk) {
        OutputDebugStringW(L"MIDIPIXELS: CPluginView::attached() failed.\n");
        return kResultFalse;
    }

    if (!RegisterWindowClass()) {
        OutputDebugStringW(L"MIDIPIXELS: RegisterWindowClass() failed.\n");
        CPluginView::removed();
        return kResultFalse;
    }

    window_ = CreateWindowExW(0, kClassName, L"MIDIPIXELS", WS_CHILD | WS_VISIBLE,
        0, 0, kWidth, kHeight, static_cast<HWND>(parent), nullptr,
        GetModuleHandleW(nullptr), this);

    if (!window_) {
        wchar_t message[128]{};
        wsprintfW(message, L"MIDIPIXELS: CreateWindowExW failed, error=%lu.\\n", GetLastError());
        OutputDebugStringW(message);
        CPluginView::removed();
        return kResultFalse;
    }

    SetTimer(window_, 1, 33, nullptr);
    OutputDebugStringW(L"MIDIPIXELS: child window created successfully.\\n");
    return kResultOk;
}

tresult PLUGIN_API MIDIPixelsView::removed() {
    if (window_) {
        KillTimer(window_, 1);
        DestroyWindow(window_);
        window_ = nullptr;
    }
    // Clear the parent/attachment state maintained by Steinberg's base class.
    return CPluginView::removed();
}

tresult PLUGIN_API MIDIPixelsView::getSize(ViewRect* size) {
    if (!size) return kResultFalse;
    *size = ViewRect(0, 0, kWidth, kHeight);
    return kResultOk;
}

tresult PLUGIN_API MIDIPixelsView::onSize(ViewRect* size) {
    if (!size || !window_) return kResultFalse;
    SetWindowPos(window_, nullptr, 0, 0, size->getWidth(), size->getHeight(),
                 SWP_NOZORDER | SWP_NOACTIVATE);
    return kResultOk;
}

LRESULT CALLBACK MIDIPixelsView::WindowProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
    }
    if (msg == WM_PAINT) {
        static bool reportedFirstPaint = false;
        if (!reportedFirstPaint) {
            OutputDebugStringW(L"MIDIPIXELS: first WM_PAINT received.\\n");
            reportedFirstPaint = true;
        }
        PAINTSTRUCT ps{};
        HDC dc = BeginPaint(hwnd, &ps);
        RECT rc{};
        GetClientRect(hwnd, &rc);
        HBRUSH background = CreateSolidBrush(RGB(20, 20, 27));
        FillRect(dc, &rc, background);
        DeleteObject(background);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(205, 210, 225));
        HFONT font = CreateFontW(15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
        HFONT old = static_cast<HFONT>(SelectObject(dc, font));
        TextOutW(dc, 14, 10, L"MIDIPIXELS  |  CANAL MODE", 27);
        const int left = 95, right = rc.right - 12, top = 48;
        const int rowH = (rc.bottom - top - 12) / 16;
        for (int ch = 0; ch < 16; ++ch) {
            const int y = top + ch * rowH;
            wchar_t label[8]{};
            wsprintfW(label, L"%02d", ch + 1);
            TextOutW(dc, 16, y + 1, label, 2);
            HPEN pen = CreatePen(PS_SOLID, 1, RGB(72, 75, 92));
            auto oldPen = SelectObject(dc, pen);
            MoveToEx(dc, left, y + rowH / 2, nullptr);
            LineTo(dc, right, y + rowH / 2);
            SelectObject(dc, oldPen);
            DeleteObject(pen);
            for (int note = 0; note < 128; ++note) {
                if (!MidipixelsVst::g_state.notes[ch][note].load()) continue;
                const int x = left + (right - left) * note / 128;
                const int hue = note % 12;
                static const COLORREF colors[12] = {
                    RGB(232,222,90), RGB(207,207,134), RGB(70,70,70), RGB(173,53,53),
                    RGB(212,92,53), RGB(210,222,222), RGB(101,133,195), RGB(30,65,133),
                    RGB(47,111,207), RGB(90,175,114), RGB(8,212,79), RGB(58,84,51)
                };
                RECT pixel{x, y + 2, x + 5, y + rowH - 2};
                HBRUSH brush = CreateSolidBrush(colors[hue]);
                FillRect(dc, &pixel, brush);
                DeleteObject(brush);
            }
        }
        SelectObject(dc, old);
        DeleteObject(font);
        EndPaint(hwnd, &ps);
        return 0;
    }
    if (msg == WM_TIMER) {
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }
    if (msg == WM_ERASEBKGND) return 1;
    return DefWindowProcW(hwnd, msg, wp, lp);
}
}
