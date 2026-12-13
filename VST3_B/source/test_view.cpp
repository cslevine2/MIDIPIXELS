#include "test_view.h"
#include "test_midi_state.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cwchar>
#include <iterator>
#include <cstring>
#include <filesystem>
#include <string>

using namespace Steinberg;

namespace {
constexpr wchar_t kWindowClass[] = L"MIDIPIXELS_VST_WINDOW";
constexpr UINT_PTR kRefreshTimer = 1;
constexpr int kRightMargin = 10;

struct Settings {
    COLORREF background = RGB(20, 20, 30);
    std::array<COLORREF, 12> noteColors = {
        RGB(220,220,170), RGB(200,200,170), RGB(174,174,174), RGB(164,165,176),
        RGB(255,121,121), RGB(220,220,240), RGB(213,213,247), RGB(140,140,210),
        RGB(170,170,200), RGB(160,210,160), RGB(123,128,106), RGB(160,142,131)
    };
    COLORREF percussionColor = RGB(255,255,255);
    int notePixelW = 6, notePixelH = 6, sharpPixelShift = 1;
    int percussionPixelW = 3, percussionPixelH = 6, percussionSharpPixelShift = 0;
    float velocityMinimum = 20.0f, velocityCurve = 2.0f;
    int displayRowX = 42, displayRowY = 30;
    int firstNote = 21, lastNote = 108, lineThickness = 5;
    int interlinesH = 13, footerY = 44;
    COLORREF linesColor = RGB(80,90,80);
    COLORREF middleCColor = RGB(110,120,110);
    COLORREF octaveCColor = RGB(70,80,70);
    COLORREF midiControlsColor = RGB(70,70,70);
    COLORREF panCenterColor = RGB(80,80,80);
    int instrumentFontSize = 12, appNameFontSize = 20;
    int pitchBendRange = 40;
    COLORREF instrumentFontColor = RGB(200,200,200);
    COLORREF appNameColor = RGB(10,10,10);
};

std::wstring moduleSettingsPath() {
    HMODULE module = nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                            GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            reinterpret_cast<LPCWSTR>(&moduleSettingsPath), &module))
        return {};
    wchar_t moduleFile[MAX_PATH]{};
    const DWORD length = GetModuleFileNameW(module, moduleFile, MAX_PATH);
    if (!length || length >= MAX_PATH)
        return {};
    const std::filesystem::path modulePath(moduleFile);
    const auto contents = modulePath.parent_path().parent_path();
    return (contents / L"SETTINGS_VST.INI").wstring();
}

std::wstring iniValue(const std::wstring& path, const wchar_t* section,
                      const wchar_t* key, const wchar_t* fallback) {
    wchar_t value[256]{};
    GetPrivateProfileStringW(section, key, fallback, value,
                             static_cast<DWORD>(std::size(value)), path.c_str());
    return value;
}

int iniInt(const std::wstring& path, const wchar_t* section,
           const wchar_t* key, int fallback) {
    const auto value = iniValue(path, section, key, L"");
    if (value.empty()) return fallback;
    wchar_t* end = nullptr;
    const long parsed = wcstol(value.c_str(), &end, 10);
    return end == value.c_str() ? fallback : static_cast<int>(parsed);
}

float iniFloat(const std::wstring& path, const wchar_t* section,
               const wchar_t* key, float fallback) {
    const auto value = iniValue(path, section, key, L"");
    if (value.empty()) return fallback;
    wchar_t* end = nullptr;
    const float parsed = wcstof(value.c_str(), &end);
    return end == value.c_str() ? fallback : parsed;
}

COLORREF iniColor(const std::wstring& path, const wchar_t* section,
                  const wchar_t* key, COLORREF fallback) {
    const auto value = iniValue(path, section, key, L"");
    if (value.empty()) return fallback;
    int r=0, g=0, b=0;
    if (swscanf_s(value.c_str(), L" %d , %d , %d", &r, &g, &b) != 3)
        return fallback;
    return RGB(std::clamp(r,0,255), std::clamp(g,0,255), std::clamp(b,0,255));
}

