#include "test_view.h"
#include "test_midi_state.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>

using namespace Steinberg;

namespace {
constexpr int kEditorWidth = 640;
constexpr int kEditorHeight = 360;
constexpr wchar_t kWindowClass[] = L"MIDIPIXEL_TEST_VST3_WINDOW";
constexpr UINT_PTR kRefreshTimer = 1;

// Requested MIDIPIXELS channel-mode geometry.
constexpr int LineThickness = 5;
constexpr int InterlinesH = 13;
constexpr int NotePixelW = 6;
constexpr int NotePixelH = 6;
constexpr int SharpPixelShift = 1;
constexpr int PercuPixelW = 3;
constexpr int PercuPixelH = 6;
constexpr int PercuSharpPixelShift = 0;
constexpr float VelocityMinimumPercent = 20.0f;
constexpr float VelocityCurve = 2.0f;
constexpr int kRowPitch = LineThickness + InterlinesH;
constexpr int kLeftMargin = 42;
constexpr int kRightMargin = 12;
constexpr int kTopMargin = 18;

bool isSharp(int note) {
    const int pitchClass = note % 12;
    return pitchClass == 1 || pitchClass == 3 || pitchClass == 6 ||
           pitchClass == 8 || pitchClass == 10;
}

COLORREF velocityColor(float velocity) {
    const float minimum = VelocityMinimumPercent / 100.0f;
    const float normalized = std::clamp(velocity, minimum, 1.0f);
    const float shaped = std::pow(normalized, VelocityCurve);
    const int green = static_cast<int>(70.0f + 180.0f * shaped);
    const int red = static_cast<int>(18.0f + 35.0f * shaped);
    const int blue = static_cast<int>(35.0f + 65.0f * shaped);
    return RGB(red, green, blue);
}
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

    SetTimer(window_, kRefreshTimer, 30, nullptr);
    InvalidateRect(window_, nullptr, TRUE);
    return kResultOk;
}

tresult PLUGIN_API TestView::removed() {
    if (window_) {
        KillTimer(window_, kRefreshTimer);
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
    if (message == WM_TIMER && wParam == kRefreshTimer) {
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }

    if (message == WM_PAINT) {
        PAINTSTRUCT paint{};
        HDC dc = BeginPaint(hwnd, &paint);

        RECT area{};
        GetClientRect(hwnd, &area);
        HBRUSH background = CreateSolidBrush(RGB(50, 50, 50));
        FillRect(dc, &area, background);
        DeleteObject(background);

        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(225, 225, 225));

        const int rawAvailableWidth = area.right - kLeftMargin - kRightMargin;
        const int availableWidth = rawAvailableWidth > 1 ? rawAvailableWidth : 1;
        const double noteStep = static_cast<double>(availableWidth) / 128.0;
        const int rowAreaHeight = 16 * kRowPitch;
        const int calculatedTop = (area.bottom - rowAreaHeight - 38) / 2;
        const int top = calculatedTop > kTopMargin ? calculatedTop : kTopMargin;

        const int lastChannel = g_lastMidiChannel.load(std::memory_order_relaxed);
        const int lastNote = g_lastMidiNote.load(std::memory_order_relaxed);
        std::wstring status = L"MIDI IN : WAITING";
        if (lastChannel >= 0 && lastChannel < 16) {
            status = L"MIDI IN : CH " + std::to_wstring(lastChannel + 1);
            if (lastNote >= 0) status += L"  |  NOTE " + std::to_wstring(lastNote);
        }
        RECT statusRect{0, 4, area.right, 25};
        DrawTextW(dc, status.c_str(), -1, &statusRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        // All 16 channel rows are always visible, numbered 1 through 16.
        for (int channel = 0; channel < 16; ++channel) {
            const int rowY = top + channel * kRowPitch;
            RECT labelRect{kLeftMargin - 34, rowY - 5, kLeftMargin - 8, rowY + LineThickness + 5};
            DrawTextW(dc, std::to_wstring(channel + 1).c_str(), -1, &labelRect,
                      DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

            RECT guideRect{kLeftMargin, rowY, area.right - kRightMargin, rowY + LineThickness};
            HBRUSH guideBrush = CreateSolidBrush(RGB(72, 76, 78));
            FillRect(dc, &guideRect, guideBrush);
            DeleteObject(guideBrush);

            // Channel 10 (index 9) is the percussion channel.
            const bool percussion = (channel == 9);
            const int pixelW = percussion ? PercuPixelW : NotePixelW;
            const int pixelH = percussion ? PercuPixelH : NotePixelH;

            for (int note = 0; note < 128; ++note) {
                const float velocity =
                    g_channelNotes[channel][note].load(std::memory_order_relaxed);
                if (velocity <= 0.0f)
                    continue;

                const int sharpShift = isSharp(note)
                    ? (percussion ? PercuSharpPixelShift : SharpPixelShift)
                    : 0;
                const int x = kLeftMargin + static_cast<int>(std::lround(note * noteStep)) + sharpShift;
                // Pixels sit immediately ABOVE the support line; their bottom edge meets rowY.
                const int y = rowY - pixelH;

                RECT pixelRect{x, y, x + pixelW, y + pixelH};
                HBRUSH pixelBrush = CreateSolidBrush(velocityColor(velocity));
                FillRect(dc, &pixelRect, pixelBrush);
                DeleteObject(pixelBrush);
            }
        }

        RECT titleRect = area;
        titleRect.top = area.bottom - 34;
        titleRect.bottom = area.bottom - 10;
        DrawTextW(dc, L"MIDIPIXELS  |  vA0.08", -1, &titleRect,
                  DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        EndPaint(hwnd, &paint);
        return 0;
    }

    if (message == WM_ERASEBKGND)
        return 1;

    return DefWindowProcW(hwnd, message, wParam, lParam);
}
}