void iniPair(const std::wstring& path, const wchar_t* section, const wchar_t* key,
             int& first, int& second) {
    const auto value = iniValue(path, section, key, L"");
    int a=0, b=0;
    if (swscanf_s(value.c_str(), L" %d , %d", &a, &b) == 2) {
        first = std::clamp(a, 1, 64);
        second = std::clamp(b, 1, 64);
    }
}

Settings loadSettings() {
    Settings s;
    const auto path = moduleSettingsPath();
    if (path.empty() || GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES)
        return s;

    s.background = iniColor(path,L"Interface",L"Background",s.background);
    const wchar_t* noteKeys[12] = {L"Notecol_C",L"Notecol_C_SHARP",L"Notecol_D",
        L"Notecol_D_SHARP",L"Notecol_E",L"Notecol_F",L"Notecol_F_SHARP",
        L"Notecol_G",L"Notecol_G_SHARP",L"Notecol_A",L"Notecol_A_SHARP",L"Notecol_B"};
    for (int i=0;i<12;++i)
        s.noteColors[i] = iniColor(path,L"Notes",noteKeys[i],s.noteColors[i]);
    s.percussionColor = iniColor(path,L"Notes",L"PercussionColor",s.percussionColor);
    iniPair(path,L"Notes",L"NotePixelWH",s.notePixelW,s.notePixelH);
    iniPair(path,L"Notes",L"PercuPixelWH",s.percussionPixelW,s.percussionPixelH);
    s.sharpPixelShift = iniInt(path,L"Notes",L"SharpPixelShift",s.sharpPixelShift);
    s.percussionSharpPixelShift = iniInt(path,L"Notes",L"PercuSharpPixelShift",s.percussionSharpPixelShift);
    s.pitchBendRange = (std::max)(0,iniInt(path,L"Notes",L"pitchbendrange",s.pitchBendRange));
    s.velocityMinimum = std::clamp(iniFloat(path,L"Notes",L"VelocityMinimumPercent",s.velocityMinimum),0.0f,100.0f);
    s.velocityCurve = std::clamp(iniFloat(path,L"Notes",L"VelocityCurve",s.velocityCurve),0.01f,8.0f);
    s.displayRowX = (std::max)(0,iniInt(path,L"Display",L"DisplayRowX",s.displayRowX));
    s.displayRowY = (std::max)(0,iniInt(path,L"Display",L"DisplayRowY",s.displayRowY));
    s.interlinesH = (std::max)(0,iniInt(path,L"Display",L"InterlinesH",s.interlinesH));
    s.footerY = (std::max)(1,iniInt(path,L"FooterText",L"FooterY",s.footerY));
    s.firstNote = std::clamp(iniInt(path,L"Display",L"FirstNote",s.firstNote),0,127);
    s.lastNote = std::clamp(iniInt(path,L"Display",L"LastNote",s.lastNote),0,127);
    if (s.lastNote < s.firstNote) std::swap(s.firstNote,s.lastNote);
    s.lineThickness = std::clamp(iniInt(path,L"Display",L"LineThickness",s.lineThickness),1,8);
    s.linesColor = iniColor(path,L"Display",L"LinesColor",s.linesColor);
    s.middleCColor = iniColor(path,L"Display",L"LinesMiddleC3color",s.middleCColor);
    s.octaveCColor = iniColor(path,L"Display",L"LinesCOctavesCcolor",s.octaveCColor);
    s.midiControlsColor = iniColor(path,L"Display",L"MidiLinearControlsColor",s.midiControlsColor);
    s.panCenterColor = iniColor(path,L"Display",L"verticalPanCenterLine",s.panCenterColor);
    s.instrumentFontColor = iniColor(path,L"Display",L"InstrumentFontColor",s.instrumentFontColor);
    s.instrumentFontSize = std::clamp(iniInt(path,L"Display",L"InstrumentFontSize",s.instrumentFontSize),6,48);
    s.appNameFontSize = std::clamp(iniInt(path,L"FooterText",L"AppNameFontSize",s.appNameFontSize),6,48);
    s.appNameColor = iniColor(path,L"FooterText",L"AppNameColor",s.appNameColor);
    return s;
}

const Settings& settings() {
    static const Settings value = loadSettings();
    return value;
}

bool isSharp(int note) {
    const int pitchClass = note % 12;
    return pitchClass == 1 || pitchClass == 3 || pitchClass == 6 ||
           pitchClass == 8 || pitchClass == 10;
}

COLORREF scaleColor(COLORREF color, float brightness) {
    const int r = static_cast<int>(GetRValue(color) * brightness);
    const int g = static_cast<int>(GetGValue(color) * brightness);
    const int b = static_cast<int>(GetBValue(color) * brightness);
    return RGB(r,g,b);
}

COLORREF noteColor(int note, float velocity, bool percussion, const Settings& s) {
    if (percussion) return s.percussionColor;
    const float v = std::clamp(velocity,0.0f,1.0f);
    const float curve = std::pow(v,s.velocityCurve);
    const float minimum = s.velocityMinimum / 100.0f;
    const float brightness = minimum + (1.0f-minimum)*curve;
    return scaleColor(s.noteColors[note % 12],brightness);
}

COLORREF dimSustainColor(COLORREF color) {
    return RGB((GetRValue(color)+1)/2,
               (GetGValue(color)+1)/2,
               (GetBValue(color)+1)/2);
}

void drawNotePitchBend(HDC dc, const RECT& noteRect, int bend) {
    const int range = settings().pitchBendRange;
    if (range <= 0 || bend == 0) return;
    const int length = static_cast<int>(
        static_cast<long long>(bend) * range / 8192);
    if (length == 0) return;
    const int x1 = length > 0 ? noteRect.right : noteRect.left + length;
    const int x2 = length > 0 ? noteRect.right + length : noteRect.left;
    const int y = noteRect.top + (noteRect.bottom-noteRect.top)/2;
    HPEN pen = CreatePen(PS_SOLID,2,settings().midiControlsColor);
    HGDIOBJ oldPen = SelectObject(dc,pen);
    MoveToEx(dc,x1,y,nullptr);
    LineTo(dc,x2,y);
    SelectObject(dc,oldPen);
    DeleteObject(pen);
}
}

void drawStaticLayer(HDC dc, const Settings& s, int referenceWidth, int referenceHeight) {
    RECT referenceArea{0,0,referenceWidth,referenceHeight};
    HBRUSH background = CreateSolidBrush(s.background);
    FillRect(dc,&referenceArea,background);
    DeleteObject(background);

    SetBkMode(dc,TRANSPARENT);
    SetTextColor(dc,s.instrumentFontColor);
    const int visibleNotes = s.lastNote-s.firstNote+1;
    const int noteStep = s.notePixelW;
    const int notesAreaRight = s.displayRowX + visibleNotes*noteStep;
    const int rowPitch = s.lineThickness+s.interlinesH;
    const int top = s.displayRowY;

    for (int channel=0;channel<16;++channel) {
        const int rowY = top+(15-channel)*rowPitch;
        RECT labelRect{s.displayRowX-34,rowY-5,s.displayRowX-8,rowY+s.lineThickness+5};
        DrawTextW(dc,std::to_wstring(channel+1).c_str(),-1,&labelRect,
                  DT_RIGHT|DT_VCENTER|DT_SINGLELINE);

        RECT guideRect{s.displayRowX,rowY,notesAreaRight,rowY+s.lineThickness};
        HBRUSH guideBrush = CreateSolidBrush(s.linesColor);
        FillRect(dc,&guideRect,guideBrush);
        DeleteObject(guideBrush);

        for (int guideNote=s.firstNote;guideNote<=s.lastNote;++guideNote) {
            if (guideNote % 12 != 0) continue;
            const int markerX = s.displayRowX+(guideNote-s.firstNote)*noteStep;
            const COLORREF markerColor = (guideNote==60) ? s.middleCColor : s.octaveCColor;
            RECT markerRect{markerX,rowY,markerX+s.notePixelH,rowY+s.lineThickness};
            HBRUSH markerBrush = CreateSolidBrush(markerColor);
            FillRect(dc,&markerRect,markerBrush);
            DeleteObject(markerBrush);
        }
    }

    const int footerTop = referenceHeight-s.footerY;
    RECT footerRect{0,footerTop,referenceWidth,referenceHeight};
    SetTextColor(dc,s.appNameColor);
    HFONT footerFont=CreateFontW(s.appNameFontSize,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,
        DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,DEFAULT_QUALITY,
        DEFAULT_PITCH|FF_DONTCARE,L"Segoe UI");
    HGDIOBJ oldFont=SelectObject(dc,footerFont);

    const int quarter=referenceWidth/4;
    RECT nameRect{8,footerTop,quarter,referenceHeight};
    RECT versionRect{quarter,footerTop,quarter*2,referenceHeight};
    RECT dateRect{quarter*2,footerTop,quarter*3,referenceHeight};
    RECT authorRect{quarter*3,footerTop,referenceWidth-8,referenceHeight};

    const std::string compilerDate=__DATE__;
    char monthText[4]{};
    int day=0,year=0;
    std::sscanf(compilerDate.c_str(),"%3s %d %d",monthText,&day,&year);
    const char* months[]={"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};
    int month=0;
    for(int i=0;i<12;++i) if(compilerDate.find(months[i])==0) month=i+1;
    wchar_t dateText[16]{};
    swprintf_s(dateText,L"%04d %02d %02d",year,month,day);

    DrawTextW(dc,L"MIDIPIXELS_VST",-1,&nameRect,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    DrawTextW(dc,L"v0.1.02",-1,&versionRect,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    DrawTextW(dc,dateText,-1,&dateRect,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    DrawTextW(dc,L"cslevine & IA",-1,&authorRect,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
    SelectObject(dc,oldFont);
    DeleteObject(footerFont);
}

void drawDynamicLayer(HDC dc, const Settings& s) {
    const int rowPitch = s.lineThickness+s.interlinesH;
    const int top = s.displayRowY;
    for (int channel=0;channel<16;++channel) {
        const int rowY = top+(15-channel)*rowPitch;
        const bool percussion = channel==9;
        const int pixelW = percussion?s.percussionPixelW:s.notePixelW;
        const int pixelH = percussion?s.percussionPixelH:s.notePixelH;
        for (int note=s.firstNote;note<=s.lastNote;++note) {
            const float velocity = g_channelNotes[channel][note].load(std::memory_order_relaxed);
            const bool sustained = g_sustainHeld[channel][note].load(std::memory_order_relaxed);
            if (velocity<=0.0f && !sustained) continue;
            const int sharpShift = isSharp(note)
                ? (percussion?s.percussionSharpPixelShift:s.sharpPixelShift):0;
            const int x = s.displayRowX+(note-s.firstNote)*s.notePixelW;
            const int y = rowY-pixelH-sharpShift;
            RECT pixelRect{x,y,x+pixelW,y+pixelH};
            COLORREF color = noteColor(note,velocity,percussion,s);
            if (sustained) color = dimSustainColor(color);
            HBRUSH pixelBrush = CreateSolidBrush(color);
            FillRect(dc,&pixelRect,pixelBrush);
            DeleteObject(pixelBrush);
            drawNotePitchBend(dc,pixelRect,
                g_pitchBend[channel].load(std::memory_order_relaxed));
        }
    }
}

namespace Steinberg {
int32 getIniPercussionColor() {
    return static_cast<int32>(settings().percussionColor);
}

TestView::TestView(int32& savedWidth, int32& savedHeight, int32& savedPercussionColor)
    : CPluginView(), savedWidth_(savedWidth), savedHeight_(savedHeight),
      savedPercussionColor_(savedPercussionColor) {
    const auto& s = settings();
    const int visibleNotes = s.lastNote - s.firstNote + 1;
    const int defaultViewWidth = s.displayRowX + s.notePixelW * visibleNotes + kRightMargin;
    const int defaultViewHeight = s.displayRowY + 16 * (s.lineThickness + s.interlinesH) + s.footerY;

    // Zero means no user-sized editor has been saved yet: start at the 100% reference size.
    if (savedWidth_ <= 0) savedWidth_ = defaultViewWidth;
    if (savedHeight_ <= 0) savedHeight_ = defaultViewHeight;

    width_ = (std::max)(kMinimumWidth, savedWidth_);
    height_ = (std::max)(kMinimumHeight, savedHeight_);
    setRect(ViewRect(0, 0, width_, height_));
}

TestView::~TestView() {
    if (window_) removed();
    if (staticBitmap_) { DeleteObject(staticBitmap_); staticBitmap_=nullptr; }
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

    window_ = CreateWindowExW(0,kWindowClass,L"MIDIPIXELS_VST",
        WS_CHILD | WS_VISIBLE,0,0,width_,height_,
        static_cast<HWND>(parent),nullptr,GetModuleHandleW(nullptr),this);
    if (!window_) {
        CPluginView::removed();
        return kResultFalse;
    }
    SetTimer(window_,kRefreshTimer,30,nullptr);
    InvalidateRect(window_,nullptr,TRUE);
    return kResultOk;
}

tresult PLUGIN_API TestView::removed() {
    if (window_) {
        KillTimer(window_,kRefreshTimer);
        DestroyWindow(window_);
        window_ = nullptr;
    }
    return CPluginView::removed();
}

tresult PLUGIN_API TestView::getSize(ViewRect* size) {
    if (!size) return kInvalidArgument;
    *size = ViewRect(0,0,width_,height_);
    return kResultOk;
}

tresult PLUGIN_API TestView::canResize() {
    // Let the host (Cubase) provide the native window resize handles.
    return kResultTrue;
}

tresult PLUGIN_API TestView::checkSizeConstraint(ViewRect* rect) {
    if (!rect) return kInvalidArgument;

    // Keep a conservative minimum while the complete drawing scales from its 100% reference geometry.
    const int requestedWidth = (std::max)(kMinimumWidth, rect->getWidth());
    const int requestedHeight = (std::max)(kMinimumHeight, rect->getHeight());
    rect->right = rect->left + requestedWidth;
    rect->bottom = rect->top + requestedHeight;
    return kResultTrue;
}

tresult PLUGIN_API TestView::onSize(ViewRect* size) {
    if (!size) return kInvalidArgument;

    width_ = (std::max)(kMinimumWidth, size->getWidth());
    height_ = (std::max)(kMinimumHeight, size->getHeight());
    // Save dimensions outside the view object: Cubase destroys/recreates the view
    // when the editor is closed/reopened with its 'e' button.
    savedWidth_ = width_;
    savedHeight_ = height_;
    setRect(ViewRect(0,0,width_,height_));

    if (window_) {
        SetWindowPos(window_,nullptr,0,0,width_,height_,
                     SWP_NOZORDER | SWP_NOACTIVATE);
        InvalidateRect(window_,nullptr,TRUE);
    }
    return kResultOk;
}

LRESULT CALLBACK TestView::windowProc(HWND hwnd,UINT message,WPARAM wParam,LPARAM lParam) {
    if (message == WM_NCCREATE) {
        const auto* create = reinterpret_cast<CREATESTRUCTW*>(lParam);
        SetWindowLongPtrW(hwnd,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(create->lpCreateParams));
        return TRUE;
    }
    auto* self = reinterpret_cast<TestView*>(GetWindowLongPtrW(hwnd,GWLP_USERDATA));
    if (message == WM_SIZE && self) {
        if (self->staticBitmap_) { DeleteObject(self->staticBitmap_); self->staticBitmap_=nullptr; }
        self->staticWidth_=self->staticHeight_=0;
        InvalidateRect(hwnd,nullptr,FALSE);
        return 0;
    }
    if (message == WM_TIMER && wParam == kRefreshTimer) {
        InvalidateRect(hwnd,nullptr,FALSE);
        return 0;
    }
    if (message == WM_PAINT) {
        PAINTSTRUCT paint{};
        HDC dc = BeginPaint(hwnd,&paint);
        RECT area{};
        GetClientRect(hwnd,&area);
        const int actualWidth=(std::max)(1,static_cast<int>(area.right-area.left));
        const int actualHeight=(std::max)(1,static_cast<int>(area.bottom-area.top));
        Settings s=settings();
        s.percussionColor=static_cast<COLORREF>(self ? self->savedPercussionColor_ : RGB(255,255,255));
        const int referenceWidth=s.displayRowX+(s.lastNote-s.firstNote+1)*s.notePixelW+kRightMargin;
        const int referenceHeight=s.displayRowY+16*(s.lineThickness+s.interlinesH)+s.footerY;
        const double scaleX=static_cast<double>(actualWidth)/referenceWidth;
        const double scaleY=static_cast<double>(actualHeight)/referenceHeight;

        if (self && (!self->staticBitmap_ || self->staticWidth_!=actualWidth || self->staticHeight_!=actualHeight)) {
            if (self->staticBitmap_) DeleteObject(self->staticBitmap_);
            self->staticBitmap_=CreateCompatibleBitmap(dc,actualWidth,actualHeight);
            self->staticWidth_=actualWidth;
            self->staticHeight_=actualHeight;
            if (self->staticBitmap_) {
                HDC staticDC=CreateCompatibleDC(dc);
                HGDIOBJ oldBitmap=SelectObject(staticDC,self->staticBitmap_);
                SetMapMode(staticDC,MM_ANISOTROPIC);
                SetWindowExtEx(staticDC,referenceWidth,referenceHeight,nullptr);
                SetViewportExtEx(staticDC,static_cast<int>(std::lround(referenceWidth*scaleX)),
                                 static_cast<int>(std::lround(referenceHeight*scaleY)),nullptr);
                SetWindowOrgEx(staticDC,0,0,nullptr);
                SetViewportOrgEx(staticDC,0,0,nullptr);
                drawStaticLayer(staticDC,s,referenceWidth,referenceHeight);
                SelectObject(staticDC,oldBitmap);
                DeleteDC(staticDC);
            }
        }

        HDC backDC=CreateCompatibleDC(dc);
        HBITMAP backBitmap=CreateCompatibleBitmap(dc,actualWidth,actualHeight);
        HGDIOBJ oldBack=SelectObject(backDC,backBitmap);
        
        if (self && self->staticBitmap_) {
            HDC staticDC=CreateCompatibleDC(dc);
            HGDIOBJ oldStatic=SelectObject(staticDC,self->staticBitmap_);
            BitBlt(backDC,0,0,actualWidth,actualHeight,staticDC,0,0,SRCCOPY);
            SelectObject(staticDC,oldStatic);
            DeleteDC(staticDC);
        } else {
            RECT fill{0,0,actualWidth,actualHeight};
            FillRect(backDC,&fill,static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
        }
        SetMapMode(backDC,MM_ANISOTROPIC);
        SetWindowExtEx(backDC,referenceWidth,referenceHeight,nullptr);
        SetViewportExtEx(backDC,static_cast<int>(std::lround(referenceWidth*scaleX)),
                         static_cast<int>(std::lround(referenceHeight*scaleY)),nullptr);
        SetWindowOrgEx(backDC,0,0,nullptr);
        SetViewportOrgEx(backDC,0,0,nullptr);
        drawDynamicLayer(backDC,s);
        SetMapMode(backDC,MM_TEXT);
        BitBlt(dc,0,0,actualWidth,actualHeight,backDC,0,0,SRCCOPY);
        SelectObject(backDC,oldBack);
        DeleteObject(backBitmap);
        DeleteDC(backDC);
        EndPaint(hwnd,&paint);
        return 0;
    }
    if (message==WM_NCDESTROY && self) { SetWindowLongPtrW(hwnd,GWLP_USERDATA,0); }
    if (message==WM_ERASEBKGND) return 1;
    return DefWindowProcW(hwnd,message,wParam,lParam);
}

} // namespace Steinberg
