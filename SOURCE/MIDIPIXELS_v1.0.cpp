// v1.132: rebuild with synchronized workflow output names.
// ============================================================
// MIDIPIXELS
// Créé en vibe-coding par Claude-Samuel Lévine fin novembre 2026
// à Étretat - www.cslevine.com
// IA génératrice des sources C++ : ChatGPT ("Lia")
// ============================================================

#define WIN32_LEAN_AND_MEAN
/* v1.11: independent fullscreen CC11 geometry ranges. */
/* Build packaging synchronized to v1.1 workflow. */
/* v1.010a: horizontal note geometry uses one NotePixelW unit per MIDI note. */
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <objidl.h>
#define IDR_MIDIPIXELS_TEXT 201
#define IDR_HISTORY_TEXT 202
#define IDR_AUTHORS_TEXT 203
#define IDR_AUTHORS_GIF 204
#include <mmsystem.h>
#include <commdlg.h>
#include <commctrl.h>
#include <windowsx.h>
#include <shellapi.h>
#include <tchar.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <algorithm>
#include <cmath>

static const TCHAR VERSION[] = _T("v1.134");
static TCHAR g_iniPath[MAX_PATH] = {};
static TCHAR g_fileName[MAX_PATH] = {};
static const int WIN_W = 760, WIN_H = 500;
static const int MIDI_CHANNELS = 16, MIDI_NOTES = 128;

struct MidiEvent {
    unsigned long long tick;
    unsigned long long usec;
    int track, channel, type, a, b;
};
struct TempoEvent { unsigned long long tick; unsigned int usecPerQuarter; };
struct TimeSignatureEvent { unsigned long long tick; unsigned char numerator, denominatorPower, clocksPerClick, thirtySecondsPerQuarter; };
struct TrackInfo { std::string name; unsigned long long endTick; };
struct MidiTextInfo { unsigned long long tick, usec; std::string label, text; };

static std::vector<MidiEvent> g_events;
static std::vector<TrackInfo> g_tracks;
static std::vector<MidiTextInfo> g_midiText;
static HWND g_infoWnd = NULL;
static int g_infoScroll = 0;
static int g_infoWindowWidth=350,g_infoContent=0;
static std::vector<TCHAR> g_infoText;
static Gdiplus::Image* g_authorsGif=NULL;
static Gdiplus::Image* g_logoImage=NULL;
static IStream* g_authorsGifStream=NULL;
static GUID g_gifFrameDimension={};
static UINT g_gifFrameCount=0,g_gifFrameIndex=0;
static std::vector<UINT> g_gifFrameDelaysMs;
static ULONG_PTR g_gdiplusToken=0;
static unsigned char g_active[MIDI_CHANNELS][MIDI_NOTES] = {};
static unsigned char g_sustain[MIDI_CHANNELS] = {};
static unsigned char g_sustainHeld[MIDI_CHANNELS][MIDI_NOTES] = {};
static unsigned long long g_noteDisplayUntil[MIDI_CHANNELS][MIDI_NOTES] = {};
static int g_noteDisplayVelocity[MIDI_CHANNELS][MIDI_NOTES] = {};
static int g_minimumNoteDisplayTimeMs = 40;
static std::vector<std::vector<unsigned char>> g_trackActive,g_trackPercussionActive,g_trackSustainHeld;
static std::vector<std::vector<int>> g_trackVelocity,g_trackPercussionVelocity;
static std::vector<std::vector<int>> g_trackNoteChannel;
static std::vector<std::vector<unsigned long long>> g_trackNoteDisplayUntil;
static std::vector<std::vector<int>> g_trackNoteDisplayVelocity;
static std::vector<int> g_trackExpression,g_trackPan,g_trackCC85,g_trackLeftDisplay;
static std::vector<unsigned char> g_trackExpressionSeen,g_trackLeftDisplaySeen;
static int g_leftDisplayCC=7;
static std::vector<unsigned char> g_trackCC85Seen;
static COLORREF g_verticalPanCenterLine=RGB(110,100,75);
static COLORREF g_midiLinearControlsColor=RGB(205,150,55);
static bool g_trackMode=false;
static std::vector<std::string> g_ondeTrackKeywords;
static std::vector<std::string> g_harpeTrackKeywords;
static std::vector<std::vector<int>> g_harpePedals;
static std::vector<std::vector<std::vector<std::vector<int>>>> g_harpeNoteMap;
static COLORREF g_percussionColor=RGB(230,110,190);
static int g_velocity[MIDI_CHANNELS][MIDI_NOTES] = {};
static int g_pitchBend[MIDI_CHANNELS] = {}; // MIDI Pitch Bend: -8192..+8191
static bool g_pitchBendDisplay = true;
static int g_pitchBendRange = 20; // Legacy setting retained for compatibility
static int g_pitchbendMPE = 12;
static int g_pitchbendLineH = 2;
static int g_fullScreenPitchbendLineH = 2;
static int g_ondePitchbendLineH = 2;
static int g_fullScreenOndePitchbendLineH = 2;
static int g_noteCC11H1=0,g_noteCC11H2=0;
static int g_ondeNoteCC11D1=0,g_ondeNoteCC11D2=0;
static int g_fullScreenNoteCC11H1=0,g_fullScreenNoteCC11H2=0;
static int g_fullScreenOndeNoteCC11D1=0,g_fullScreenOndeNoteCC11D2=0;
static COLORREF g_pitchbendColor = RGB(205,150,55);
static int g_channelCC85[MIDI_CHANNELS] = {};
static unsigned char g_channelCC85Seen[MIDI_CHANNELS] = {};
static COLORREF g_noteColors[12] = {
 RGB(232,222,90), RGB(207,207,134), RGB(70,70,70), RGB(173,53,53),
 RGB(212,92,53), RGB(210,222,222), RGB(101,133,195), RGB(30,65,133),
 RGB(47,111,207), RGB(90,175,114), RGB(8,212,79), RGB(58,84,51)
};
static double g_velocityMinimum = 0.10, g_velocityCurve = 1.00;
static COLORREF g_uiBackground = RGB(49,46,72);
static COLORREF g_uiLines = RGB(105,103,139);
static COLORREF g_uiProgress = RGB(225,225,220);
static COLORREF g_uiTransportTop = RGB(105,111,112);
static COLORREF g_uiTransportBottom = RGB(57,62,65);
static COLORREF g_uiTransportEdge = RGB(150,155,155);
static int g_progressHeight = 24;
static int g_lineThickness = 2;
static int g_sharpPixelShift = 1;
static int g_notePixelW = 4, g_notePixelH = 6;
static COLORREF g_ondeMartenotColor = RGB(255,255,255);
static COLORREF g_lineHarpeCColor=RGB(235,45,45);
static COLORREF g_lineHarpeFColor=RGB(55,125,245);
static COLORREF g_lineHarpeDEGABColor=RGB(205,190,155);
static int g_ondePixelDiameter = 8;
static int g_ondePixelShift = 0;
static int g_fullScreenOndePixelDiameter = 8;
static int g_fullScreenOndePixelShift = 0;
static int g_ondePitchbendMPE = 36;
static int g_ondeMinimumExpression = 0;
static double g_ondeExpressionCurve = 2.00;
static int g_percuPixelW=4,g_percuPixelH=6,g_fullScreenPercuPixelW=8,g_fullScreenPercuPixelH=8;
static int g_percuSharpPixelShift=1,g_fullScreenPercuSharpPixelShift=1;
static COLORREF g_bottomTextsFontColor=RGB(205,210,225);static bool g_bottomTextsFontColorOverride=false;
static int g_fullScreenNotePixelW=8,g_fullScreenNotePixelH=8;
static int g_fullScreenLineThickness=2,g_fullScreenInterlinesH=24,g_fullScreenSharpPixelShift=1;
static int g_interlinesH=13;
static int g_displayRowY=34,g_fullScreenDisplayRowY=34;
static int g_firstVisibleNote = 12;
static int g_lastVisibleNote = 115;
static COLORREF g_linesC3Color = RGB(255, 210, 90);
static COLORREF g_linesCColor = RGB(125, 145, 190);
static int g_program[MIDI_CHANNELS] = {};
static int g_initialProgram[MIDI_CHANNELS] = {};
static bool g_channelUsed[MIDI_CHANNELS] = {};
static TCHAR g_programNames[128][64] = {};
static unsigned long long g_totalUsec = 0, g_elapsedUsec = 0;
static unsigned long long g_lastMs = 0;
static unsigned long long g_lastDisplayedSecond = ~0ULL;
static size_t g_eventIndex = 0;
static unsigned long long g_maxTick = 0;
static unsigned short g_division = 480;
static unsigned int g_initialTempo = 500000;
static unsigned int g_currentTempo = 500000;
static unsigned char g_initialTimeNumerator = 4, g_initialTimeDenominatorPower = 2;
static unsigned char g_currentTimeNumerator = 4, g_currentTimeDenominatorPower = 2;
static bool g_loaded = false, g_playing = false, g_finished = false;
static HMIDIOUT g_midiOut = NULL;
static TCHAR g_midiOutIniPath[MAX_PATH]={};
static UINT g_selectedMidiDevice=(UINT)-1;
static bool g_useMidiMapper=false;
static HWND g_settingsWnd=NULL,g_outputCombo=NULL,g_mapperCheck=NULL;
static HWND g_presetCombo=NULL,g_presetNameEdit=NULL;
static void DestroyBackBuffer();
static void AdjustWindowForDisplay(HWND hwnd);
static HDC g_backDC = NULL;
static HBITMAP g_backBitmap = NULL;
static HBITMAP g_oldBackBitmap = NULL;
static int g_backWidth = 0, g_backHeight = 0;
static const UINT KEY_EXTENDED_FLAG=0x10000;
static UINT g_keyLeft=VK_LEFT, g_keyRight=VK_RIGHT, g_keyPlayPause=VK_SPACE;
static UINT g_keyVolumeUp=VK_UP, g_keyVolumeDown=VK_DOWN;
static UINT g_keyMidiPanic='1';
static bool g_keyMidiPanicByChar=false;
static bool g_numpadZeroPaused=false;
static UINT g_keyMiniMode='M',g_keySettings='P',g_keyDisplayMode=VK_TAB;
static UINT g_keyPlay=VK_RETURN|KEY_EXTENDED_FLAG,g_keyStop=VK_NUMPAD0;
static UINT g_keyMarkerNext=VK_PRIOR,g_keyMarkerPrevious=VK_NEXT;
static UINT g_keyFullscreen='F',g_keyClose=VK_ESCAPE,g_keyInfos='I';
static UINT g_keyPresets[9]={'1','2','3','4','5','6','7','8','9'};
static int g_seekSeconds=5;
static int g_footerAppSize=12,g_footerAuthorSize=9,g_footerVersionSize=10;
static int g_modeFontSize=9;
static int g_buttonsFontSize=12;
static int g_trackTitleFontSize=17;
static int g_fullScreenTrackTitleFontSize=17;
static int g_textesFontSize=10;
static int g_instrumentFontSize=9;
static int g_fullScreenInstrumentFontSize=9;
static bool g_instrumentFontColorOverride=false;
static COLORREF g_instrumentFontColor=RGB(205,210,225);
static int g_musicdataFontSize=10;
static COLORREF g_footerAppColor=RGB(30,30,45),g_footerAuthorColor=RGB(30,30,45),g_footerVersionColor=RGB(30,30,45);
static bool g_fullscreen=false;
static bool g_miniMode=false;
static RECT g_miniRestoreRect={};
static int g_footerHeight=77;
static const int MINI_SCREEN_X=168;
static const int MINI_SCREEN_W=130,MINI_SCREEN_H=34;
static int MiniScreenTop(){int available=g_footerHeight-g_progressHeight;return g_progressHeight+(available-MINI_SCREEN_H)/2;}
static bool g_startFullscreen=false;
static COLORREF g_windowButtonsColor=RGB(49,46,72);
static bool g_windowButtonsHover=false;
static RECT g_windowedRect={};
static LONG_PTR g_windowedStyle=0;


static bool GetIniValueAnySection(const TCHAR* wantedKey,TCHAR* output,DWORD outputSize,const TCHAR* fallback) {
    if(!output||outputSize==0)return false;
    lstrcpyn(output,fallback?fallback:_T(""),(int)outputSize);
    FILE* file=NULL;
    if(_tfopen_s(&file,g_iniPath,_T("rt"))!=0||!file)return false;
    TCHAR line[1024]; bool found=false;
    while(_fgetts(line,(int)(sizeof(line)/sizeof(line[0])),file)) {
        TCHAR* p=line;
        while(*p==_T(' ')||*p==_T('\t'))++p;
        if(!*p||*p==_T(';')||*p==_T('#')||*p==_T('['))continue;
        TCHAR* equal=_tcschr(p,_T('='));
        if(!equal)continue;
        TCHAR* keyEnd=equal;
        while(keyEnd>p&&(keyEnd[-1]==_T(' ')||keyEnd[-1]==_T('\t')))--keyEnd;
        *keyEnd=0;
        if(_tcsicmp(p,wantedKey)!=0)continue;
        TCHAR* value=equal+1;
        while(*value==_T(' ')||*value==_T('\t'))++value;
        TCHAR* end=value+_tcslen(value);
        while(end>value&&(end[-1]==_T('\r')||end[-1]==_T('\n')||end[-1]==_T(' ')||end[-1]==_T('\t')))--end;
        *end=0; lstrcpyn(output,value,(int)outputSize); found=true; break;
    }
    fclose(file); return found;
}
static int GetIniIntAnySection(const TCHAR* key,int fallback) {
    TCHAR value[64]={};
    if(!GetIniValueAnySection(key,value,64,_T(""))||!value[0])return fallback;
    return (int)_tcstol(value,NULL,10);
}
static COLORREF ReadIniRgbAnySection(const TCHAR* key,COLORREF fallback) {
    TCHAR value[64]={};
    if(!GetIniValueAnySection(key,value,64,_T(""))||!value[0])return fallback;
    int r=GetRValue(fallback),g=GetGValue(fallback),b=GetBValue(fallback);
    if(_stscanf_s(value,_T("%d , %d , %d"),&r,&g,&b)!=3)return fallback;
    if(r<0||r>255||g<0||g>255||b<0||b>255)return fallback;
    return RGB(r,g,b);
}

static UINT ParseVirtualKey(const TCHAR* value, UINT fallback) {
    if(!value || !value[0]) return fallback;
    struct KeyName { const TCHAR* name; UINT code; };
    static const KeyName names[] = {
        {_T("LEFT"),VK_LEFT},{_T("RIGHT"),VK_RIGHT},{_T("UP"),VK_UP},{_T("DOWN"),VK_DOWN},
        {_T("SPACE"),VK_SPACE},{_T("HOME"),VK_HOME},{_T("END"),VK_END},
        {_T("PAGEUP"),VK_PRIOR},{_T("PAGEDOWN"),VK_NEXT},{_T("TAB"),VK_TAB},
        {_T("ENTER"),VK_RETURN},{_T("NUMPADENTER"),VK_RETURN|KEY_EXTENDED_FLAG},
        {_T("INSERT"),VK_INSERT},{_T("DELETE"),VK_DELETE},{_T("BACKSPACE"),VK_BACK},
        {_T("ESCAPE"),VK_ESCAPE},{_T("ESC"),VK_ESCAPE},{_T("CAPSLOCK"),VK_CAPITAL},
        {_T("PAUSE"),VK_PAUSE},{_T("SCROLLLOCK"),VK_SCROLL},{_T("PRINTSCREEN"),VK_SNAPSHOT},
        {_T("NUMPAD0"),VK_NUMPAD0},{_T("NUMPAD1"),VK_NUMPAD1},{_T("NUMPAD2"),VK_NUMPAD2},
        {_T("NUMPAD3"),VK_NUMPAD3},{_T("NUMPAD4"),VK_NUMPAD4},{_T("NUMPAD5"),VK_NUMPAD5},
        {_T("NUMPAD6"),VK_NUMPAD6},{_T("NUMPAD7"),VK_NUMPAD7},{_T("NUMPAD8"),VK_NUMPAD8},
        {_T("NUMPAD9"),VK_NUMPAD9},
        {_T("F1"),VK_F1},{_T("F2"),VK_F2},{_T("F3"),VK_F3},{_T("F4"),VK_F4},
        {_T("F5"),VK_F5},{_T("F6"),VK_F6},{_T("F7"),VK_F7},{_T("F8"),VK_F8},
        {_T("F9"),VK_F9},{_T("F10"),VK_F10},{_T("F11"),VK_F11},{_T("F12"),VK_F12}
    };
    for(size_t i=0;i<sizeof(names)/sizeof(names[0]);++i)
        if(_tcsicmp(value,names[i].name)==0)return names[i].code;
    if(value[0] && !value[1]) {
        TCHAR c=value[0];
        if(c>=_T('a')&&c<=_T('z'))c-=(_T('a')-_T('A'));
        if((c>=_T('A')&&c<=_T('Z'))||(c>=_T('0')&&c<=_T('9')))return (UINT)c;
    }
    if(!_tcsnicmp(value,_T("0x"),2)) {
        unsigned long n=_tcstoul(value+2,NULL,16);
        if(n>0&&n<=255)return (UINT)n;
    }
    return fallback;
}
static bool IsConfiguredKey(WPARAM key,LPARAM flags,UINT configured) {
    if((UINT)key!=(configured&0xFFFF))return false;
    if((configured&KEY_EXTENDED_FLAG)!=0)return (flags&(1LL<<24))!=0;
    if((configured&0xFFFF)==VK_RETURN)return (flags&(1LL<<24))==0;
    return true;
}
static void LoadLogoImage() {
    TCHAR path[MAX_PATH]={};
    lstrcpyn(path,g_iniPath,MAX_PATH);
    TCHAR* slash=_tcsrchr(path,_T('\\'));
    if(slash)*(slash+1)=0;
    _tcscat_s(path,MAX_PATH,_T("datas programme\\logo.png"));
    WCHAR widePath[MAX_PATH]={};
    MultiByteToWideChar(CP_ACP,0,path,-1,widePath,MAX_PATH);
    Gdiplus::Image* image=new Gdiplus::Image(widePath);
    if(image->GetLastStatus()==Gdiplus::Ok)g_logoImage=image;
    else delete image;
}

static void LoadInstrumentDisplaySettings() {
 TCHAR mode[32]={};GetIniValueAnySection(_T("instrumentsMidiMode"),mode,32,_T("canal"));
 g_trackMode=(_tcsicmp(mode,_T("track"))==0);
 g_percussionColor=ReadIniRgbAnySection(_T("PercussionColor"),RGB(230,110,190));
 g_midiLinearControlsColor=ReadIniRgbAnySection(_T("MidiLinearControlsColor"),RGB(205,150,55));
 TCHAR keywords[1024]={};
 GetIniValueAnySection(_T("OndeTrackKeywords"),keywords,1024,_T("ONDE MARTENOT,ONDEA,ONDE,THEREMIN"));
 char keywordText[2048]={};
#ifdef UNICODE
 WideCharToMultiByte(CP_ACP,0,keywords,-1,keywordText,(int)sizeof(keywordText),NULL,NULL);
#else
 lstrcpynA(keywordText,keywords,(int)sizeof(keywordText));
#endif
 g_ondeTrackKeywords.clear();
 char* context=NULL;
 for(char* token=strtok_s(keywordText,",",&context);token;token=strtok_s(NULL,",",&context)) {
     std::string key=token;
     size_t first=key.find_first_not_of(" \t\r\n");
     if(first==std::string::npos)continue;
     size_t last=key.find_last_not_of(" \t\r\n");
     key=key.substr(first,last-first+1);
     for(size_t i=0;i<key.size();++i) {
         unsigned char ch=(unsigned char)key[i];
         if(ch>='a'&&ch<='z')key[i]=(char)(ch-'a'+'A');
         else if(ch==0xE9||ch==0xC9)key[i]='E';
     }
     if(!key.empty())g_ondeTrackKeywords.push_back(key);
 }
 TCHAR harpKeywords[1024]={};
 GetIniValueAnySection(_T("HarpeTrackKeywords"),harpKeywords,1024,_T("HARPE"));
 char harpText[2048]={};
#ifdef UNICODE
 WideCharToMultiByte(CP_ACP,0,harpKeywords,-1,harpText,(int)sizeof(harpText),NULL,NULL);
#else
 lstrcpynA(harpText,harpKeywords,(int)sizeof(harpText));
#endif
 g_harpeTrackKeywords.clear();
 context=NULL;
 for(char* token=strtok_s(harpText,",",&context);token;token=strtok_s(NULL,",",&context)) {
     std::string key=token;
     size_t first=key.find_first_not_of(" \t\r\n");
     if(first==std::string::npos)continue;
     size_t last=key.find_last_not_of(" \t\r\n");
     key=key.substr(first,last-first+1);
     for(size_t i=0;i<key.size();++i)if(key[i]>='a'&&key[i]<='z')key[i]=(char)(key[i]-'a'+'A');
     if(!key.empty())g_harpeTrackKeywords.push_back(key);
 }
}
static void SaveInstrumentDisplaySettings() {
 WritePrivateProfileString(_T("Interface"),_T("instrumentsMidiMode"),g_trackMode?_T("track"):_T("canal"),g_iniPath);
}
static void LoadKeyboardSettings() {
    TCHAR value[32]={};
    GetIniValueAnySection(_T("Left"),value,32,_T("LEFT")); g_keyLeft=ParseVirtualKey(value,VK_LEFT);
    GetIniValueAnySection(_T("Right"),value,32,_T("RIGHT")); g_keyRight=ParseVirtualKey(value,VK_RIGHT);
    GetIniValueAnySection(_T("PlayPause"),value,32,_T("SPACE")); g_keyPlayPause=ParseVirtualKey(value,VK_SPACE);
    GetIniValueAnySection(_T("VolumeUp"),value,32,_T("UP")); g_keyVolumeUp=ParseVirtualKey(value,VK_UP);
    GetIniValueAnySection(_T("VolumeDown"),value,32,_T("DOWN")); g_keyVolumeDown=ParseVirtualKey(value,VK_DOWN);
    GetIniValueAnySection(_T("MidiPanic"),value,32,_T("!"));
    g_keyMidiPanicByChar=(_tcscmp(value,_T("!"))==0);
    g_keyMidiPanic=g_keyMidiPanicByChar?0:ParseVirtualKey(value,'1');
    g_seekSeconds=GetIniIntAnySection(_T("SeekSeconds"),5);
    if(g_seekSeconds<1)g_seekSeconds=1; if(g_seekSeconds>600)g_seekSeconds=600;
    GetIniValueAnySection(_T("MiniMode"),value,32,_T("M")); g_keyMiniMode=ParseVirtualKey(value,'M');
    GetIniValueAnySection(_T("Settings"),value,32,_T("P")); g_keySettings=ParseVirtualKey(value,'P');
    GetIniValueAnySection(_T("DisplayMode"),value,32,_T("TAB")); g_keyDisplayMode=ParseVirtualKey(value,VK_TAB);
    GetIniValueAnySection(_T("Play"),value,32,_T("NUMPADENTER")); g_keyPlay=ParseVirtualKey(value,VK_RETURN|KEY_EXTENDED_FLAG);
    GetIniValueAnySection(_T("Stop"),value,32,_T("NUMPAD0")); g_keyStop=ParseVirtualKey(value,VK_NUMPAD0);
    GetIniValueAnySection(_T("MarkerNext"),value,32,_T("PAGEUP")); g_keyMarkerNext=ParseVirtualKey(value,VK_PRIOR);
    GetIniValueAnySection(_T("MarkerPrevious"),value,32,_T("PAGEDOWN")); g_keyMarkerPrevious=ParseVirtualKey(value,VK_NEXT);
    GetIniValueAnySection(_T("FullScreen"),value,32,_T("F")); g_keyFullscreen=ParseVirtualKey(value,'F');
    GetIniValueAnySection(_T("Close"),value,32,_T("ESCAPE")); g_keyClose=ParseVirtualKey(value,VK_ESCAPE);
    GetIniValueAnySection(_T("Infos"),value,32,_T("I")); g_keyInfos=ParseVirtualKey(value,'I');
    static const TCHAR* presetKeys[9]={_T("Recallpreset1"),_T("Recallpreset2"),_T("Recallpreset3"),_T("Recallpreset4"),_T("Recallpreset5"),_T("Recallpreset6"),_T("Recallpreset7"),_T("Recallpreset8"),_T("Recallpreset9")};
    for(int i=0;i<9;++i){TCHAR fallback[2]={(TCHAR)(_T('1')+i),0};GetIniValueAnySection(presetKeys[i],value,32,fallback);g_keyPresets[i]=ParseVirtualKey(value,(UINT)(_T('1')+i));}
}
static void LoadColorPalette() {
 const TCHAR* keys[12] = {_T("C"),_T("C_SHARP"),_T("D"),_T("D_SHARP"),_T("E"),_T("F"),_T("F_SHARP"),_T("G"),_T("G_SHARP"),_T("A"),_T("A_SHARP"),_T("B")};
 for (int i=0;i<12;++i) {
  TCHAR value[64]={}; GetIniValueAnySection(keys[i],value,64,_T(""));
  int rgb[3]={GetRValue(g_noteColors[i]),GetGValue(g_noteColors[i]),GetBValue(g_noteColors[i])};
  int a=rgb[0],b=rgb[1],c=rgb[2];
  if (value[0] && _stscanf_s(value,_T("%d , %d , %d"),&a,&b,&c)==3) {
   if(a>=0&&a<=255)rgb[0]=a; if(b>=0&&b<=255)rgb[1]=b; if(c>=0&&c<=255)rgb[2]=c;
  }
  g_noteColors[i]=RGB(rgb[0],rgb[1],rgb[2]);
 }
 g_minimumNoteDisplayTimeMs=GetIniIntAnySection(_T("MinimumNoteDisplayTimeMs"),40);
  if(g_minimumNoteDisplayTimeMs<0)g_minimumNoteDisplayTimeMs=0;
  if(g_minimumNoteDisplayTimeMs>500)g_minimumNoteDisplayTimeMs=500;
  g_pitchBendDisplay=GetIniIntAnySection(_T("pitchbend"),1)!=0;
 g_pitchBendRange=GetIniIntAnySection(_T("pitchbendrange"),20);
 if(g_pitchBendRange<0)g_pitchBendRange=0;
 if(g_pitchBendRange>200)g_pitchBendRange=200;
 g_pitchbendMPE=GetIniIntAnySection(_T("PitchbendMPE"),12);
 if(g_pitchbendMPE<0)g_pitchbendMPE=0;
 if(g_pitchbendMPE>127)g_pitchbendMPE=127;
 g_pitchbendLineH=GetIniIntAnySection(_T("PitchbendLineH"),2);if(g_pitchbendLineH<0)g_pitchbendLineH=0;if(g_pitchbendLineH>32)g_pitchbendLineH=32;
 g_fullScreenPitchbendLineH=GetIniIntAnySection(_T("FullScreen_PitchbendLineH"),g_pitchbendLineH);if(g_fullScreenPitchbendLineH<0)g_fullScreenPitchbendLineH=0;if(g_fullScreenPitchbendLineH>32)g_fullScreenPitchbendLineH=32;
 g_ondePitchbendLineH=GetIniIntAnySection(_T("OndePitchbendLineH"),2);if(g_ondePitchbendLineH<0)g_ondePitchbendLineH=0;if(g_ondePitchbendLineH>32)g_ondePitchbendLineH=32;
 g_fullScreenOndePitchbendLineH=GetIniIntAnySection(_T("FullScreen_OndePitchbendLineH"),g_ondePitchbendLineH);if(g_fullScreenOndePitchbendLineH<0)g_fullScreenOndePitchbendLineH=0;if(g_fullScreenOndePitchbendLineH>32)g_fullScreenOndePitchbendLineH=32;
 g_pitchbendColor=ReadIniRgbAnySection(_T("pitchbandColor"),RGB(205,150,55));
 int minimum=GetIniIntAnySection(_T("VelocityMinimumPercent"),10);
 if(minimum<0)minimum=0; if(minimum>100)minimum=100;
 g_velocityMinimum=minimum/100.0;
 TCHAR curve[32]={}; GetIniValueAnySection(_T("VelocityCurve"),curve,32,_T("1.00"));
 double v=_tcstod(curve,NULL); if(v<0.10||v>4.00)v=1.00; g_velocityCurve=v;
 g_ondeMartenotColor=ReadIniRgbAnySection(_T("OndeMartenotColor"),RGB(255,255,255));
 g_lineHarpeCColor=ReadIniRgbAnySection(_T("LineHarpeCcolor"),RGB(235,45,45));
 g_lineHarpeFColor=ReadIniRgbAnySection(_T("LineHarpeFcolor"),RGB(55,125,245));
 g_lineHarpeDEGABColor=ReadIniRgbAnySection(_T("LineHarpeDEGABcolor"),RGB(205,190,155));
 g_ondePixelDiameter=GetIniIntAnySection(_T("OndePixelDiameter"),8);
 if(g_ondePixelDiameter<2)g_ondePixelDiameter=2;
 if(g_ondePixelDiameter>64)g_ondePixelDiameter=64;
 g_ondePixelShift=GetIniIntAnySection(_T("OndePixelShift"),0);
 if(g_ondePixelShift<-64)g_ondePixelShift=-64;
 if(g_ondePixelShift>64)g_ondePixelShift=64;
 g_fullScreenOndePixelDiameter=GetIniIntAnySection(_T("FullScreen_OndePixelDiameter"),g_ondePixelDiameter);
 if(g_fullScreenOndePixelDiameter<2)g_fullScreenOndePixelDiameter=2;
 if(g_fullScreenOndePixelDiameter>64)g_fullScreenOndePixelDiameter=64;
 g_fullScreenOndePixelShift=GetIniIntAnySection(_T("FullScreen_OndePixelShift"),g_ondePixelShift);
 if(g_fullScreenOndePixelShift<-64)g_fullScreenOndePixelShift=-64;
 if(g_fullScreenOndePixelShift>64)g_fullScreenOndePixelShift=64;
 g_ondePitchbendMPE=GetIniIntAnySection(_T("OndePitchbendMPE"),36);
 if(g_ondePitchbendMPE<0)g_ondePitchbendMPE=0;
 if(g_ondePitchbendMPE>127)g_ondePitchbendMPE=127;
 g_ondeMinimumExpression=GetIniIntAnySection(_T("OndeMinimumExpression"),0);
 if(g_ondeMinimumExpression<0)g_ondeMinimumExpression=0;
 if(g_ondeMinimumExpression>126)g_ondeMinimumExpression=126;
 TCHAR ondeCurve[32]={}; GetIniValueAnySection(_T("OndeExpressionCurve"),ondeCurve,32,_T("2.00"));
 g_ondeExpressionCurve=_tcstod(ondeCurve,NULL);
 if(g_ondeExpressionCurve<0.10||g_ondeExpressionCurve>4.00)g_ondeExpressionCurve=2.00;
}
static double SrgbToLinear(int x) {
 double c=x/255.0; return c<=0.04045?c/12.92:pow((c+0.055)/1.055,2.4);
}
static int LinearToSrgb(double x) {
 if(x<0)x=0; if(x>1)x=1;
 double c=x<=0.0031308?12.92*x:1.055*pow(x,1.0/2.4)-0.055;
 int n=(int)(c*255.0+0.5); if(n<0)n=0; if(n>255)n=255; return n;
}
static COLORREF DimSustainColor(COLORREF c){return RGB((GetRValue(c)+1)/2,(GetGValue(c)+1)/2,(GetBValue(c)+1)/2);}
static COLORREF ColorForNote(int note,int velocity) {
 COLORREF base=g_noteColors[note%12];
 double v=velocity/127.0;
 double factor=g_velocityMinimum+(1.0-g_velocityMinimum)*pow(v,g_velocityCurve);
 return RGB(LinearToSrgb(SrgbToLinear(GetRValue(base))*factor),
            LinearToSrgb(SrgbToLinear(GetGValue(base))*factor),
            LinearToSrgb(SrgbToLinear(GetBValue(base))*factor));
}


static COLORREF ColorForOndeExpression(int expression) {
 if(expression<0)expression=0; if(expression>127)expression=127;
 if(expression<=g_ondeMinimumExpression)return RGB(0,0,0);
 double e=(expression-g_ondeMinimumExpression)/(double)(127-g_ondeMinimumExpression);
 double factor=pow(e,g_ondeExpressionCurve);
 return RGB(LinearToSrgb(SrgbToLinear(GetRValue(g_ondeMartenotColor))*factor),
            LinearToSrgb(SrgbToLinear(GetGValue(g_ondeMartenotColor))*factor),
            LinearToSrgb(SrgbToLinear(GetBValue(g_ondeMartenotColor))*factor));
}

static void LoadInterfaceColors() {
    // Footer controls typography
    g_buttonsFontSize=GetIniIntAnySection(_T("g_buttonsFontSize"),12);
    if(g_buttonsFontSize<6)g_buttonsFontSize=6;
    if(g_buttonsFontSize>40)g_buttonsFontSize=40;
    g_modeFontSize=GetIniIntAnySection(_T("g_modeFontSize"),9);
    if(g_modeFontSize<6)g_modeFontSize=6;
    if(g_modeFontSize>40)g_modeFontSize=40;

    g_infoWindowWidth=GetIniIntAnySection(_T("InfoWindowWidth"),350);
    if(g_infoWindowWidth<160)g_infoWindowWidth=160;if(g_infoWindowWidth>1000)g_infoWindowWidth=1000;
    g_trackTitleFontSize=GetIniIntAnySection(_T("TrackTitleFontSize"),17);
    if(g_trackTitleFontSize<8)g_trackTitleFontSize=8;if(g_trackTitleFontSize>40)g_trackTitleFontSize=40;
    g_fullScreenTrackTitleFontSize=GetIniIntAnySection(_T("FullScreen_TrackTitleFontSize"),g_trackTitleFontSize);
    if(g_fullScreenTrackTitleFontSize<8)g_fullScreenTrackTitleFontSize=8;if(g_fullScreenTrackTitleFontSize>40)g_fullScreenTrackTitleFontSize=40;
    g_textesFontSize=GetIniIntAnySection(_T("TextesFontSize"),10);
    if(g_textesFontSize<6)g_textesFontSize=6;if(g_textesFontSize>30)g_textesFontSize=30;
    g_bottomTextsFontColorOverride=false;TCHAR bottomColorText[64]={};
    if(GetIniValueAnySection(_T("BottomTextsFontColor"),bottomColorText,64,_T(""))){int r=0,g=0,b=0;if(_stscanf_s(bottomColorText,_T("%d , %d , %d"),&r,&g,&b)==3&&r>=0&&r<=255&&g>=0&&g<=255&&b>=0&&b<=255){g_bottomTextsFontColor=RGB(r,g,b);g_bottomTextsFontColorOverride=true;}}
    g_instrumentFontSize=GetIniIntAnySection(_T("InstrumentFontSize"),9);
    g_instrumentFontColorOverride=false;
    TCHAR instrumentFontColor[64]={};
    GetPrivateProfileString(_T("Interface"),_T("InstrumentFontColor"),_T(""),instrumentFontColor,64,g_iniPath);
    if(!instrumentFontColor[0])GetIniValueAnySection(_T("InstrumentFontColor"),instrumentFontColor,64,_T(""));
    if(instrumentFontColor[0]){
        int r=0,g=0,b=0;
        if(_stscanf_s(instrumentFontColor,_T("%d , %d , %d"),&r,&g,&b)==3 && r>=0&&r<=255 && g>=0&&g<=255 && b>=0&&b<=255){
            g_instrumentFontColor=RGB(r,g,b);
            g_instrumentFontColorOverride=true;
        }
    }
    if(g_instrumentFontSize<6)g_instrumentFontSize=6;if(g_instrumentFontSize>24)g_instrumentFontSize=24;
    g_fullScreenInstrumentFontSize=GetIniIntAnySection(_T("FullScreen_InstrumentFontSize"),g_instrumentFontSize);
    if(g_fullScreenInstrumentFontSize<6)g_fullScreenInstrumentFontSize=6;if(g_fullScreenInstrumentFontSize>24)g_fullScreenInstrumentFontSize=24;
    g_musicdataFontSize=GetIniIntAnySection(_T("MusicdataFontSize"),10);
    if(g_musicdataFontSize<6)g_musicdataFontSize=6;if(g_musicdataFontSize>24)g_musicdataFontSize=24;
    g_footerHeight=GetIniIntAnySection(_T("FooterHeight"),77);
    if(g_footerHeight<65)g_footerHeight=65;if(g_footerHeight>240)g_footerHeight=240;
    g_footerAppSize=GetIniIntAnySection(_T("AppNameFontSize"),12);
    g_footerAuthorSize=GetIniIntAnySection(_T("AuthorFontSize"),9);
    g_footerVersionSize=GetIniIntAnySection(_T("VersionFontSize"),10);
    if(g_footerAppSize<6)g_footerAppSize=6;if(g_footerAppSize>30)g_footerAppSize=30;
    if(g_footerAuthorSize<6)g_footerAuthorSize=6;if(g_footerAuthorSize>30)g_footerAuthorSize=30;
    if(g_footerVersionSize<6)g_footerVersionSize=6;if(g_footerVersionSize>30)g_footerVersionSize=30;
    g_footerAppColor=ReadIniRgbAnySection(_T("AppNameColor"),RGB(30,30,45));
    g_footerAuthorColor=ReadIniRgbAnySection(_T("AuthorColor"),RGB(30,30,45));
    g_footerVersionColor=ReadIniRgbAnySection(_T("VersionColor"),RGB(30,30,45));
    g_uiBackground = ReadIniRgbAnySection(_T("Background"),RGB(49,46,72));
    g_uiLines = ReadIniRgbAnySection(_T("Lines"),RGB(105,103,139));
    g_uiProgress = ReadIniRgbAnySection(_T("ProgressBar"),RGB(225,225,220));
    g_uiTransportTop = ReadIniRgbAnySection(_T("ProgressBackground"),RGB(105,111,112));
    g_uiTransportBottom = ReadIniRgbAnySection(_T("TransportZoneBackground"),RGB(57,62,65));
    g_uiTransportEdge = ReadIniRgbAnySection(_T("ProgressTopEdge"),RGB(150,155,155));
    g_leftDisplayCC=GetIniIntAnySection(_T("LeftdisplayCC"),7);if(g_leftDisplayCC<0)g_leftDisplayCC=0;if(g_leftDisplayCC>127)g_leftDisplayCC=127;
    g_progressHeight = GetIniIntAnySection(_T("ProgressHeight"),24);
    if (g_progressHeight < 2) g_progressHeight = 2;
    if (g_progressHeight > 28) g_progressHeight = 28;
    TCHAR notePixelWH[64]={};
    TCHAR noteCC11Range[64]={};
    if(GetIniValueAnySection(_T("NoteCC11H1H2"),noteCC11Range,64,_T(""))&&_stscanf_s(noteCC11Range,_T(" %d , %d"),&g_noteCC11H1,&g_noteCC11H2)==2){if(g_noteCC11H1<0)g_noteCC11H1=0;if(g_noteCC11H2<0)g_noteCC11H2=0;if(g_noteCC11H1>64)g_noteCC11H1=64;if(g_noteCC11H2>64)g_noteCC11H2=64;if(g_noteCC11H1>g_noteCC11H2)std::swap(g_noteCC11H1,g_noteCC11H2);}
    TCHAR ondeNoteCC11Range[64]={};
    if(GetIniValueAnySection(_T("OndeNoteCC11D1D2"),ondeNoteCC11Range,64,_T(""))&&_stscanf_s(ondeNoteCC11Range,_T(" %d , %d"),&g_ondeNoteCC11D1,&g_ondeNoteCC11D2)==2){if(g_ondeNoteCC11D1<0)g_ondeNoteCC11D1=0;if(g_ondeNoteCC11D2<0)g_ondeNoteCC11D2=0;if(g_ondeNoteCC11D1>64)g_ondeNoteCC11D1=64;if(g_ondeNoteCC11D2>64)g_ondeNoteCC11D2=64;if(g_ondeNoteCC11D1>g_ondeNoteCC11D2)std::swap(g_ondeNoteCC11D1,g_ondeNoteCC11D2);}
    g_fullScreenNoteCC11H1=g_noteCC11H1;g_fullScreenNoteCC11H2=g_noteCC11H2;
    TCHAR fullNoteCC11Range[64]={};if(GetIniValueAnySection(_T("FullScreen_NoteCC11H1H2"),fullNoteCC11Range,64,_T(""))&&_stscanf_s(fullNoteCC11Range,_T(" %d , %d"),&g_fullScreenNoteCC11H1,&g_fullScreenNoteCC11H2)==2){if(g_fullScreenNoteCC11H1<0)g_fullScreenNoteCC11H1=0;if(g_fullScreenNoteCC11H2<0)g_fullScreenNoteCC11H2=0;if(g_fullScreenNoteCC11H1>64)g_fullScreenNoteCC11H1=64;if(g_fullScreenNoteCC11H2>64)g_fullScreenNoteCC11H2=64;if(g_fullScreenNoteCC11H1>g_fullScreenNoteCC11H2)std::swap(g_fullScreenNoteCC11H1,g_fullScreenNoteCC11H2);}
    g_fullScreenOndeNoteCC11D1=g_ondeNoteCC11D1;g_fullScreenOndeNoteCC11D2=g_ondeNoteCC11D2;
    TCHAR fullOndeNoteCC11Range[64]={};if(GetIniValueAnySection(_T("FullScreen_OndeNoteCC11D1D2"),fullOndeNoteCC11Range,64,_T(""))&&_stscanf_s(fullOndeNoteCC11Range,_T(" %d , %d"),&g_fullScreenOndeNoteCC11D1,&g_fullScreenOndeNoteCC11D2)==2){if(g_fullScreenOndeNoteCC11D1<0)g_fullScreenOndeNoteCC11D1=0;if(g_fullScreenOndeNoteCC11D2<0)g_fullScreenOndeNoteCC11D2=0;if(g_fullScreenOndeNoteCC11D1>64)g_fullScreenOndeNoteCC11D1=64;if(g_fullScreenOndeNoteCC11D2>64)g_fullScreenOndeNoteCC11D2=64;if(g_fullScreenOndeNoteCC11D1>g_fullScreenOndeNoteCC11D2)std::swap(g_fullScreenOndeNoteCC11D1,g_fullScreenOndeNoteCC11D2);}
    if(GetIniValueAnySection(_T("NotePixelWH"),notePixelWH,64,_T(""))) {
        int nw=4,nh=6;
        if(_stscanf_s(notePixelWH,_T(" %d , %d"),&nw,&nh)==2) {
            if(nw>=1&&nw<=32)g_notePixelW=nw;
            if(nh>=1&&nh<=32)g_notePixelH=nh;
        }
    }
    g_fullScreenNotePixelW=8;g_fullScreenNotePixelH=8;
    TCHAR percuPixelWH[64]={};if(GetIniValueAnySection(_T("PercuPixelWH"),percuPixelWH,64,_T(""))){int nw=4,nh=6;if(_stscanf_s(percuPixelWH,_T(" %d , %d"),&nw,&nh)==2){if(nw>=1&&nw<=32)g_percuPixelW=nw;if(nh>=1&&nh<=32)g_percuPixelH=nh;}}
    TCHAR fullPercuPixelWH[64]={};if(GetIniValueAnySection(_T("FullScreen_PercuPixelWH"),fullPercuPixelWH,64,_T(""))){int nw=8,nh=8;if(_stscanf_s(fullPercuPixelWH,_T(" %d , %d"),&nw,&nh)==2){if(nw>=1&&nw<=64)g_fullScreenPercuPixelW=nw;if(nh>=1&&nh<=64)g_fullScreenPercuPixelH=nh;}}
    g_percuSharpPixelShift=GetIniIntAnySection(_T("PercuSharpPixelShift"),GetIniIntAnySection(_T("SharpPixelShift"),1));if(g_percuSharpPixelShift<0)g_percuSharpPixelShift=0;if(g_percuSharpPixelShift>8)g_percuSharpPixelShift=8;
    g_fullScreenPercuSharpPixelShift=GetIniIntAnySection(_T("FullScreen_PercuSharpPixelShift"),GetIniIntAnySection(_T("FullScreen_SharpPixelShift"),1));if(g_fullScreenPercuSharpPixelShift<0)g_fullScreenPercuSharpPixelShift=0;if(g_fullScreenPercuSharpPixelShift>16)g_fullScreenPercuSharpPixelShift=16;
    TCHAR fullNotePixelWH[64]={};
    if(GetIniValueAnySection(_T("FullScreen_NotePixelWH"),fullNotePixelWH,64,_T(""))){int nw=8,nh=8;if(_stscanf_s(fullNotePixelWH,_T(" %d , %d"),&nw,&nh)==2){if(nw>=1&&nw<=64)g_fullScreenNotePixelW=nw;if(nh>=1&&nh<=64)g_fullScreenNotePixelH=nh;}}
    g_fullScreenDisplayRowY=GetIniIntAnySection(_T("FullScreen_DisplayRowY"),34);if(g_fullScreenDisplayRowY<0)g_fullScreenDisplayRowY=0;if(g_fullScreenDisplayRowY>4000)g_fullScreenDisplayRowY=4000;
    g_displayRowY=GetIniIntAnySection(_T("DisplayRowY"),34);if(g_displayRowY<0)g_displayRowY=0;if(g_displayRowY>4000)g_displayRowY=4000;
    g_fullScreenLineThickness=GetIniIntAnySection(_T("FullScreen_LineThickness"),2);if(g_fullScreenLineThickness<1)g_fullScreenLineThickness=1;if(g_fullScreenLineThickness>128)g_fullScreenLineThickness=128;
    g_fullScreenInterlinesH=GetIniIntAnySection(_T("FullScreen_InterlinesH"),24);if(g_fullScreenInterlinesH<1)g_fullScreenInterlinesH=1;if(g_fullScreenInterlinesH>100)g_fullScreenInterlinesH=100;
    g_interlinesH=GetIniIntAnySection(_T("InterlinesH"),13);if(g_interlinesH<1)g_interlinesH=1;if(g_interlinesH>100)g_interlinesH=100;
    g_fullScreenSharpPixelShift=GetIniIntAnySection(_T("FullScreen_SharpPixelShift"),1);if(g_fullScreenSharpPixelShift<0)g_fullScreenSharpPixelShift=0;if(g_fullScreenSharpPixelShift>16)g_fullScreenSharpPixelShift=16;
    g_sharpPixelShift = GetIniIntAnySection(_T("SharpPixelShift"),1);
    if(g_sharpPixelShift<0)g_sharpPixelShift=0;
    if(g_sharpPixelShift>8)g_sharpPixelShift=8;
    g_lineThickness = GetIniIntAnySection(_T("LineThickness"),2);
    if (g_lineThickness < 1) g_lineThickness = 1;
    if (g_lineThickness > 8) g_lineThickness = 8;
    g_firstVisibleNote = GetIniIntAnySection(_T("FirstNote"),12);
    g_lastVisibleNote = GetIniIntAnySection(_T("LastNote"),115);
    if (g_firstVisibleNote < 0) g_firstVisibleNote = 0;
    if (g_firstVisibleNote > 126) g_firstVisibleNote = 126;
    if (g_lastVisibleNote < 1) g_lastVisibleNote = 1;
    if (g_lastVisibleNote > 127) g_lastVisibleNote = 127;
    if (g_lastVisibleNote <= g_firstVisibleNote) { g_firstVisibleNote = 12; g_lastVisibleNote = 115; }
    g_linesC3Color = ReadIniRgbAnySection(_T("LinesMiddleC3color"),RGB(255,210,90));
    g_linesCColor = ReadIniRgbAnySection(_T("LinesCOctavesCcolor"),RGB(125,145,190));
    g_verticalPanCenterLine = ReadIniRgbAnySection(_T("verticalPanCenterLine"),RGB(110,100,75));
    g_windowButtonsColor = ReadIniRgbAnySection(_T("WindowButtonsColor"),g_uiBackground);
}

static unsigned short ReadBE16(const unsigned char* p) {
    return (unsigned short)((p[0] << 8) | p[1]);
}
static unsigned int ReadBE32(const unsigned char* p) {
    return ((unsigned int)p[0] << 24) | ((unsigned int)p[1] << 16) | ((unsigned int)p[2] << 8) | p[3];
}
static bool ReadVLQ(const std::vector<unsigned char>& b, size_t& p, size_t end, unsigned int& value) {
    value = 0;
    for (int n = 0; n < 4; ++n) {
        if (p >= end) return false;
        unsigned char c = b[p++];
        value = (value << 7) | (c & 0x7f);
        if (!(c & 0x80)) return true;
    }
    return false;
}

static std::string MidiTextToAnsi(const unsigned char* data,unsigned int length) {
    std::string raw((const char*)data,length);
    if(raw.empty())return raw;
    int count=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,raw.c_str(),(int)raw.size(),NULL,0);
    if(count>0) {
        std::vector<WCHAR> wide((size_t)count+1,0);
        MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,raw.c_str(),(int)raw.size(),wide.data(),count);
        int bytes=WideCharToMultiByte(CP_ACP,0,wide.data(),count,NULL,0,NULL,NULL);
        if(bytes>0) { std::string converted((size_t)bytes,'\\0'); WideCharToMultiByte(CP_ACP,0,wide.data(),count,&converted[0],bytes,NULL,NULL); raw.swap(converted); }
    }
    for(size_t i=0;i<raw.size();++i)if((unsigned char)raw[i]<32)raw[i]=' ';
    return raw;
}
static bool ReadXmlAttribute(const std::string& tag, const char* attribute, std::string& value) {
    std::string key = attribute;
    key += "=";
    size_t p = tag.find(key);
    if (p == std::string::npos) return false;
    p += key.size();
    if (p >= tag.size() || (tag[p] != '"' && tag[p] != '\'')) return false;
    char quote = tag[p++];
    size_t end = tag.find(quote, p);
    if (end == std::string::npos) return false;
    value.assign(tag, p, end - p);
    return true;
}
static void LoadProgramNames() {
    TCHAR path[MAX_PATH];
    lstrcpyn(path, g_iniPath, MAX_PATH);
    TCHAR* slash = _tcsrchr(path, _T('\\'));
    if (slash) *(slash + 1) = 0;
    _tcscat_s(path, MAX_PATH, _T("datas programme\\GM-XG.XML"));

    FILE* f = NULL;
    if (_tfopen_s(&f, path, _T("rb")) != 0 || !f) return;
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (size <= 0 || size > 1024 * 1024) { fclose(f); return; }
    std::string xml((size_t)size, '\0');
    size_t read = fread(&xml[0], 1, xml.size(), f);
    fclose(f);
    if (read != xml.size()) return;

    size_t pos = 0;
    while ((pos = xml.find("<Program", pos)) != std::string::npos) {
        size_t end = xml.find('>', pos);
        if (end == std::string::npos) break;
        std::string tag = xml.substr(pos, end - pos + 1);
        std::string numberText, name;
        if (ReadXmlAttribute(tag, "number", numberText) &&
            ReadXmlAttribute(tag, "name", name)) {
            int number = atoi(numberText.c_str());
            if (number >= 1 && number <= 128 && !name.empty()) {
                #ifdef UNICODE
                MultiByteToWideChar(CP_UTF8, 0, name.c_str(), -1, g_programNames[number - 1], 64);
                #else
                int chars = MultiByteToWideChar(CP_UTF8, 0, name.c_str(), -1, NULL, 0);
                if (chars > 0) {
                    WCHAR wideName[64] = {};
                    if (chars > 64) chars = 64;
                    MultiByteToWideChar(CP_UTF8, 0, name.c_str(), -1, wideName, chars);
                    WideCharToMultiByte(CP_ACP, 0, wideName, -1, g_programNames[number - 1], 64, NULL, NULL);
                }
                #endif
            }
        }
        pos = end + 1;
    }
}

static void SendMidiShort(unsigned char status, unsigned char data1, unsigned char data2) {
    if (!g_midiOut) return;
    DWORD message = (DWORD)status | ((DWORD)(data1 & 0x7f) << 8) | ((DWORD)(data2 & 0x7f) << 16);
    midiOutShortMsg(g_midiOut, message);
}
static void AllNotesOff() {
    if (!g_midiOut) return;
    for (int ch = 0; ch < MIDI_CHANNELS; ++ch) {
        SendMidiShort((unsigned char)(0xB0 | ch), 64, 0);
        SendMidiShort((unsigned char)(0xB0 | ch), 123, 0);
    }
}
static void MidiPanic() {
    if(g_midiOut) {
        for(int ch=0;ch<MIDI_CHANNELS;++ch)
            SendMidiShort((unsigned char)(0xB0|ch),123,0);
    }
    memset(g_active,0,sizeof(g_active));memset(g_sustain,0,sizeof(g_sustain));memset(g_sustainHeld,0,sizeof(g_sustainHeld));
    memset(g_velocity,0,sizeof(g_velocity));
    for(size_t t=0;t<g_trackActive.size();++t) {
        std::fill(g_trackActive[t].begin(),g_trackActive[t].end(),0);
        std::fill(g_trackPercussionActive[t].begin(),g_trackPercussionActive[t].end(),0);std::fill(g_trackSustainHeld[t].begin(),g_trackSustainHeld[t].end(),0);
        std::fill(g_trackVelocity[t].begin(),g_trackVelocity[t].end(),0);
        std::fill(g_trackPercussionVelocity[t].begin(),g_trackPercussionVelocity[t].end(),0);
    }
}
static void BuildMidiOutIniPath() {
    TCHAR exe[MAX_PATH]={};GetModuleFileName(NULL,exe,MAX_PATH);
    lstrcpyn(g_midiOutIniPath,exe,MAX_PATH);
    TCHAR* slash=_tcsrchr(g_midiOutIniPath,_T('\\'));
    if(slash)*(slash+1)=0;
    _tcscat_s(g_midiOutIniPath,MAX_PATH,_T("MIDIOUT.INI"));
}
static void LoadMidiOutputSettings() {
    BuildMidiOutIniPath();
    g_useMidiMapper=GetPrivateProfileInt(_T("MidiOut"),_T("UseMidiMapper"),0,g_midiOutIniPath)!=0;
    TCHAR savedName[256]={};
    GetPrivateProfileString(_T("MidiOut"),_T("DeviceName"),_T("Microsoft GS Wavetable Synth"),savedName,256,g_midiOutIniPath);
    UINT count=midiOutGetNumDevs();
    g_selectedMidiDevice=(UINT)-1;
    int savedIndex=GetPrivateProfileInt(_T("MidiOut"),_T("DeviceIndex"),-1,g_midiOutIniPath);
    for(UINT i=0;i<count;++i){MIDIOUTCAPS caps={};if(midiOutGetDevCaps(i,&caps,sizeof(caps))==MMSYSERR_NOERROR&&_tcsicmp(caps.szPname,savedName)==0){g_selectedMidiDevice=i;break;}}
    if(g_selectedMidiDevice==(UINT)-1&&savedIndex>=0&&(UINT)savedIndex<count)g_selectedMidiDevice=(UINT)savedIndex;
    if(g_selectedMidiDevice==(UINT)-1)for(UINT i=0;i<count;++i){MIDIOUTCAPS caps={};if(midiOutGetDevCaps(i,&caps,sizeof(caps))==MMSYSERR_NOERROR&&_tcsicmp(caps.szPname,_T("Microsoft GS Wavetable Synth"))==0){g_selectedMidiDevice=i;break;}}
    if(g_selectedMidiDevice==(UINT)-1&&count>0)g_selectedMidiDevice=0;
    if(g_selectedMidiDevice==(UINT)-1)g_useMidiMapper=true;
}
static void SaveMidiOutputSettings() {
    WritePrivateProfileString(_T("MidiOut"),_T("UseMidiMapper"),g_useMidiMapper?_T("1"):_T("0"),g_midiOutIniPath);
    TCHAR index[32]={};_stprintf_s(index,_T("%u"),g_selectedMidiDevice);
    WritePrivateProfileString(_T("MidiOut"),_T("DeviceIndex"),index,g_midiOutIniPath);
    if(!g_useMidiMapper){MIDIOUTCAPS caps={};if(midiOutGetDevCaps(g_selectedMidiDevice,&caps,sizeof(caps))==MMSYSERR_NOERROR)WritePrivateProfileString(_T("MidiOut"),_T("DeviceName"),caps.szPname,g_midiOutIniPath);}
}
static bool OpenMidiOutput(HWND owner) {
    if(g_midiOut){AllNotesOff();midiOutClose(g_midiOut);g_midiOut=NULL;}
    UINT device=g_useMidiMapper?MIDI_MAPPER:g_selectedMidiDevice;
    MMRESULT result=midiOutOpen(&g_midiOut,device,0,0,CALLBACK_NULL);
    if(result==MMSYSERR_NOERROR){AllNotesOff();return true;}
    g_midiOut=NULL;
    TCHAR message[512]={};
    if(g_useMidiMapper)lstrcpyn(message,_T("Windows MIDI Mapper could not be opened.\\nMIDI PIXEL will remain available in visual-only mode."),512);
    else {MIDIOUTCAPS caps={};TCHAR name[256]=_T("Selected MIDI output");if(midiOutGetDevCaps(g_selectedMidiDevice,&caps,sizeof(caps))==MMSYSERR_NOERROR)lstrcpyn(name,caps.szPname,256);_stprintf_s(message,_T("The MIDI output \"%s\" could not be opened.\\nMIDI PIXEL will remain available in visual-only mode."),name);}
    MessageBox(owner,message,_T("MIDI PIXEL - MIDI output"),MB_ICONWARNING|MB_OK);
    return false;
}
static void CloseMidiOutput() {
    if (!g_midiOut) return;
    AllNotesOff();
    midiOutClose(g_midiOut);
    g_midiOut = NULL;
}
static void ResumeActiveNotes() {
    if (!g_midiOut) return;
    for (int ch = 0; ch < MIDI_CHANNELS; ++ch) {
        for (int note = 0; note < MIDI_NOTES; ++note) {
            if (g_active[ch][note] && g_velocity[ch][note] > 0)
                SendMidiShort((unsigned char)(0x90 | ch), (unsigned char)note, (unsigned char)g_velocity[ch][note]);
        }
    }
}
static void ClearPlayback() {
    memset(g_active, 0, sizeof(g_active));memset(g_sustain,0,sizeof(g_sustain));memset(g_sustainHeld,0,sizeof(g_sustainHeld));
    memset(g_noteDisplayUntil,0,sizeof(g_noteDisplayUntil));
    memset(g_noteDisplayVelocity,0,sizeof(g_noteDisplayVelocity));
    memset(g_pitchBend,0,sizeof(g_pitchBend));
    for(size_t t=0;t<g_harpePedals.size();++t)std::fill(g_harpePedals[t].begin(),g_harpePedals[t].end(),0);
    for(size_t t=0;t<g_harpeNoteMap.size();++t)for(int ch=0;ch<MIDI_CHANNELS;++ch)for(int n=0;n<MIDI_NOTES;++n)g_harpeNoteMap[t][ch][n].clear();
    memset(g_channelCC85,0,sizeof(g_channelCC85));memset(g_channelCC85Seen,0,sizeof(g_channelCC85Seen));
    std::fill(g_trackCC85.begin(),g_trackCC85.end(),0);std::fill(g_trackCC85Seen.begin(),g_trackCC85Seen.end(),0);
    for(int ch=0;ch<MIDI_CHANNELS;++ch)SendMidiShort((unsigned char)(0xE0|ch),0,64);
    std::fill(g_trackExpression.begin(),g_trackExpression.end(),127);
    std::fill(g_trackExpressionSeen.begin(),g_trackExpressionSeen.end(),0);
    std::fill(g_trackLeftDisplay.begin(),g_trackLeftDisplay.end(),g_leftDisplayCC==10?64:127);
    std::fill(g_trackLeftDisplaySeen.begin(),g_trackLeftDisplaySeen.end(),0);
    std::fill(g_trackPan.begin(),g_trackPan.end(),64);
    memset(g_velocity, 0, sizeof(g_velocity));
    for(size_t t=0;t<g_trackActive.size();++t){std::fill(g_trackNoteDisplayUntil[t].begin(),g_trackNoteDisplayUntil[t].end(),0);std::fill(g_trackNoteDisplayVelocity[t].begin(),g_trackNoteDisplayVelocity[t].end(),0);std::fill(g_trackNoteChannel[t].begin(),g_trackNoteChannel[t].end(),-1);std::fill(g_trackActive[t].begin(),g_trackActive[t].end(),0);std::fill(g_trackPercussionActive[t].begin(),g_trackPercussionActive[t].end(),0);std::fill(g_trackSustainHeld[t].begin(),g_trackSustainHeld[t].end(),0);std::fill(g_trackVelocity[t].begin(),g_trackVelocity[t].end(),0);std::fill(g_trackPercussionVelocity[t].begin(),g_trackPercussionVelocity[t].end(),0);}
    memcpy(g_program, g_initialProgram, sizeof(g_program));
    g_elapsedUsec = 0;
    g_lastDisplayedSecond = ~0ULL;
    g_eventIndex = 0;
    g_lastMs = 0;
    g_currentTempo = g_initialTempo;
    g_currentTimeNumerator = g_initialTimeNumerator;
    g_currentTimeDenominatorPower = g_initialTimeDenominatorPower;
    g_finished = false;
}
static bool LoadMidiFile(const TCHAR* path) {
    FILE* f = NULL;
    if (_tfopen_s(&f, path, _T("rb")) != 0 || !f) return false;
    fseek(f, 0, SEEK_END);
    long fileSize = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (fileSize < 14 || fileSize > 64 * 1024 * 1024) { fclose(f); return false; }
    std::vector<unsigned char> bytes((size_t)fileSize);
    if (fread(bytes.data(), 1, bytes.size(), f) != bytes.size()) { fclose(f); return false; }
    fclose(f);
    if (memcmp(bytes.data(), "MThd", 4) != 0 || ReadBE32(&bytes[4]) < 6) return false;
    unsigned short format = ReadBE16(&bytes[8]);
    unsigned short trackCount = ReadBE16(&bytes[10]);
    unsigned short division = ReadBE16(&bytes[12]);
    if (format > 1 || trackCount == 0 || (division & 0x8000)) return false;

    std::vector<MidiEvent> events;
    std::vector<TempoEvent> tempos;
    std::vector<TimeSignatureEvent> timeSignatures;
    std::vector<TrackInfo> tracks;
    std::vector<MidiTextInfo> midiText;
    size_t pos = 8 + ReadBE32(&bytes[4]);
    unsigned long long maxTick = 0;
    for (unsigned int ti = 0; ti < trackCount; ++ti) {
        if (pos + 8 > bytes.size() || memcmp(&bytes[pos], "MTrk", 4) != 0) return false;
        unsigned int chunkLen = ReadBE32(&bytes[pos + 4]);
        pos += 8;
        if (pos + chunkLen > bytes.size()) return false;
        size_t p = pos, end = pos + chunkLen;
        unsigned long long tick = 0;
        unsigned char running = 0;
        TrackInfo track;
        while (p < end) {
            unsigned int delta = 0;
            if (!ReadVLQ(bytes, p, end, delta)) return false;
            tick += delta;
            if (p >= end) break;
            unsigned char status = bytes[p];
            if (status & 0x80) {
                ++p;
                if (status < 0xf0) running = status;
            } else {
                if (!running) return false;
                status = running;
            }

            if (status == 0xff) {
                if (p >= end) return false;
                unsigned char metaType = bytes[p++];
                unsigned int len = 0;
                if (!ReadVLQ(bytes, p, end, len) || p + len > end) return false;
                const unsigned char* payload = &bytes[p];
                if (metaType == 0x03 && len > 0) track.name = MidiTextToAnsi(payload,len);
                if(len>0) {
                    const char* label=NULL;
                    switch(metaType) {
                    case 0x01: label="Text"; break;
                    case 0x02: label="Copyright"; break;
                    case 0x04: label="Instrument"; break;
                    case 0x05: label="Lyric"; break;
                    case 0x06: label="Marker"; break;
                    case 0x07: label="Cue"; break;
                    }
                    if(metaType==0x03) label="Sequence";
                    if(label && (metaType==0x01 || metaType==0x02 || metaType==0x03 || metaType==0x05 || metaType==0x06 || metaType==0x07)) {
                        std::string textValue=MidiTextToAnsi(payload,len);
                        bool hasVisibleText=false;
                        for(size_t ci=0;ci<textValue.size();++ci) {
                            unsigned char ch=(unsigned char)textValue[ci];
                            if(ch!=0 && ch!=' ' && ch!='\t' && ch!='\r' && ch!='\n') { hasVisibleText=true; break; }
                        }
                        if(hasVisibleText || metaType==0x06) midiText.push_back({tick,0,label,textValue});
                    }
                }
                if (metaType == 0x51 && len == 3) {
                    unsigned int tempo = ((unsigned int)payload[0] << 16) | ((unsigned int)payload[1] << 8) | payload[2];
                    if (tempo) tempos.push_back({ tick, tempo });
                }
                if (metaType == 0x58 && len == 4 && payload[0] > 0 && payload[1] <= 7) {
                    timeSignatures.push_back({ tick, payload[0], payload[1], payload[2], payload[3] });
                }
                p += len;
                if (metaType == 0x2f) break;
            } else if (status == 0xf0 || status == 0xf7) {
                unsigned int len = 0;
                if (!ReadVLQ(bytes, p, end, len) || p + len > end) return false;
                p += len;
                running = 0;
            } else {
                int command = status & 0xf0;
                int channel = status & 0x0f;
                int dataCount = (command == 0xc0 || command == 0xd0) ? 1 : 2;
                if (p + dataCount > end) return false;
                int a = bytes[p++], b = dataCount == 2 ? bytes[p++] : 0;
                if (a & 0x80 || b & 0x80) return false;
                if (command == 0x80) events.push_back({ tick, 0, (int)ti, channel, 0, a, b });
                else if (command == 0x90) events.push_back({ tick, 0, (int)ti, channel, b ? 1 : 0, a, b });
                else if (command == 0xc0) events.push_back({ tick, 0, (int)ti, channel, 2, a, 0 });
                else if (command == 0xb0) events.push_back({ tick, 0, (int)ti, channel, 5, a, b });
                else if (command == 0xe0) events.push_back({ tick, 0, (int)ti, channel, 6, a, b });
            }
        }
        track.endTick = tick;
        if (tick > maxTick) maxTick = tick;
        tracks.push_back(track);
        pos = end;
    }
    if (events.empty()) return false;

    std::sort(tempos.begin(), tempos.end(), [](const TempoEvent& a, const TempoEvent& b) { return a.tick < b.tick; });
    std::sort(timeSignatures.begin(), timeSignatures.end(), [](const TimeSignatureEvent& a, const TimeSignatureEvent& b) { return a.tick < b.tick; });
    for (size_t i = 0; i < tempos.size(); ++i)
        events.push_back({ tempos[i].tick, 0, -1, 0, 3, (int)tempos[i].usecPerQuarter, 0 });
    for (size_t i = 0; i < timeSignatures.size(); ++i)
        events.push_back({ timeSignatures[i].tick, 0, -1, 0, 4, timeSignatures[i].numerator, timeSignatures[i].denominatorPower });
    std::sort(events.begin(), events.end(), [](const MidiEvent& a, const MidiEvent& b) {
        if (a.tick != b.tick) return a.tick < b.tick;
        if (a.track != b.track) return a.track < b.track;
        return a.type < b.type;
    });

    unsigned int tempo = 500000;
    unsigned long long lastTick = 0, elapsed = 0;
    size_t tempoIndex = 0;
    while (tempoIndex < tempos.size() && tempos[tempoIndex].tick == 0) {
        tempo = tempos[tempoIndex].usecPerQuarter;
        ++tempoIndex;
    }
    for (size_t i = 0; i < events.size(); ++i) {
        while (tempoIndex < tempos.size() && tempos[tempoIndex].tick <= events[i].tick) {
            unsigned long long dt = tempos[tempoIndex].tick - lastTick;
            elapsed += (dt * (unsigned long long)tempo) / division;
            lastTick = tempos[tempoIndex].tick;
            tempo = tempos[tempoIndex].usecPerQuarter;
            ++tempoIndex;
        }
        unsigned long long dt = events[i].tick - lastTick;
        elapsed += (dt * (unsigned long long)tempo) / division;
        lastTick = events[i].tick;
        events[i].usec = elapsed;
    }
    while (tempoIndex < tempos.size()) {
        unsigned long long dt = tempos[tempoIndex].tick - lastTick;
        elapsed += (dt * (unsigned long long)tempo) / division;
        lastTick = tempos[tempoIndex].tick;
        tempo = tempos[tempoIndex].usecPerQuarter;
        ++tempoIndex;
    }
    unsigned long long tail = maxTick > lastTick ? maxTick - lastTick : 0;
    elapsed += (tail * (unsigned long long)tempo) / division;

    // Convert text-event ticks to playback time using the same tempo map as MIDI events.
    for(size_t mi=0;mi<midiText.size();++mi) {
        unsigned int textTempo=500000;
        unsigned long long textLastTick=0,textElapsed=0;
        for(size_t ti=0;ti<tempos.size();++ti) {
            if(tempos[ti].tick>midiText[mi].tick)break;
            unsigned long long dt=tempos[ti].tick-textLastTick;
            textElapsed+=(dt*(unsigned long long)textTempo)/division;
            textLastTick=tempos[ti].tick;
            textTempo=tempos[ti].usecPerQuarter;
        }
        unsigned long long dt=midiText[mi].tick-textLastTick;
        textElapsed+=(dt*(unsigned long long)textTempo)/division;
        midiText[mi].usec=textElapsed;
    }
    std::sort(midiText.begin(),midiText.end(),[](const MidiTextInfo& a,const MidiTextInfo& b){
        if(a.usec!=b.usec)return a.usec<b.usec;
        return a.tick<b.tick;
    });
    // Hide the conventional empty first track (often named "Track 01").
    // Keep all real track indices aligned with their MIDI events.
    if(!tracks.empty()) {
        bool firstTrackHasMusicalEvents=false;
        for(size_t i=0;i<events.size();++i) {
            if(events[i].track==0) { firstTrackHasMusicalEvents=true; break; }
        }
        if(!firstTrackHasMusicalEvents) {
            tracks.erase(tracks.begin());
            for(size_t i=0;i<events.size();++i) if(events[i].track>0) --events[i].track;
        }
    }
    g_events.swap(events);
    g_tracks.swap(tracks);
    g_trackActive.assign(g_tracks.size(),std::vector<unsigned char>(MIDI_NOTES,0));g_trackSustainHeld.assign(g_tracks.size(),std::vector<unsigned char>(MIDI_NOTES,0));
    g_harpePedals.assign(g_tracks.size(),std::vector<int>(7,0));
    g_harpeNoteMap.assign(g_tracks.size(),std::vector<std::vector<std::vector<int>>>(MIDI_CHANNELS,std::vector<std::vector<int>>(MIDI_NOTES)));
    g_trackNoteChannel.assign(g_tracks.size(),std::vector<int>(MIDI_NOTES,-1));
    g_trackNoteDisplayUntil.assign(g_tracks.size(),std::vector<unsigned long long>(MIDI_NOTES,0));
    g_trackNoteDisplayVelocity.assign(g_tracks.size(),std::vector<int>(MIDI_NOTES,0));
    g_trackPercussionActive.assign(g_tracks.size(),std::vector<unsigned char>(MIDI_NOTES,0));
    g_trackVelocity.assign(g_tracks.size(),std::vector<int>(MIDI_NOTES,0));
    g_trackPercussionVelocity.assign(g_tracks.size(),std::vector<int>(MIDI_NOTES,0));
    g_trackExpression.assign(g_tracks.size(),127);
    g_trackExpressionSeen.assign(g_tracks.size(),0);
    g_trackLeftDisplay.assign(g_tracks.size(),g_leftDisplayCC==10?64:127);
    g_trackLeftDisplaySeen.assign(g_tracks.size(),0);
    g_trackPan.assign(g_tracks.size(),64);
    g_trackCC85.assign(g_tracks.size(),0);g_trackCC85Seen.assign(g_tracks.size(),0);
    g_midiText.swap(midiText);
    g_infoScroll=0;
    memset(g_initialProgram, 0, sizeof(g_initialProgram));
    memset(g_channelUsed, 0, sizeof(g_channelUsed));
    bool initialProgramFound[MIDI_CHANNELS] = {};
    for (size_t i = 0; i < g_events.size(); ++i) {
        const MidiEvent& e = g_events[i];
        // Channel usage comes from channel messages, not the number of MIDI tracks.
        if (e.track >= 0 && e.channel >= 0 && e.channel < MIDI_CHANNELS &&
            (e.type == 0 || e.type == 1 || e.type == 2 || e.type == 5 || e.type == 6))
            g_channelUsed[e.channel] = true;
        // Events are sorted chronologically; retain the first Program Change as initial patch.
        if (e.type == 2 && e.channel >= 0 && e.channel < MIDI_CHANNELS && !initialProgramFound[e.channel]) {
            g_initialProgram[e.channel] = e.a;
            initialProgramFound[e.channel] = true;
        }
    }
    g_division = division;
    g_initialTempo = 500000;
    g_initialTimeNumerator = 4;
    g_initialTimeDenominatorPower = 2;
    for (size_t i = 0; i < g_events.size(); ++i) {
        const MidiEvent& e = g_events[i];
        if (e.tick != 0) break;
        if (e.type == 3) g_initialTempo = (unsigned int)e.a;
        else if (e.type == 4) { g_initialTimeNumerator = (unsigned char)e.a; g_initialTimeDenominatorPower = (unsigned char)e.b; }
    }
    g_maxTick = maxTick;
    g_totalUsec = elapsed;
    g_loaded = true;
    g_playing = false;
    ClearPlayback();
    return true;
}
static int ActiveNotePixelW();
static int NotePixelX(int note, int clientWidth) {
    const int timelineX = 225;
    return timelineX + (note - g_firstVisibleNote) * ActiveNotePixelW();
}
static int DisplayRowCount(){return(g_trackMode&&g_loaded&&!g_tracks.empty())?(int)g_tracks.size():MIDI_CHANNELS;}
static int DisplayRowStep(){return g_fullscreen?(g_fullScreenLineThickness+g_fullScreenInterlinesH):(g_lineThickness+g_interlinesH);}
static int ActiveLineThickness(){return g_fullscreen?g_fullScreenLineThickness:g_lineThickness;}
static int ActiveSharpPixelShift(){return g_fullscreen?g_fullScreenSharpPixelShift:g_sharpPixelShift;}
static int ActiveNotePixelW(){return g_fullscreen?g_fullScreenNotePixelW:g_notePixelW;}
static int ActiveNotePixelH(){return g_fullscreen?g_fullScreenNotePixelH:g_notePixelH;}
static bool IsOndeMartenotTrack(int row){
 if(row<0||(size_t)row>=g_tracks.size())return false;
 std::string normalized=g_tracks[row].name;
 for(size_t i=0;i<normalized.size();++i){
     unsigned char ch=(unsigned char)normalized[i];
     if(ch>='a'&&ch<='z')normalized[i]=(char)(ch-'a'+'A');
     else if(ch==0xE9||ch==0xC9)normalized[i]='E';
 }
 for(size_t k=0;k<g_ondeTrackKeywords.size();++k)
     if(!g_ondeTrackKeywords[k].empty()&&normalized.find(g_ondeTrackKeywords[k])!=std::string::npos)return true;
 return false;
}
static bool IsHarpeTrack(int row){
 if(row<0||(size_t)row>=g_tracks.size())return false;
 std::string name=g_tracks[row].name;
 for(size_t i=0;i<name.size();++i){unsigned char ch=(unsigned char)name[i];if(ch>='a'&&ch<='z')name[i]=(char)(ch-'a'+'A');}
 for(size_t k=0;k<g_harpeTrackKeywords.size();++k)if(!g_harpeTrackKeywords[k].empty()&&name.find(g_harpeTrackKeywords[k])!=std::string::npos)return true;
 return false;
}
static bool HarpePedalCommand(int note,int& pedal,int& value){
 static const int commands[7][3]={{30,32,34},{42,44,46},{54,56,58},{66,68,70},{78,80,82},{90,92,94},{102,104,106}};
 for(int p=0;p<7;++p)for(int v=0;v<3;++v)if(note==commands[p][v]){pedal=p;value=v-1;return true;}
 return false;
}
static int HarpeTransposeNote(int track,int note){
 if(track<0||(size_t)track>=g_harpePedals.size()||!IsHarpeTrack(track))return note;
 static const int pedalForPitchClass[12]={1,-1,0,-1,3,4,-1,5,-1,6,-1,2};
 int pedal=pedalForPitchClass[note%12];
 return pedal<0?note:note+g_harpePedals[track][pedal];
}
static int DisplayRowY(int row){int count=DisplayRowCount();int originY=g_fullscreen?g_fullScreenDisplayRowY:g_displayRowY;return originY+((g_trackMode&&g_loaded)?row:(count-1-row))*DisplayRowStep();}
static int DisplayLineTop(int row){return DisplayRowY(row)+2-(ActiveLineThickness()/2);}
static int DisplayRowLabelY(int row){int direction=-1;return DisplayRowY(row)+direction*(DisplayRowStep()/2);}
static bool IsPercussionNoteRow(int row,int note){if(!g_trackMode)return row==9;return row>=0&&(size_t)row<g_trackNoteChannel.size()&&(size_t)note<g_trackNoteChannel[row].size()&&g_trackNoteChannel[row][note]==9;}
static RECT NoteRect(int row,int note,int clientWidth){
 if(note<g_firstVisibleNote||note>g_lastVisibleNote)return RECT{-100,-100,-96,-94};
 bool percu=IsPercussionNoteRow(row,note);int w=percu?(g_fullscreen?g_fullScreenPercuPixelW:g_percuPixelW):ActiveNotePixelW();int h=percu?(g_fullscreen?g_fullScreenPercuPixelH:g_percuPixelH):ActiveNotePixelH();
 int shift=percu?(g_fullscreen?g_fullScreenPercuSharpPixelShift:g_percuSharpPixelShift):ActiveSharpPixelShift();
 int x=NotePixelX(note,clientWidth),y=DisplayLineTop(row)-h;
 int pitchClass=note%12;if(pitchClass==1||pitchClass==3||pitchClass==6||pitchClass==8||pitchClass==10)y-=shift;
 if(g_trackMode&&IsOndeMartenotTrack(row)){int d=g_fullscreen?g_fullScreenOndePixelDiameter:g_ondePixelDiameter;int d1=g_fullscreen?g_fullScreenOndeNoteCC11D1:g_ondeNoteCC11D1,d2=g_fullscreen?g_fullScreenOndeNoteCC11D2:g_ondeNoteCC11D2;if(d1!=0||d2!=0){if((size_t)row<g_trackExpressionSeen.size()&&g_trackExpressionSeen[row])d=d1+((d2-d1)*g_trackExpression[row]+63)/127;}if(d<1)return RECT{-100,-100,-96,-94};int shift=g_fullscreen?g_fullScreenOndePixelShift:g_ondePixelShift;int cx=x+w/2;int y=DisplayRowY(row)-d-shift;return RECT{cx-d/2,y,cx-d/2+d,y+d};}
 int h1=g_fullscreen?g_fullScreenNoteCC11H1:g_noteCC11H1,h2=g_fullscreen?g_fullScreenNoteCC11H2:g_noteCC11H2;
 if(g_trackMode&&(h1!=0||h2!=0)&&(size_t)row<g_trackExpressionSeen.size()&&g_trackExpressionSeen[row]){h=h1+((h2-h1)*g_trackExpression[row]+63)/127;if(h<1)return RECT{-100,-100,-96,-94};y=DisplayLineTop(row)-h;}
 RECT r={x,y,x+w,y+h};return r;
}
static int ProgressWidth(int clientWidth) {
    if (!g_totalUsec || clientWidth <= 0) return 0;
    unsigned long long width=(g_elapsedUsec*(unsigned long long)clientWidth)/g_totalUsec;
    if(width>(unsigned long long)clientWidth)width=clientWidth;
    return (int)width;
}
static void InvalidateInfoBlock(HWND hwnd) {
    RECT client; GetClientRect(hwnd,&client);
    int barY=client.bottom-g_footerHeight;
    int infoStep=g_musicdataFontSize+2;
    int infoTop=barY-8-5*infoStep;
    RECT info={20,infoTop,client.right-20,barY-4};
    if(info.bottom<info.top)info.bottom=info.top;
    InvalidateRect(hwnd,&info,FALSE);
}
static void InvalidateDynamic(HWND hwnd) {
    if(g_miniMode){InvalidateRect(hwnd,NULL,FALSE);return;}
    RECT r;
    GetClientRect(hwnd, &r);
    RECT notes={20,32,r.right-20,34+DisplayRowCount()*DisplayRowStep()+20};InvalidateRect(hwnd,&notes,FALSE);
    RECT presets={24,32,222,34+DisplayRowCount()*DisplayRowStep()+20};
    InvalidateRect(hwnd, &presets, FALSE);
    InvalidateInfoBlock(hwnd);
    RECT progress = { 0, r.bottom - g_footerHeight, r.right, r.bottom - 40 };
    InvalidateRect(hwnd, &progress, FALSE);
}
static int CurrentMarkerIndexAtUsec(unsigned long long usec) {
    int current=-1;
    for(size_t i=0;i<g_midiText.size();++i) {
        if(g_midiText[i].label=="Marker" && g_midiText[i].usec<=usec)current=(int)i;
    }
    return current;
}
static void AdvancePlayback(HWND hwnd) {
    if (!g_playing) return;
    RECT client; GetClientRect(hwnd, &client);
    int oldProgressWidth = ProgressWidth(client.right);
    bool wasFinished = g_finished;
    int oldMarkerIndex=CurrentMarkerIndexAtUsec(g_elapsedUsec);
    unsigned long long now = GetTickCount64();
    if (g_lastMs) g_elapsedUsec += (now - g_lastMs) * 1000;
    g_lastMs = now;
    if (g_elapsedUsec > g_totalUsec) g_elapsedUsec = g_totalUsec;
    if(CurrentMarkerIndexAtUsec(g_elapsedUsec)!=oldMarkerIndex)InvalidateInfoBlock(hwnd);
    static ULONGLONG lastMeasureRefreshMs=0;
    if(now-lastMeasureRefreshMs>=50) {
        InvalidateInfoBlock(hwnd);
        lastMeasureRefreshMs=now;
    }
    bool dynamicChanged = false;
    unsigned long long displayedSecond = g_elapsedUsec / 1000000ULL;
    if (displayedSecond != g_lastDisplayedSecond) {
        RECT progressText = g_miniMode
            ? RECT{0,0,client.right,g_progressHeight}
            : RECT{0,client.bottom-g_footerHeight,client.right,client.bottom-g_footerHeight+g_progressHeight};
        InvalidateRect(hwnd, &progressText, FALSE);
        g_lastDisplayedSecond = displayedSecond;
    }
    while (g_eventIndex < g_events.size() && g_events[g_eventIndex].usec <= g_elapsedUsec) {
        const MidiEvent& e = g_events[g_eventIndex++];
        if (e.type == 3) {
            g_currentTempo = (unsigned int)e.a;
            InvalidateInfoBlock(hwnd);
        } else if (e.type == 4) {
            g_currentTimeNumerator = (unsigned char)e.a;
            g_currentTimeDenominatorPower = (unsigned char)e.b;
            InvalidateInfoBlock(hwnd);
        } else if (e.type == 2) {
            SendMidiShort((unsigned char)(0xC0 | e.channel), (unsigned char)e.a, 0);
            if (g_program[e.channel] != e.a) {
                g_program[e.channel] = e.a;
                RECT pr = { 68, 34 + (MIDI_CHANNELS - 1 - e.channel) * 18 - 6, 222, 34 + (MIDI_CHANNELS - 1 - e.channel) * 18 + 12 };
                InvalidateRect(hwnd, &pr, FALSE);
            }
        } else if (e.type == 5) {
            SendMidiShort((unsigned char)(0xB0 | e.channel), (unsigned char)e.a, (unsigned char)e.b);
            if(e.a==64){bool on=e.b>=65;if(g_sustain[e.channel]&&!on){g_sustain[e.channel]=0;for(int n=0;n<MIDI_NOTES;++n)if(g_sustainHeld[e.channel][n]){g_sustainHeld[e.channel][n]=0;g_noteDisplayUntil[e.channel][n]=0;if(g_miniMode){int mt=MiniScreenTop();int my=mt+1+(MIDI_CHANNELS-1-e.channel)*2;int mx=MINI_SCREEN_X+1+n;RECT mr={mx,my,mx+1,my+1};InvalidateRect(hwnd,&mr,FALSE);}else if(!g_trackMode){RECT nr=NoteRect(e.channel,n,client.right);InvalidateRect(hwnd,&nr,FALSE);}}for(size_t tr=0;tr<g_trackSustainHeld.size();++tr)for(int n=0;n<MIDI_NOTES;++n)if(g_trackSustainHeld[tr][n]&&g_trackNoteChannel[tr][n]==e.channel){g_trackSustainHeld[tr][n]=0;g_trackNoteDisplayUntil[tr][n]=0;g_trackNoteChannel[tr][n]=-1;if(!g_miniMode&&g_trackMode){RECT nr=NoteRect((int)tr,n,client.right);InvalidateRect(hwnd,&nr,FALSE);}}}else if(!g_sustain[e.channel]&&on)g_sustain[e.channel]=1;}
            if(e.track>=0&&(size_t)e.track<g_trackExpression.size()&&e.a==11){g_trackExpression[e.track]=e.b;g_trackExpressionSeen[e.track]=1;RECT er={220,30,client.right,34+DisplayRowCount()*DisplayRowStep()+20};InvalidateRect(hwnd,&er,FALSE);}
             if(e.track>=0&&(size_t)e.track<g_trackLeftDisplay.size()&&e.a==g_leftDisplayCC){g_trackLeftDisplay[e.track]=e.b;g_trackLeftDisplaySeen[e.track]=1;int labelY=DisplayRowLabelY(e.track);RECT dr={20,labelY-8,84,labelY+9};InvalidateRect(hwnd,&dr,FALSE);}
            if(e.track>=0&&(size_t)e.track<g_trackPan.size()&&e.a==10){g_trackPan[e.track]=e.b;int labelY=DisplayRowLabelY(e.track);RECT cr={22,labelY-7,82,labelY+9};InvalidateRect(hwnd,&cr,FALSE);}
            if(e.a==85){g_channelCC85[e.channel]=e.b;g_channelCC85Seen[e.channel]=1;if(e.track>=0&&(size_t)e.track<g_trackCC85.size()){g_trackCC85[e.track]=e.b;g_trackCC85Seen[e.track]=1;}RECT rr={220,30,client.right-20,34+DisplayRowCount()*DisplayRowStep()+20};InvalidateRect(hwnd,&rr,FALSE);}
        } else if (e.type == 6) {
            SendMidiShort((unsigned char)(0xE0 | e.channel), (unsigned char)e.a, (unsigned char)e.b);
            int bend=((e.b&0x7f)<<7)|(e.a&0x7f);
            g_pitchBend[e.channel]=bend-8192;
            if(g_pitchBendDisplay||g_trackMode){RECT br={220,30,client.right-20,34+DisplayRowCount()*DisplayRowStep()+20};InvalidateRect(hwnd,&br,FALSE);}
        } else {
            bool harpTrack=e.track>=0&&(size_t)e.track<g_tracks.size()&&IsHarpeTrack(e.track);
            if(harpTrack){int pedal=0,value=0;if(HarpePedalCommand(e.a,pedal,value)){if(e.type==1){if(g_harpePedals[e.track][pedal]!=value){g_harpePedals[e.track][pedal]=value;if(!g_miniMode&&g_trackMode){DestroyBackBuffer();int rowY=DisplayRowY(e.track);int half=ActiveLineThickness()/2+3;RECT hr={0,rowY-half,client.right,rowY+half+1};InvalidateRect(hwnd,&hr,FALSE);int pedalY=DisplayRowLabelY(e.track);RECT pedalMini={20,pedalY-7,86,pedalY+8};InvalidateRect(hwnd,&pedalMini,FALSE);}}}continue;}}
            int outputNote=e.a;
            if(harpTrack&&e.type==1){outputNote=HarpeTransposeNote(e.track,e.a);if(outputNote<0)outputNote=0;if(outputNote>127)outputNote=127;}
            else if(harpTrack&&e.type==0&&!g_harpeNoteMap[e.track][e.channel][e.a].empty()){outputNote=g_harpeNoteMap[e.track][e.channel][e.a].back();g_harpeNoteMap[e.track][e.channel][e.a].pop_back();}
            RECT oldRect=g_trackMode?NoteRect(e.track,outputNote,client.right):NoteRect(e.channel,outputNote,client.right);
            if(e.type==1){
                if(harpTrack)g_harpeNoteMap[e.track][e.channel][e.a].push_back(outputNote);
                SendMidiShort((unsigned char)(0x90|e.channel),(unsigned char)outputNote,(unsigned char)e.b);
                g_active[e.channel][outputNote]=1;g_sustainHeld[e.channel][outputNote]=0;g_velocity[e.channel][outputNote]=e.b;g_noteDisplayUntil[e.channel][outputNote]=e.usec+(unsigned long long)g_minimumNoteDisplayTimeMs*1000ULL;g_noteDisplayVelocity[e.channel][outputNote]=e.b;
                if(e.track>=0&&(size_t)e.track<g_trackActive.size()){g_trackNoteChannel[e.track][outputNote]=e.channel;g_trackSustainHeld[e.track][outputNote]=0;g_trackNoteDisplayUntil[e.track][outputNote]=e.usec+(unsigned long long)g_minimumNoteDisplayTimeMs*1000ULL;g_trackNoteDisplayVelocity[e.track][outputNote]=e.b;if(e.channel==9){g_trackPercussionActive[e.track][outputNote]=1;g_trackPercussionVelocity[e.track][outputNote]=e.b;}else{g_trackActive[e.track][outputNote]=1;g_trackVelocity[e.track][outputNote]=e.b;}}
            }else{
                SendMidiShort((unsigned char)(0x80|e.channel),(unsigned char)outputNote,(unsigned char)e.b);
                g_active[e.channel][outputNote]=0;g_velocity[e.channel][outputNote]=0;if(g_sustain[e.channel])g_sustainHeld[e.channel][outputNote]=1;
                if(e.track>=0&&(size_t)e.track<g_trackActive.size()){g_trackSustainHeld[e.track][outputNote]=g_sustain[e.channel]?1:0;g_trackActive[e.track][outputNote]=0;g_trackPercussionActive[e.track][outputNote]=0;g_trackVelocity[e.track][outputNote]=0;g_trackPercussionVelocity[e.track][outputNote]=0;}
            }
            RECT newRect=g_trackMode?NoteRect(e.track,outputNote,client.right):NoteRect(e.channel,outputNote,client.right);
            if(g_miniMode){int miniTop=MiniScreenTop();int miniY=miniTop+1+(MIDI_CHANNELS-1-e.channel)*2;int miniX=MINI_SCREEN_X+1+outputNote;RECT mr={miniX,miniY,miniX+1,miniY+1};InvalidateRect(hwnd,&mr,FALSE);}
            else{InvalidateRect(hwnd,&oldRect,FALSE);InvalidateRect(hwnd,&newRect,FALSE);}
            dynamicChanged=true;
        }
    }
    for(int ch=0;ch<MIDI_CHANNELS;++ch)for(int n=0;n<MIDI_NOTES;++n)if(!g_active[ch][n]&&!g_sustainHeld[ch][n]&&g_noteDisplayUntil[ch][n]&&g_noteDisplayUntil[ch][n]<=g_elapsedUsec){
        g_noteDisplayUntil[ch][n]=0;
        if(g_miniMode){int miniTop=MiniScreenTop();int miniY=miniTop+1+(MIDI_CHANNELS-1-ch)*2;int miniX=MINI_SCREEN_X+1+n;RECT miniPixel={miniX,miniY,miniX+1,miniY+1};InvalidateRect(hwnd,&miniPixel,FALSE);}
        else if(!g_trackMode){RECT noteRect=NoteRect(ch,n,client.right);InvalidateRect(hwnd,&noteRect,FALSE);}
    }
    for(size_t tr=0;tr<g_trackNoteDisplayUntil.size();++tr)for(int n=0;n<MIDI_NOTES;++n)if(!g_trackActive[tr][n]&&!g_trackPercussionActive[tr][n]&&!g_trackSustainHeld[tr][n]&&g_trackNoteDisplayUntil[tr][n]&&g_trackNoteDisplayUntil[tr][n]<=g_elapsedUsec){
        g_trackNoteDisplayUntil[tr][n]=0;g_trackNoteChannel[tr][n]=-1;
        if(!g_miniMode&&g_trackMode){RECT noteRect=NoteRect((int)tr,n,client.right);InvalidateRect(hwnd,&noteRect,FALSE);}
    }
    if (g_elapsedUsec >= g_totalUsec) {
        g_playing = false;
        g_finished = true;
        AllNotesOff();
    }
    int newProgressWidth = ProgressWidth(client.right);
    if (newProgressWidth > oldProgressWidth) {
        RECT progressStep = g_miniMode
            ? RECT{oldProgressWidth,0,newProgressWidth,g_progressHeight}
            : RECT{oldProgressWidth,client.bottom-g_footerHeight+4,newProgressWidth,client.bottom-g_footerHeight+g_progressHeight};
        InvalidateRect(hwnd, &progressStep, FALSE);
    }
    if (wasFinished != g_finished) {
        RECT status = g_miniMode
            ? RECT{client.right-120,0,client.right,g_progressHeight}
            : RECT{client.right-120,client.bottom-g_footerHeight,client.right,client.bottom-g_footerHeight+g_progressHeight};
        InvalidateRect(hwnd, &status, FALSE);
    }
    (void)dynamicChanged;
}
static void PausePlayback() { if(g_playing){g_playing=false;g_lastMs=0;AllNotesOff();} }
static void StartPlayback() {
    if (!g_loaded) return;
    if (g_finished || g_elapsedUsec >= g_totalUsec) ClearPlayback();
    g_playing = true;
    ResumeActiveNotes();
    g_lastMs = GetTickCount64();}
static void SeekPlaybackToUsec(HWND hwnd, unsigned long long target) {
    if (!g_loaded || g_totalUsec == 0) return;
    if(target>g_totalUsec)target=g_totalUsec;
    bool resume = g_playing;
    AllNotesOff();
    ClearPlayback();
    while (g_eventIndex < g_events.size() && g_events[g_eventIndex].usec <= target) {
        const MidiEvent& e = g_events[g_eventIndex++];
        if(e.type==1){
            bool harpTrack=e.track>=0&&(size_t)e.track<g_tracks.size()&&IsHarpeTrack(e.track);int pedal=0,value=0;
            if(harpTrack&&HarpePedalCommand(e.a,pedal,value)){g_harpePedals[e.track][pedal]=value;continue;}
            int outNote=harpTrack?HarpeTransposeNote(e.track,e.a):e.a;if(harpTrack)g_harpeNoteMap[e.track][e.channel][e.a].push_back(outNote);
            g_active[e.channel][outNote]=1;g_sustainHeld[e.channel][outNote]=0;g_velocity[e.channel][outNote]=e.b;g_noteDisplayUntil[e.channel][outNote]=e.usec+(unsigned long long)g_minimumNoteDisplayTimeMs*1000ULL;g_noteDisplayVelocity[e.channel][outNote]=e.b;
            if(e.track>=0&&(size_t)e.track<g_trackActive.size()){g_trackNoteChannel[e.track][outNote]=e.channel;g_trackSustainHeld[e.track][outNote]=0;g_trackNoteDisplayUntil[e.track][outNote]=e.usec+(unsigned long long)g_minimumNoteDisplayTimeMs*1000ULL;g_trackNoteDisplayVelocity[e.track][outNote]=e.b;if(e.channel==9){g_trackPercussionActive[e.track][outNote]=1;g_trackPercussionVelocity[e.track][outNote]=e.b;}else{g_trackActive[e.track][outNote]=1;g_trackVelocity[e.track][outNote]=e.b;}}
        }else if(e.type==0){
            int outNote=e.a;bool harpTrack=e.track>=0&&(size_t)e.track<g_tracks.size()&&IsHarpeTrack(e.track);int commandPedal=0,commandValue=0;if(harpTrack&&HarpePedalCommand(e.a,commandPedal,commandValue))continue;if(harpTrack&&!g_harpeNoteMap[e.track][e.channel][e.a].empty()){outNote=g_harpeNoteMap[e.track][e.channel][e.a].back();g_harpeNoteMap[e.track][e.channel][e.a].pop_back();}
            g_active[e.channel][outNote]=0;g_velocity[e.channel][outNote]=0;if(g_sustain[e.channel])g_sustainHeld[e.channel][outNote]=1;
            if(e.track>=0&&(size_t)e.track<g_trackActive.size()){g_trackSustainHeld[e.track][outNote]=g_sustain[e.channel]?1:0;g_trackActive[e.track][outNote]=0;g_trackPercussionActive[e.track][outNote]=0;g_trackVelocity[e.track][outNote]=0;g_trackPercussionVelocity[e.track][outNote]=0;if(target>=g_trackNoteDisplayUntil[e.track][outNote])g_trackNoteChannel[e.track][outNote]=-1;}
        }
        else if (e.type == 2) g_program[e.channel] = e.a;
        else if (e.type == 5) { SendMidiShort((unsigned char)(0xB0 | e.channel), (unsigned char)e.a, (unsigned char)e.b); if(e.a==64){bool on=e.b>=65;if(!on){g_sustain[e.channel]=0;for(int n=0;n<MIDI_NOTES;++n)g_sustainHeld[e.channel][n]=0;for(size_t tr=0;tr<g_trackSustainHeld.size();++tr)for(int n=0;n<MIDI_NOTES;++n)if(g_trackNoteChannel[tr][n]==e.channel){g_trackSustainHeld[tr][n]=0;if(target>=g_trackNoteDisplayUntil[tr][n])g_trackNoteChannel[tr][n]=-1;}}else g_sustain[e.channel]=1;} if(e.track>=0&&(size_t)e.track<g_trackExpression.size()&&e.a==11){g_trackExpression[e.track]=e.b;g_trackExpressionSeen[e.track]=1;} if(e.track>=0&&(size_t)e.track<g_trackLeftDisplay.size()&&e.a==g_leftDisplayCC){g_trackLeftDisplay[e.track]=e.b;g_trackLeftDisplaySeen[e.track]=1;} if(e.track>=0&&(size_t)e.track<g_trackPan.size()&&e.a==10)g_trackPan[e.track]=e.b; if(e.a==85){g_channelCC85[e.channel]=e.b;g_channelCC85Seen[e.channel]=1;if(e.track>=0&&(size_t)e.track<g_trackCC85.size()){g_trackCC85[e.track]=e.b;g_trackCC85Seen[e.track]=1;}} }
        else if (e.type == 6) { SendMidiShort((unsigned char)(0xE0 | e.channel), (unsigned char)e.a, (unsigned char)e.b); int bend=((e.b&0x7f)<<7)|(e.a&0x7f); g_pitchBend[e.channel]=bend-8192; }
        else if (e.type == 3) g_currentTempo = (unsigned int)e.a;
        else if (e.type == 4) { g_currentTimeNumerator = (unsigned char)e.a; g_currentTimeDenominatorPower = (unsigned char)e.b; }
    }
    for(int ch=0;ch<MIDI_CHANNELS;++ch)for(int n=0;n<MIDI_NOTES;++n)if(!g_active[ch][n]&&!g_sustainHeld[ch][n]&&g_noteDisplayUntil[ch][n]<=target)g_noteDisplayUntil[ch][n]=0;
    for(size_t tr=0;tr<g_trackNoteDisplayUntil.size();++tr)for(int n=0;n<MIDI_NOTES;++n)if(!g_trackActive[tr][n]&&!g_trackPercussionActive[tr][n]&&!g_trackSustainHeld[tr][n]&&g_trackNoteDisplayUntil[tr][n]<=target){g_trackNoteDisplayUntil[tr][n]=0;g_trackNoteChannel[tr][n]=-1;}
    g_elapsedUsec = target;
    g_finished = (target >= g_totalUsec);
    for (int ch = 0; ch < MIDI_CHANNELS; ++ch)
        SendMidiShort((unsigned char)(0xC0 | ch), (unsigned char)g_program[ch], 0);
    if (resume) ResumeActiveNotes();
    g_playing = resume && !g_finished;
    g_lastMs = g_playing ? GetTickCount64() : 0;
    InvalidateDynamic(hwnd);
}
static void SeekPlayback(HWND hwnd,int x) {
    RECT client; GetClientRect(hwnd,&client);
    const int left=0,right=client.right;
    if(right<=left)return;
    if(x<left)x=left; if(x>right)x=right;
    unsigned long long target=(unsigned long long)((double)(x-left)/(double)(right-left)*(double)g_totalUsec);
    SeekPlaybackToUsec(hwnd,target);
}
static void SeekMarker(HWND hwnd,int direction) {
    if(!g_loaded)return;
    unsigned long long target=g_elapsedUsec;
    if(direction>0) {
        for(size_t i=0;i<g_midiText.size();++i)
            if(g_midiText[i].label=="Marker" && g_midiText[i].usec>g_elapsedUsec) { target=g_midiText[i].usec;break; }
    } else {
        for(size_t i=g_midiText.size();i>0;--i)
            if(g_midiText[i-1].label=="Marker" && g_midiText[i-1].usec<g_elapsedUsec) { target=g_midiText[i-1].usec;break; }
    }
    if(target!=g_elapsedUsec)SeekPlaybackToUsec(hwnd,target);
}
static void SeekRelative(HWND hwnd,int direction) {
    if(!g_loaded||!g_totalUsec)return;
    unsigned long long delta=(unsigned long long)g_seekSeconds*1000000ULL;
    unsigned long long target=g_elapsedUsec;
    if(direction<0)target=target>delta?target-delta:0;
    else target=(g_totalUsec-target>delta)?target+delta:g_totalUsec;
    SeekPlaybackToUsec(hwnd,target);
}
static void AdjustMidiVolume(int direction) {
    if(!g_midiOut)return;
    DWORD volume=0;
    if(midiOutGetVolume(g_midiOut,&volume)!=MMSYSERR_NOERROR)return;
    const DWORD step=65535UL*5UL/100UL;
    DWORD left=volume&0xffff,right=(volume>>16)&0xffff;
    if(direction>0) {
        left=left+step>65535?65535:left+step;
        right=right+step>65535?65535:right+step;
    } else {
        left=left>step?left-step:0;
        right=right>step?right-step:0;
    }
    midiOutSetVolume(g_midiOut,(right<<16)|left);
}
static void StopPlayback() {
    g_playing = false;
    AllNotesOff();
    ClearPlayback();
}
static void OpenMidiPath(HWND hwnd,const TCHAR* path,bool showError) {
    if(!path||!path[0])return;
    AllNotesOff(); g_playing=false;
    if(LoadMidiFile(path)) {
        lstrcpyn(g_fileName,path,MAX_PATH);
        TCHAR* base1=_tcsrchr(g_fileName,_T('\\'));
        TCHAR* base2=_tcsrchr(g_fileName,_T('/'));
        TCHAR* base=base1;
        if(base2&&(!base||base2>base))base=base2;
        if(base)lstrcpyn(g_fileName,base+1,MAX_PATH);
        if(!g_trackMode)AdjustWindowForDisplay(hwnd);DestroyBackBuffer();InvalidateRect(hwnd,NULL,FALSE);InvalidateDynamic(hwnd);
        if(g_infoWnd)InvalidateRect(g_infoWnd,NULL,FALSE);
        StartPlayback();
    } else if(showError) {
        MessageBox(hwnd,_T("Fichier MIDI non reconnu ou format non pris en charge."),_T("MIDI PIXEL"),MB_ICONWARNING|MB_OK);
    }
}
static void LoadDialog(HWND hwnd) {
    TCHAR path[MAX_PATH] = {};
    OPENFILENAME ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFilter = _T("Fichiers MIDI (*.mid;*.midi)\0*.mid;*.midi\0Tous les fichiers (*.*)\0*.*\0");
    ofn.lpstrFile = path;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY;
    ofn.lpstrTitle = _T("Charger un fichier MIDI");
    if(GetOpenFileName(&ofn))OpenMidiPath(hwnd,path,true);
}
static void FillRectColor(HDC dc, RECT r, COLORREF color) {
    HBRUSH b = CreateSolidBrush(color); FillRect(dc, &r, b); DeleteObject(b);
}
static void FillEllipseColor(HDC dc,RECT r,COLORREF color){
    HBRUSH brush=CreateSolidBrush(color);HBRUSH oldBrush=(HBRUSH)SelectObject(dc,brush);
    HPEN oldPen=(HPEN)SelectObject(dc,GetStockObject(NULL_PEN));
    Ellipse(dc,r.left,r.top,r.right,r.bottom);
    SelectObject(dc,oldPen);SelectObject(dc,oldBrush);DeleteObject(brush);
}
// CC85 is authoritative when present (including zero); otherwise use the instrument-specific MPE default.
static int EffectivePitchbendMPE(int channel,int track,bool onde){
    if(g_trackMode&&track>=0&&(size_t)track<g_trackCC85Seen.size()&&g_trackCC85Seen[track])return g_trackCC85[track];
    if(!g_trackMode&&channel>=0&&channel<MIDI_CHANNELS&&g_channelCC85Seen[channel])return g_channelCC85[channel];
    return onde?g_ondePitchbendMPE:g_pitchbendMPE;
}
static int PitchbendShiftPixels(int bend,int semitones){
    long long numerator=(long long)bend*(long long)semitones*(long long)ActiveNotePixelW();
    return (int)(numerator/8192LL);
}
static void DrawOndePitchbend(HDC dc,const RECT& baseRect,int bend,int semitones,int lineH,COLORREF color,RECT& movedRect){
    int shift=PitchbendShiftPixels(bend,semitones);
    movedRect=baseRect;movedRect.left+=shift;movedRect.right+=shift;
    int y=baseRect.top+(baseRect.bottom-baseRect.top)/2;
    int x0=baseRect.left+(baseRect.right-baseRect.left)/2;
    int x1=x0+shift;
    if(lineH>0&&x0!=x1){HPEN pen=CreatePen(PS_SOLID,lineH,color);HPEN old=(HPEN)SelectObject(dc,pen);MoveToEx(dc,x0,y,NULL);LineTo(dc,x1,y);SelectObject(dc,old);DeleteObject(pen);}
}
static void Txt(HDC dc, int x, int y, LPCTSTR s, COLORREF color, int size = 13, int weight = FW_NORMAL) {
    SetBkMode(dc, TRANSPARENT); SetTextColor(dc, color);
    HFONT f = CreateFont(size, 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, _T("Segoe UI"));
    HFONT old = (HFONT)SelectObject(dc, f); TextOut(dc, x, y, s, lstrlen(s)); SelectObject(dc, old); DeleteObject(f);
}

// Hit rectangle follows the actual rendered label, with a small independent margin.
static RECT TextHitRect(HWND hwnd,int x,int y,LPCTSTR text,int size,int weight=FW_NORMAL,int padX=6,int padY=4) {
    RECT r={x,y,x+1,y+1};
    HDC dc=GetDC(hwnd);
    if(!dc)return r;
    HFONT f=CreateFont(size,0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,
        DEFAULT_PITCH|FF_DONTCARE,_T("Segoe UI"));
    HFONT old=(HFONT)SelectObject(dc,f);
    SIZE z={};
    GetTextExtentPoint32(dc,text,lstrlen(text),&z);
    SelectObject(dc,old);DeleteObject(f);ReleaseDC(hwnd,dc);
    r.left=x-padX;r.top=y-padY;r.right=x+z.cx+padX;r.bottom=y+z.cy+padY;
    return r;
}
static bool PointInRect(RECT r,int x,int y) {
    return x>=r.left&&x<r.right&&y>=r.top&&y<r.bottom;
}
static SIZE MeasureLabel(HDC dc,LPCTSTR text,int size,int weight=FW_NORMAL) {
    SIZE z={};
    HFONT f=CreateFont(size,0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,
        DEFAULT_PITCH|FF_DONTCARE,_T("Segoe UI"));
    HFONT old=(HFONT)SelectObject(dc,f);
    GetTextExtentPoint32(dc,text,lstrlen(text),&z);
    SelectObject(dc,old);DeleteObject(f);
    return z;
}
static int BottomAlignedTextY(HDC dc,LPCTSTR text,int size,int height,int margin=6,int weight=FW_NORMAL) {
    SIZE z=MeasureLabel(dc,text,size,weight);
    return height-margin-z.cy;
}
static void LoadInfoPositions(HDC dc,int width,int size,int& loadX,int& infoX) {
    SIZE load=MeasureLabel(dc,_T("LOAD"),size,FW_SEMIBOLD);
    SIZE info=MeasureLabel(dc,_T("INFO"),size,FW_SEMIBOLD);
    const int gap=28;
    const int total=load.cx+gap+info.cx;
    loadX=(width-total)/2;
    infoX=loadX+load.cx+gap;
}
static void LoadInfoPositionsForWindow(HWND hwnd,int width,int size,int& loadX,int& infoX) {
    HDC dc=GetDC(hwnd);
    if(!dc){loadX=width/2-70;infoX=width/2+25;return;}
    LoadInfoPositions(dc,width,size,loadX,infoX);
    ReleaseDC(hwnd,dc);
}
static void RightTransportPositions(HDC dc,int width,int size,int& stopX,int& pauseX,int& playX) {
    SIZE stop=MeasureLabel(dc,_T("STOP"),size,FW_SEMIBOLD);
    SIZE pause=MeasureLabel(dc,_T("PAUSE"),size,FW_SEMIBOLD);
    SIZE play=MeasureLabel(dc,_T("PLAY"),size,FW_SEMIBOLD);
    const int gap=18;
    playX=width-55;
    pauseX=playX-gap-pause.cx;
    stopX=pauseX-gap-stop.cx;
}
static void RightTransportPositionsForWindow(HWND hwnd,int width,int size,int& stopX,int& pauseX,int& playX) {
    HDC dc=GetDC(hwnd);
    if(!dc){stopX=width-205;pauseX=width-125;playX=width-55;return;}
    RightTransportPositions(dc,width,size,stopX,pauseX,playX);
    ReleaseDC(hwnd,dc);
}
static void DrawAppSignature(HDC dc,int x,int height) {
    if(g_logoImage) {
        Gdiplus::Graphics graphics(dc);
        graphics.DrawImage(g_logoImage,x,height-6-19,172,19);
    } else {
        LPCTSTR label=_T("MIDI PIXEL");
        Txt(dc,x,BottomAlignedTextY(dc,label,g_footerAppSize,height),label,g_footerAppColor,g_footerAppSize);
    }
}
// Two-level footer signature: version and authors above, logo centered below.
static void FooterGroupPositions(HDC dc,int width,int& appX,int& versionX,int& authorsX) {
    SIZE a=MeasureLabel(dc,_T("MIDI PIXEL"),g_footerAppSize);
    if(g_logoImage){a.cx=172;a.cy=19;}
    SIZE v=MeasureLabel(dc,VERSION,g_footerVersionSize);
    SIZE u=MeasureLabel(dc,_T("cslevine+IA"),g_footerAuthorSize);
    const int gap=24;
    int metaWidth=v.cx+gap+u.cx;
    appX=(width-a.cx)/2;
    versionX=(width-metaWidth)/2;
    authorsX=versionX+v.cx+gap;
}
static int FooterMetaY(HDC dc,int height) {
    SIZE v=MeasureLabel(dc,VERSION,g_footerVersionSize);
    SIZE u=MeasureLabel(dc,_T("cslevine+IA"),g_footerAuthorSize);
    int metaHeight=(v.cy>u.cy)?v.cy:u.cy;
    const int logoTop=height-6-19;
    const int gap=6;
    return logoTop-gap-metaHeight;
}
static RECT FooterLabelHitRect(HWND hwnd,int width,int height,int which) {
    HDC dc=GetDC(hwnd);
    if(!dc){RECT empty={0,0,0,0};return empty;}
    int appX,versionX,authorsX;
    FooterGroupPositions(dc,width,appX,versionX,authorsX);
    LPCTSTR label=which==0?_T("MIDI PIXEL"):(which==1?VERSION:_T("cslevine+IA"));
    int size=which==0?g_footerAppSize:(which==1?g_footerVersionSize:g_footerAuthorSize);
    int x=which==0?appX:(which==1?versionX:authorsX);
    int y=(which==0&&g_logoImage)?height-6-19:(which==0?BottomAlignedTextY(dc,label,size,height):FooterMetaY(dc,height));
    ReleaseDC(hwnd,dc);
    if(which==0&&g_logoImage){RECT r={x-6,y-4,x+172+6,y+19+4};return r;}
    return TextHitRect(hwnd,x,y,label,size);
}
static RECT ModeLabelHitRect(HWND hwnd,int height) {
    LPCTSTR label=g_trackMode?_T("TRACK MODE"):_T("CANAL MODE");
    HDC dc=GetDC(hwnd);
    if(!dc){RECT empty={0,0,0,0};return empty;}
    int y=BottomAlignedTextY(dc,label,g_modeFontSize,height);
    ReleaseDC(hwnd,dc);
    return TextHitRect(hwnd,40,y,label,g_modeFontSize);
}

static void TxtCenteredMono(HDC dc,RECT r,LPCTSTR text,COLORREF color,int size,int weight=FW_NORMAL) {
    SetBkMode(dc,TRANSPARENT);
    SetTextColor(dc,color);
    HFONT f=CreateFont(size,0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,
        FIXED_PITCH|FF_MODERN,_T("Courier New"));
    HFONT old=(HFONT)SelectObject(dc,f);
    DrawText(dc,text,-1,&r,DT_SINGLELINE|DT_VCENTER|DT_CENTER|DT_END_ELLIPSIS|DT_NOPREFIX);
    SelectObject(dc,old);
    DeleteObject(f);
}
static void TxtFixed(HDC dc,int x,int y,LPCTSTR s,COLORREF color,int size=13,int weight=FW_NORMAL) {
    SetBkMode(dc,TRANSPARENT);
    SetTextColor(dc,color);
    HFONT f=CreateFont(size,0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,
        FIXED_PITCH|FF_MODERN,_T("Courier New"));
    HFONT old=(HFONT)SelectObject(dc,f);
    TextOut(dc,x,y,s,lstrlen(s));
    SelectObject(dc,old);
    DeleteObject(f);
}

static void TxtClipped(HDC dc, RECT r, LPCTSTR s, COLORREF color, int size = 9, int weight = FW_NORMAL) {
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, color);
    HFONT f = CreateFont(size, 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE, _T("Segoe UI"));
    HFONT old = (HFONT)SelectObject(dc, f);
    DrawText(dc, s, -1, &r, DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX);
    SelectObject(dc, old);
    DeleteObject(f);
}

static COLORREF ColorForPercussion(int velocity){double v=velocity/127.0,f=g_velocityMinimum+(1.0-g_velocityMinimum)*pow(v,g_velocityCurve);return RGB(LinearToSrgb(SrgbToLinear(GetRValue(g_percussionColor))*f),LinearToSrgb(SrgbToLinear(GetGValue(g_percussionColor))*f),LinearToSrgb(SrgbToLinear(GetBValue(g_percussionColor))*f));}
static void DrawLine(HDC dc, int x1, int y, int x2, COLORREF color) {
    HPEN p = CreatePen(PS_SOLID, ActiveLineThickness(), color); HPEN old = (HPEN)SelectObject(dc, p);
    MoveToEx(dc, x1, y, NULL); LineTo(dc, x2, y); SelectObject(dc, old); DeleteObject(p);
}
static void SaveWindow(HWND hwnd) {
    if(g_miniMode)return;
    WritePrivateProfileString(_T("Interface"),_T("WindowsState"),g_fullscreen?_T("1"):_T("0"),g_iniPath);
    if (g_fullscreen || IsIconic(hwnd) || IsZoomed(hwnd)) return;
    RECT r;
    if (!GetWindowRect(hwnd, &r)) return;
    TCHAR n[32];
    _stprintf_s(n, _T("%d"), r.left); WritePrivateProfileString(_T("Interface"), _T("windowX"), n, g_iniPath);
    _stprintf_s(n, _T("%d"), r.top); WritePrivateProfileString(_T("Interface"), _T("windowY"), n, g_iniPath);
    _stprintf_s(n, _T("%d"), r.right - r.left); WritePrivateProfileString(_T("Interface"), _T("windowWidth"), n, g_iniPath);
    _stprintf_s(n, _T("%d"), r.bottom - r.top); WritePrivateProfileString(_T("Interface"), _T("windowHeight"), n, g_iniPath);
}
static void DrawMetadataBlock(HDC dc,int width,int height) {
    if(!g_loaded)return;
    const int barY=height-g_footerHeight;
    const int timelineX=225;
// Metadata: Sequence name (0x03), first Text Event (0x01), current Marker (0x06), Copyright (0x02).
const int titleFontSize=g_fullscreen?g_fullScreenTrackTitleFontSize:g_trackTitleFontSize;
const int titleLineHeight=titleFontSize+5;
const int eventLineHeight=(g_textesFontSize>11?g_textesFontSize:11)+5;
const int blockHeight=titleLineHeight+3*eventLineHeight;
int blockY=barY-8-blockHeight;
RECT metadataBackground={timelineX,blockY,width-24,blockY+blockHeight};
FillRectColor(dc,metadataBackground,g_uiBackground);
const MidiTextInfo* sequenceName=NULL;
const MidiTextInfo* firstTextEvent=NULL;
const MidiTextInfo* currentMarker=NULL;
const MidiTextInfo* firstCopyright=NULL;
for(size_t i=0;i<g_midiText.size();++i) {
    const MidiTextInfo& item=g_midiText[i];
    if(item.label=="Sequence" && !sequenceName) sequenceName=&item;
    else if(item.label=="Text" && !firstTextEvent) firstTextEvent=&item;
    else if(item.label=="Marker" && item.usec<=g_elapsedUsec) currentMarker=&item;
    else if(item.label=="Copyright" && !firstCopyright) firstCopyright=&item;
}
const MidiTextInfo* displayItems[4]={sequenceName,firstTextEvent,currentMarker,firstCopyright};
for(int lineIndex=0;lineIndex<4;++lineIndex) {
    TCHAR eventText[1024]={};
    if(displayItems[lineIndex]) {
#ifdef UNICODE
        MultiByteToWideChar(CP_ACP,0,displayItems[lineIndex]->text.c_str(),-1,eventText,1024);
#else
        lstrcpynA(eventText,displayItems[lineIndex]->text.c_str(),1024);
#endif
    }
    int lineY=blockY;
    int lineHeight=titleLineHeight;
    int fontSize=titleFontSize;
    if(lineIndex>0) {
        lineY=blockY+titleLineHeight+(lineIndex-1)*eventLineHeight;
        lineHeight=eventLineHeight;
        fontSize=g_textesFontSize;
    }
    RECT eventRect={timelineX,lineY,width-24,lineY+lineHeight};
    TxtCenteredMono(dc,eventRect,eventText,g_bottomTextsFontColorOverride?g_bottomTextsFontColor:RGB(lineIndex==0?235:210,lineIndex==0?235:205,lineIndex==0?242:190),fontSize);
}

}
static void DrawStaticBackground(HDC dc, int width, int height) {
    RECT cr = { 0, 0, width, height };
    FillRectColor(dc, cr, g_uiBackground);
    const COLORREF label = RGB(190, 190, 205), line = g_uiLines;
    const int channelX = 24, presetX = 72, timelineX = 225, timelineR = timelineX + (g_lastVisibleNote - g_firstVisibleNote + 1) * ActiveNotePixelW();
    const int rowTop = 34, rowH = DisplayRowStep();
    int rows=DisplayRowCount();
    for(int row=0;row<rows;++row){int y=DisplayRowY(row);int labelY=DisplayRowLabelY(row);
      if(!g_trackMode){TCHAR ch[8];_stprintf_s(ch,_T("%02d"),row+1);Txt(dc,channelX,labelY-5,ch,g_instrumentFontColorOverride?g_instrumentFontColor:label,10);}
      else if(g_loaded && row<(int)g_tracks.size()){std::string tn=g_tracks[row].name;if(tn.empty()){char fb[32];_snprintf_s(fb,sizeof(fb),_TRUNCATE,"Track %02d",row+1);tn=fb;}TCHAR name[256]={};
#ifdef UNICODE
       MultiByteToWideChar(CP_ACP,0,tn.c_str(),-1,name,256);
#else
       lstrcpynA(name,tn.c_str(),256);
#endif
       RECT nr={84,labelY-7,timelineX-7,labelY+9};SetBkMode(dc,TRANSPARENT);SetTextColor(dc,g_instrumentFontColorOverride?g_instrumentFontColor:label);HFONT nf=CreateFont(g_fullscreen?g_fullScreenInstrumentFontSize:g_instrumentFontSize,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH|FF_DONTCARE,_T("Segoe UI"));HFONT no=(HFONT)SelectObject(dc,nf);DrawText(dc,name,-1,&nr,DT_SINGLELINE|DT_VCENTER|DT_RIGHT|DT_END_ELLIPSIS|DT_NOPREFIX);SelectObject(dc,no);DeleteObject(nf);}
      if(g_trackMode&&g_loaded&&!IsHarpeTrack(row)){RECT vr={24,labelY-2,48,labelY+2};FillRectColor(dc,vr,RGB(35,32,25));RECT pr={54,labelY-2,78,labelY+2};FillRectColor(dc,pr,RGB(35,32,25));}
      DrawLine(dc,timelineX,y+2,timelineR,line);
      if(g_trackMode&&g_loaded&&IsHarpeTrack(row)){
          struct HarpeMarker{int pitch;COLORREF color;int priority;};std::vector<HarpeMarker> markers;
          static const int pitchClass[7]={2,0,11,4,5,7,9};
          for(int octave=0;octave<11;++octave)for(int p=0;p<7;++p){int pitch=octave*12+pitchClass[p]+g_harpePedals[row][p];if(pitch<g_firstVisibleNote||pitch>g_lastVisibleNote)continue;COLORREF c=p==1?g_lineHarpeCColor:(p==4?g_lineHarpeFColor:g_lineHarpeDEGABColor);int priority=(p==1||p==4)?2:1;bool collision=false;for(size_t m=0;m<markers.size();++m)if(markers[m].pitch==pitch){collision=true;if(priority>markers[m].priority)markers[m]={pitch,c,priority};break;}if(!collision)markers.push_back({pitch,c,priority});}
          for(size_t m=0;m<markers.size();++m){int mx=NotePixelX(markers[m].pitch,width),half=ActiveLineThickness()/2;RECT mr={mx,y+2-half,mx+ActiveNotePixelW(),y+2-half+ActiveLineThickness()};FillRectColor(dc,mr,markers[m].color);}
      }else{for(int n=g_firstVisibleNote;n<=g_lastVisibleNote;++n)if(n%12==0){int mx=NotePixelX(n,width),half=ActiveLineThickness()/2;RECT mr={mx,y+2-half,mx+ActiveNotePixelW(),y+2-half+ActiveLineThickness()};FillRectColor(dc,mr,n==60?g_linesC3Color:g_linesCColor);}}
    }
    if(g_trackMode&&g_loaded&&rows>0){int firstY=DisplayRowY(0),lastY=DisplayRowY(rows-1);HPEN panPen=CreatePen(PS_SOLID,1,g_verticalPanCenterLine);HPEN oldPan=(HPEN)SelectObject(dc,panPen);MoveToEx(dc,66,firstY-7,NULL);LineTo(dc,66,lastY+8);SelectObject(dc,oldPan);DeleteObject(panPen);}
    int headerY=rowTop+rows*rowH+4;if(!g_trackMode){Txt(dc,channelX,headerY,_T("CH"),g_instrumentFontColorOverride?g_instrumentFontColor:label,9,FW_SEMIBOLD);Txt(dc,presetX,headerY,_T("PROGRAM"),g_instrumentFontColorOverride?g_instrumentFontColor:label,9,FW_SEMIBOLD);}int infoY=headerY+12;
    TCHAR info[128];
    int barY = height - g_footerHeight;
    if (g_loaded) {
        // Track count and PPQ are drawn dynamically in Paint, not cached.
    }
    FillRectColor(dc, RECT{ 0, barY, width, barY + g_progressHeight }, g_uiTransportTop);
    FillRectColor(dc, RECT{ 0, barY + g_progressHeight, width, height }, g_uiTransportBottom);
    FillRectColor(dc, RECT{ 0, barY, width, barY + 2 }, g_uiTransportEdge);
    int controlsY = barY + g_progressHeight + 9;
    int loadX=0,infoX=0; LoadInfoPositions(dc,width,g_buttonsFontSize,loadX,infoX);
    int stopX=0,pauseX=0,playX=0; RightTransportPositions(dc,width,g_buttonsFontSize,stopX,pauseX,playX);
    Txt(dc,40,controlsY,_T("SETTINGS"),RGB(235,235,242),g_buttonsFontSize);
    Txt(dc,40,BottomAlignedTextY(dc,g_trackMode?_T("TRACK MODE"):_T("CANAL MODE"),g_modeFontSize,height),g_trackMode?_T("TRACK MODE"):_T("CANAL MODE"),RGB(190,190,205),g_modeFontSize);
    Txt(dc,loadX,controlsY,_T("LOAD"),RGB(235,235,242),g_buttonsFontSize,FW_SEMIBOLD);
    Txt(dc,infoX,controlsY,_T("INFO"),label,g_buttonsFontSize,FW_SEMIBOLD);
    Txt(dc,stopX,controlsY,_T("STOP"),RGB(235,235,242),g_buttonsFontSize,FW_SEMIBOLD);
    Txt(dc,pauseX,controlsY,_T("PAUSE"),RGB(235,235,242),g_buttonsFontSize,FW_SEMIBOLD);
    Txt(dc,playX,controlsY,_T("PLAY"),RGB(235,235,242),g_buttonsFontSize,FW_SEMIBOLD);
    int appX,versionX,authorsX;
    FooterGroupPositions(dc,width,appX,versionX,authorsX);
    DrawAppSignature(dc,appX,height);
    int metaY=FooterMetaY(dc,height);
    Txt(dc,versionX,metaY,VERSION,g_footerVersionColor,g_footerVersionSize);
    Txt(dc,authorsX,metaY,_T("cslevine+IA"),g_footerAuthorColor,g_footerAuthorSize);
    Txt(dc,width-24,5,_T("X"),RGB(235,235,242),14,FW_BOLD);
}
static void ToggleFullscreen(HWND hwnd) {
    if(!g_fullscreen) {
        if(!GetWindowRect(hwnd,&g_windowedRect))return;
        MONITORINFO mi={};mi.cbSize=sizeof(mi);
        HMONITOR mon=MonitorFromWindow(hwnd,MONITOR_DEFAULTTONEAREST);
        if(!GetMonitorInfo(mon,&mi))return;
        // Keep the same borderless window and resize it to the monitor bounds.
        SetWindowPos(hwnd,HWND_TOP,mi.rcMonitor.left,mi.rcMonitor.top,
            mi.rcMonitor.right-mi.rcMonitor.left,mi.rcMonitor.bottom-mi.rcMonitor.top,
            SWP_NOOWNERZORDER|SWP_NOACTIVATE);
        g_fullscreen=true;
    } else {
        SetWindowPos(hwnd,HWND_TOP,g_windowedRect.left,g_windowedRect.top,
            g_windowedRect.right-g_windowedRect.left,g_windowedRect.bottom-g_windowedRect.top,
            SWP_NOOWNERZORDER|SWP_NOACTIVATE);
        g_fullscreen=false;
    }
    DestroyBackBuffer();
    InvalidateRect(hwnd,NULL,FALSE);
}
static void ToggleMiniMode(HWND hwnd) {
    if(!g_miniMode) {
        if(g_fullscreen)ToggleFullscreen(hwnd);
        if(!GetWindowRect(hwnd,&g_miniRestoreRect))return;
        g_miniMode=true;
        if(g_infoWnd)ShowWindow(g_infoWnd,SW_HIDE);
        if(g_settingsWnd)ShowWindow(g_settingsWnd,SW_HIDE);
        // g_footerHeight is a CLIENT height. WS_THICKFRAME adds a non-client
        // border, so convert the desired client size to the required outer height.
        int miniWidth=g_miniRestoreRect.right-g_miniRestoreRect.left;
        RECT miniRect={0,0,miniWidth,g_footerHeight};
        AdjustWindowRectEx(&miniRect,WS_POPUP|WS_THICKFRAME,FALSE,0);
        int miniHeight=miniRect.bottom-miniRect.top;
        int miniTop=g_miniRestoreRect.bottom-miniHeight;
        SetWindowPos(hwnd,HWND_TOP,g_miniRestoreRect.left,miniTop,
            miniWidth,miniHeight,SWP_NOOWNERZORDER|SWP_NOACTIVATE);
    } else {
        g_miniMode=false;
        SetWindowPos(hwnd,HWND_TOP,g_miniRestoreRect.left,g_miniRestoreRect.top,
            g_miniRestoreRect.right-g_miniRestoreRect.left,
            g_miniRestoreRect.bottom-g_miniRestoreRect.top,
            SWP_NOOWNERZORDER|SWP_NOACTIVATE);
    }
    DestroyBackBuffer();InvalidateRect(hwnd,NULL,FALSE);
}
static void AdjustWindowForDisplay(HWND hwnd){
 if(!hwnd||g_fullscreen)return;RECT wr,cr;GetWindowRect(hwnd,&wr);GetClientRect(hwnd,&cr);int rows=DisplayRowCount();if(rows<16)rows=16;
 int wantedClient=34+rows*DisplayRowStep()+160,wanted=(wr.bottom-wr.top)+(wantedClient-cr.bottom),maxH=GetSystemMetrics(SM_CYSCREEN)-60;if(wanted>maxH)wanted=maxH;int current=wr.bottom-wr.top;if(wanted<current)wanted=current;
 if(wanted!=current)SetWindowPos(hwnd,NULL,wr.left,wr.top,wr.right-wr.left,wanted,SWP_NOZORDER|SWP_NOACTIVATE);
}
static void DestroyBackBuffer() {
    if (g_backDC) {
        if (g_oldBackBitmap) SelectObject(g_backDC, g_oldBackBitmap);
        if (g_backBitmap) DeleteObject(g_backBitmap);
        DeleteDC(g_backDC);
    }
    g_backDC = NULL; g_backBitmap = NULL; g_oldBackBitmap = NULL;
    g_backWidth = g_backHeight = 0;
}
static bool EnsureBackBuffer(HWND hwnd) {
    RECT cr; GetClientRect(hwnd, &cr);
    int width = cr.right, height = cr.bottom;
    if (g_backDC && width == g_backWidth && height == g_backHeight) return true;
    DestroyBackBuffer();
    HDC screen = GetDC(hwnd);
    if (!screen) return false;
    g_backDC = CreateCompatibleDC(screen);
    g_backBitmap = CreateCompatibleBitmap(screen, width, height);
    ReleaseDC(hwnd, screen);
    if (!g_backDC || !g_backBitmap) { DestroyBackBuffer(); return false; }
    g_oldBackBitmap = (HBITMAP)SelectObject(g_backDC, g_backBitmap);
    g_backWidth = width; g_backHeight = height;
    DrawStaticBackground(g_backDC, width, height);
    return true;
}
static void DrawWindowButtonFrame(HDC dc,RECT r,COLORREF color) {
    HPEN pen=CreatePen(PS_SOLID,1,color);
    HPEN oldPen=(HPEN)SelectObject(dc,pen);
    HBRUSH oldBrush=(HBRUSH)SelectObject(dc,GetStockObject(NULL_BRUSH));
    Rectangle(dc,r.left,r.top,r.right,r.bottom);
    SelectObject(dc,oldBrush);SelectObject(dc,oldPen);DeleteObject(pen);
}
static void DrawNotePitchBend(HDC dc,const RECT& noteRect,int bend,int semitones,int lineH,COLORREF color) {
    if(!g_pitchBendDisplay||lineH<=0||semitones<=0||bend==0)return;
    int length=PitchbendShiftPixels(bend,semitones);
    if(length==0)return;
    int anchor=length>0?noteRect.right:noteRect.left;
    int x1=length>0?anchor:anchor+length;
    int x2=length>0?anchor+length:anchor;
    int y=noteRect.top+(noteRect.bottom-noteRect.top)/2;
    HPEN pen=CreatePen(PS_SOLID,lineH,color);
    HPEN old=(HPEN)SelectObject(dc,pen);
    MoveToEx(dc,x1,y,NULL);LineTo(dc,x2,y);
    SelectObject(dc,old);DeleteObject(pen);
}
static void DrawHarpePedalMini(HDC dc,int track,int centerY) {
    if(track<0||(size_t)track>=g_harpePedals.size())return;
    // Seven pixel pedals in physical harp order: D C B | E F G A.
    static const int x[7]={27,35,43,56,64,72,80};
    for(int p=0;p<7;++p){
        int cx=x[p];
        COLORREF color=p==1?g_lineHarpeCColor:(p==4?g_lineHarpeFColor:g_lineHarpeDEGABColor);
        // Horizontal reference rail, with a short vertical guide.
        FillRectColor(dc,RECT{cx-3,centerY,cx+4,centerY+1},RGB(105,105,105));
        FillRectColor(dc,RECT{cx,centerY-5,cx+1,centerY+6},RGB(105,105,105));
        // Flat = upper row, natural = middle, sharp = lower row.
        int markerY=centerY+g_harpePedals[track][p]*5-1;
        FillRectColor(dc,RECT{cx-2,markerY,cx+3,markerY+2},color);
    }
    FillRectColor(dc,RECT{49,centerY-6,50,centerY+7},RGB(100,100,100));
}
static void Paint(HWND hwnd) {
    PAINTSTRUCT ps; HDC dc = BeginPaint(hwnd, &ps);
    RECT cr; GetClientRect(hwnd, &cr);
    if(g_miniMode) {
        const int controlsY=g_progressHeight+9;
        FillRectColor(dc,cr,g_uiBackground);
        FillRectColor(dc,RECT{0,0,cr.right,g_progressHeight},g_uiTransportTop);
        FillRectColor(dc,RECT{0,2,ProgressWidth(cr.right),g_progressHeight-2},g_uiProgress);
        FillRectColor(dc,RECT{0,g_progressHeight,cr.right,cr.bottom},g_uiTransportBottom);
        FillRectColor(dc,RECT{0,0,cr.right,2},g_uiTransportEdge);
        TCHAR timeText[64];unsigned long long es=g_elapsedUsec/1000000ULL,ts=g_totalUsec/1000000ULL;
        _stprintf_s(timeText,_T("%02llu:%02llu  /  %02llu:%02llu"),es/60,es%60,ts/60,ts%60);
        int fs=g_progressHeight-2;if(fs<8)fs=8;if(fs>26)fs=26;
        HFONT mf=CreateFont(fs,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH|FF_DONTCARE,_T("Segoe UI"));
        HFONT om=(HFONT)SelectObject(dc,mf);SIZE z={};GetTextExtentPoint32(dc,timeText,lstrlen(timeText),&z);SelectObject(dc,om);DeleteObject(mf);
        int ty=(g_progressHeight-fs)/2;Txt(dc,cr.right-z.cx-14,ty,timeText,RGB(235,235,242),fs);Txt(dc,20,ty,g_fileName,RGB(235,235,242),fs);
        Txt(dc,40,controlsY,_T("SETTINGS"),RGB(235,235,242),g_buttonsFontSize);
        int loadX=0,infoX=0; LoadInfoPositions(dc,cr.right,g_buttonsFontSize,loadX,infoX);
        int stopX=0,pauseX=0,playX=0; RightTransportPositions(dc,cr.right,g_buttonsFontSize,stopX,pauseX,playX);
        Txt(dc,loadX,controlsY,_T("LOAD"),RGB(235,235,242),g_buttonsFontSize,FW_SEMIBOLD);
        Txt(dc,infoX,controlsY,_T("INFO"),RGB(190,190,205),g_buttonsFontSize,FW_SEMIBOLD);
        Txt(dc,stopX,controlsY,_T("STOP"),RGB(235,235,242),g_buttonsFontSize,FW_SEMIBOLD);
        Txt(dc,pauseX,controlsY,_T("PAUSE"),RGB(235,235,242),g_buttonsFontSize,FW_SEMIBOLD);
        Txt(dc,playX,controlsY,_T("PLAY"),RGB(235,235,242),g_buttonsFontSize,FW_SEMIBOLD);
        int miniTop=MiniScreenTop();
        RECT mini={MINI_SCREEN_X,miniTop,MINI_SCREEN_X+MINI_SCREEN_W,miniTop+MINI_SCREEN_H};
        FillRectColor(dc,mini,g_uiBackground);DrawWindowButtonFrame(dc,mini,g_uiLines);
        for(int ch=0;ch<MIDI_CHANNELS;++ch) {
            int py=mini.top+1+(MIDI_CHANNELS-1-ch)*2;
            for(int note=0;note<MIDI_NOTES;++note)if(g_active[ch][note]||g_sustainHeld[ch][note]) {
                int px=mini.left+1+note;
                int vel=g_active[ch][note]?g_velocity[ch][note]:g_noteDisplayVelocity[ch][note];COLORREF color=(ch==9)?ColorForPercussion(vel):ColorForNote(note,vel);if(g_sustainHeld[ch][note])color=DimSustainColor(color);
                RECT pixel={px,py,px+1,py+1};
                FillRectColor(dc,pixel,color);
            }
        }
        int appX,versionX,authorsX;
        FooterGroupPositions(dc,cr.right,appX,versionX,authorsX);
        DrawAppSignature(dc,appX,cr.bottom);
        int metaY=FooterMetaY(dc,cr.bottom);
        Txt(dc,versionX,metaY,VERSION,g_footerVersionColor,g_footerVersionSize);
        Txt(dc,authorsX,metaY,_T("cslevine+IA"),g_footerAuthorColor,g_footerAuthorSize);
        EndPaint(hwnd,&ps);return;
    }
    if (EnsureBackBuffer(hwnd)) BitBlt(dc, ps.rcPaint.left, ps.rcPaint.top,
        ps.rcPaint.right - ps.rcPaint.left, ps.rcPaint.bottom - ps.rcPaint.top,
        g_backDC, ps.rcPaint.left, ps.rcPaint.top, SRCCOPY);
    else FillRectColor(dc, ps.rcPaint, g_uiBackground);
    // Metadata is dynamic (not part of the cached static background).
    DrawMetadataBlock(dc,cr.right,cr.bottom);

    const int timelineX = 225, timelineR = cr.right - 28, rowTop = 34, rowH = DisplayRowStep();
    int headerY = rowTop + DisplayRowCount() * rowH + 4;
    int infoY = headerY + 12;
    if (g_loaded) {
        TCHAR metaText[128];
        int barY = cr.bottom - g_footerHeight;
        int infoStep=g_musicdataFontSize+2;
        int infoTop=barY-8-5*infoStep;
        _stprintf_s(metaText, _T("TRACKS : %8u"), (unsigned int)g_tracks.size());
        TxtFixed(dc, 24, infoTop, metaText, g_bottomTextsFontColorOverride?g_bottomTextsFontColor:RGB(205, 210, 225), g_musicdataFontSize);
        _stprintf_s(metaText, _T("PPQ    : %8u"), (unsigned int)g_division);
        TxtFixed(dc, 24, infoTop+infoStep, metaText, g_bottomTextsFontColorOverride?g_bottomTextsFontColor:RGB(205, 210, 225), g_musicdataFontSize);
        double bpm = g_currentTempo ? 60000000.0 / (double)g_currentTempo : 120.0;
        _stprintf_s(metaText, _T("TEMPO  : %8.0f"), bpm);
        TxtFixed(dc, 24, infoTop+2*infoStep, metaText, g_bottomTextsFontColorOverride?g_bottomTextsFontColor:RGB(205, 210, 225), g_musicdataFontSize);
        unsigned int denominator = 1u << g_currentTimeDenominatorPower;
        TCHAR meterValue[32];
        _stprintf_s(meterValue, _T("%u/%u"), (unsigned int)g_currentTimeNumerator, denominator);
        _stprintf_s(metaText, _T("METER  : %8s"), meterValue);
        TxtFixed(dc, 24, infoTop+3*infoStep, metaText, g_bottomTextsFontColorOverride?g_bottomTextsFontColor:RGB(205, 210, 225), g_musicdataFontSize);
        unsigned long long lastUsec=0,lastTick=0;
        for(size_t i=0;i<g_events.size();++i) {
            if(g_events[i].usec>g_elapsedUsec)break;
            lastUsec=g_events[i].usec;lastTick=g_events[i].tick;
        }
        unsigned long long currentTick=lastTick;
        if(g_currentTempo>0)currentTick+= (unsigned long long)((double)(g_elapsedUsec-lastUsec)*(double)g_division/(double)g_currentTempo);
        unsigned int denom=1u<<g_currentTimeDenominatorPower;
        unsigned long long ticksPerBeat=(unsigned long long)g_division*4u/denom;
        if(!ticksPerBeat)ticksPerBeat=1;
        unsigned long long ticksPerMeasure=ticksPerBeat*(g_currentTimeNumerator?g_currentTimeNumerator:4);
        if(!ticksPerMeasure)ticksPerMeasure=1;
        unsigned long long measure=currentTick/ticksPerMeasure+1;
        unsigned long long beat=(currentTick%ticksPerMeasure)/ticksPerBeat+1;
TCHAR measureValue[64]={};
        _stprintf_s(measureValue,_T("%llu %llu"),measure,beat);
        _stprintf_s(metaText,_T("MEASURE: %8s"),measureValue);
        TxtFixed(dc,24,infoTop+4*infoStep,metaText,g_bottomTextsFontColorOverride?g_bottomTextsFontColor:RGB(205,210,225),g_musicdataFontSize);
    }
    int rows=DisplayRowCount();
    if(!g_trackMode){for(int ch=0;ch<MIDI_CHANNELS;++ch){int y=DisplayRowLabelY(ch);TCHAR p[16]={};
      if(g_loaded&&g_channelUsed[ch]){if(ch==9)lstrcpyn(p,_T("RYTHME"),16);else _stprintf_s(p,_T("%03d"),g_program[ch]+1);}
      if(p[0])Txt(dc,72,y-5,p,g_instrumentFontColorOverride?g_instrumentFontColor:RGB(160,170,195),10);
      if(ch!=9&&g_loaded&&g_channelUsed[ch]&&g_programNames[g_program[ch]][0]){RECT nr={106,y-7,timelineX-7,y+9};TxtClipped(dc,nr,g_programNames[g_program[ch]],g_instrumentFontColorOverride?g_instrumentFontColor:RGB(205,210,225),g_fullscreen?g_fullScreenInstrumentFontSize:g_instrumentFontSize);}
      if(!g_loaded)continue;for(int n=0;n<MIDI_NOTES;++n)if(g_active[ch][n]||g_sustainHeld[ch][n]||g_noteDisplayUntil[ch][n]>g_elapsedUsec){int vel=g_active[ch][n]?g_velocity[ch][n]:g_noteDisplayVelocity[ch][n];RECT nr=NoteRect(ch,n,cr.right);if(nr.right<ps.rcPaint.left||nr.left>ps.rcPaint.right||nr.bottom<ps.rcPaint.top||nr.top>ps.rcPaint.bottom)continue;COLORREF nc=ch==9?ColorForPercussion(vel):ColorForNote(n,vel);if(g_sustainHeld[ch][n])nc=DimSustainColor(nc);FillRectColor(dc,nr,nc);DrawNotePitchBend(dc,nr,g_pitchBend[ch],EffectivePitchbendMPE(ch,-1,false),g_fullscreen?g_fullScreenPitchbendLineH:g_pitchbendLineH,g_pitchbendColor);}}}
    else if(g_loaded){for(int tr=0;tr<rows;++tr){int y=DisplayRowLabelY(tr);bool onde=IsOndeMartenotTrack(tr);if(IsHarpeTrack(tr)){DrawHarpePedalMini(dc,tr,y);}else{int leftValue=g_trackLeftDisplay[tr];RECT vr={24,y-2,24+(24*leftValue)/127,y+2};if(vr.right>vr.left&&vr.right>ps.rcPaint.left&&vr.left<ps.rcPaint.right&&vr.bottom>ps.rcPaint.top&&vr.top<ps.rcPaint.bottom)FillRectColor(dc,vr,g_midiLinearControlsColor);int px=54+(24*g_trackPan[tr])/127;RECT pan={px-1,y-5,px+2,y+6};if(pan.right>ps.rcPaint.left&&pan.left<ps.rcPaint.right&&pan.bottom>ps.rcPaint.top&&pan.top<ps.rcPaint.bottom)FillRectColor(dc,pan,g_midiLinearControlsColor);}for(int n=0;n<MIDI_NOTES;++n){RECT nr=NoteRect(tr,n,cr.right);if(nr.right<ps.rcPaint.left||nr.left>ps.rcPaint.right||nr.bottom<ps.rcPaint.top||nr.top>ps.rcPaint.bottom)continue;if(g_trackActive[tr][n]||(!g_trackPercussionActive[tr][n]&&g_trackNoteChannel[tr][n]>=0&&g_trackNoteChannel[tr][n]!=9&&(g_trackSustainHeld[tr][n]||g_trackNoteDisplayUntil[tr][n]>g_elapsedUsec))){int vel=g_trackActive[tr][n]?g_trackVelocity[tr][n]:g_trackNoteDisplayVelocity[tr][n];COLORREF nc=onde?ColorForOndeExpression(g_trackExpression[tr]):ColorForNote(n,vel);if(g_trackSustainHeld[tr][n])nc=DimSustainColor(nc);int ch=g_trackNoteChannel[tr][n];if(onde){RECT moved=nr;if(ch>=0&&ch<MIDI_CHANNELS)DrawOndePitchbend(dc,nr,g_pitchBend[ch],EffectivePitchbendMPE(ch,tr,true),g_fullscreen?g_fullScreenOndePitchbendLineH:g_ondePitchbendLineH,g_pitchbendColor,moved);FillEllipseColor(dc,moved,nc);}else{FillRectColor(dc,nr,nc);if(ch>=0&&ch<MIDI_CHANNELS)DrawNotePitchBend(dc,nr,g_pitchBend[ch],EffectivePitchbendMPE(ch,tr,false),g_fullscreen?g_fullScreenPitchbendLineH:g_pitchbendLineH,g_pitchbendColor);}}if(g_trackPercussionActive[tr][n]||(g_trackNoteChannel[tr][n]==9&&(g_trackSustainHeld[tr][n]||g_trackNoteDisplayUntil[tr][n]>g_elapsedUsec))){int vel=g_trackPercussionActive[tr][n]?g_trackPercussionVelocity[tr][n]:g_trackNoteDisplayVelocity[tr][n];COLORREF nc=ColorForPercussion(vel);if(g_trackSustainHeld[tr][n])nc=DimSustainColor(nc);FillRectColor(dc,nr,nc);int ch=g_trackNoteChannel[tr][n];if(ch>=0&&ch<MIDI_CHANNELS)DrawNotePitchBend(dc,nr,g_pitchBend[ch],EffectivePitchbendMPE(ch,tr,false),g_fullscreen?g_fullScreenPitchbendLineH:g_pitchbendLineH,g_pitchbendColor);}}}}
    int barY = cr.bottom - g_footerHeight;
    RECT progressFill = { 0, barY + 2, ProgressWidth(cr.right), barY + g_progressHeight - 2 };
    RECT visibleFill;
    if (IntersectRect(&visibleFill, &progressFill, &ps.rcPaint))
        FillRectColor(dc, visibleFill, g_uiProgress);
    TCHAR timeText[64];
    unsigned long long elapsedSec=g_elapsedUsec/1000000ULL,totalSec=g_totalUsec/1000000ULL;
    _stprintf_s(timeText,_T("%02llu:%02llu  /  %02llu:%02llu"),elapsedSec/60,elapsedSec%60,totalSec/60,totalSec%60);
    int progressFontSize = g_progressHeight - 2;
    if(progressFontSize < 8) progressFontSize = 8;
    if(progressFontSize > 26) progressFontSize = 26;
    HFONT measureFont=CreateFont(progressFontSize,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH|FF_DONTCARE,_T("Segoe UI"));
    HFONT oldMeasure=(HFONT)SelectObject(dc,measureFont);
    SIZE timeSize={}; GetTextExtentPoint32(dc,timeText,lstrlen(timeText),&timeSize);
    SelectObject(dc,oldMeasure); DeleteObject(measureFont);
    int progressTextY = barY + (g_progressHeight - progressFontSize) / 2;
    Txt(dc,cr.right-timeSize.cx-14,progressTextY,timeText,RGB(235,235,242),progressFontSize);
    Txt(dc,20,progressTextY,g_fileName,RGB(235,235,242),progressFontSize);
    if(g_windowButtonsHover) {
        const int buttonY=4,buttonW=21,buttonH=19,buttonGap=3;
        const int closeX=cr.right-27,maxX=closeX-buttonW-buttonGap,minX=maxX-buttonW-buttonGap,miniX=minX-buttonW-buttonGap;
        RECT band={miniX-5,0,cr.right,buttonY+buttonH+4};
        HBRUSH bandBrush=CreateSolidBrush(g_windowButtonsColor);
        FillRect(dc,&band,bandBrush);
        DeleteObject(bandBrush);
        RECT button={minX,buttonY,minX+buttonW,buttonY+buttonH};
        TxtCenteredMono(dc,button,_T("_"),RGB(225,225,232),12,FW_BOLD);
        button={maxX,buttonY,maxX+buttonW,buttonY+buttonH};
        {
            const wchar_t maximizeGlyph[] = L"\xE922";
            SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(225,225,232));
            HFONT glyphFont=CreateFontW(13,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
                OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH|FF_DONTCARE,
                L"Segoe MDL2 Assets");
            HFONT oldGlyphFont=(HFONT)SelectObject(dc,glyphFont);
            DrawTextW(dc,maximizeGlyph,-1,&button,DT_SINGLELINE|DT_VCENTER|DT_CENTER|DT_NOPREFIX);
            SelectObject(dc,oldGlyphFont);DeleteObject(glyphFont);
        }
        button={miniX,buttonY,miniX+buttonW,buttonY+buttonH};
        TxtCenteredMono(dc,button,_T("M"),RGB(225,225,232),11,FW_BOLD);
        button={closeX,buttonY,closeX+buttonW,buttonY+buttonH};
        TxtCenteredMono(dc,button,_T("X"),RGB(225,225,232),11,FW_BOLD);
    }
    EndPaint(hwnd, &ps);
}
static void FillRectColor(HDC dc,RECT r,COLORREF color);
static void RefreshOutputCombo() {
    if(!g_outputCombo)return;
    SendMessage(g_outputCombo,CB_RESETCONTENT,0,0);
    UINT count=midiOutGetNumDevs();int selected=-1;
    for(UINT i=0;i<count;++i){MIDIOUTCAPS caps={};if(midiOutGetDevCaps(i,&caps,sizeof(caps))!=MMSYSERR_NOERROR)continue;int row=(int)SendMessage(g_outputCombo,CB_ADDSTRING,0,(LPARAM)caps.szPname);SendMessage(g_outputCombo,CB_SETITEMDATA,row,(LPARAM)i);if(i==g_selectedMidiDevice)selected=row;}
    if(selected>=0)SendMessage(g_outputCombo,CB_SETCURSEL,selected,0);else if(SendMessage(g_outputCombo,CB_GETCOUNT,0,0)>0)SendMessage(g_outputCombo,CB_SETCURSEL,0,0);
    EnableWindow(g_outputCombo,!g_useMidiMapper);
}

struct SettingItem { const TCHAR* section; const TCHAR* key; const TCHAR* label; bool color; };
static std::vector<SettingItem> g_settingItems;
static int g_settingsPage=0;
static HWND g_settingsTree=NULL,g_settingsScrollBar=NULL;
static int g_settingsScroll=0,g_settingsMaxScroll=0;
static const TCHAR* g_settingsPageNames[]={_T("GENERAL"),_T("INTERFACE"),_T("NOTES & COLORS"),_T("DISPLAY"),_T("PROGRESS"),_T("FOOTER"),_T("KEYBOARD"),_T("FULL SCREEN")};
static const int SETTINGS_NAV_BASE=300,SETTINGS_FIELD_BASE=2000;
static HFONT g_settingsFont=NULL;
static void AddSettingItem(const TCHAR* section,const TCHAR* key,const TCHAR* label,bool color=false) {
    SettingItem item={section,key,label,color};g_settingItems.push_back(item);
}
static void LoadSettingsPageItems(int page) {
    g_settingItems.clear();
    if(page==1) {
        AddSettingItem(_T("Interface"),_T("Background"),_T("Main background"),true);
        AddSettingItem(_T("Interface"),_T("WindowButtonsColor"),_T("Buttons color"),true);
        AddSettingItem(_T("Interface"),_T("instrumentsMidiMode"),_T("Initial display mode"));
        AddSettingItem(_T("Interface"),_T("InfoWindowWidth"),_T("Information window width"));
    } else if(page==2) {
        const TCHAR* keys[]={_T("C"),_T("C_SHARP"),_T("D"),_T("D_SHARP"),_T("E"),_T("F"),_T("F_SHARP"),_T("G"),_T("G_SHARP"),_T("A"),_T("A_SHARP"),_T("B")};
        const TCHAR* labels[]={_T("C"),_T("C sharp"),_T("D"),_T("D sharp"),_T("E"),_T("F"),_T("F sharp"),_T("G"),_T("G sharp"),_T("A"),_T("A sharp"),_T("B")};
        for(int i=0;i<12;++i)AddSettingItem(_T("Notes"),keys[i],labels[i],true);
        AddSettingItem(_T("Notes"),_T("PercussionColor"),_T("Percussion"),true);
        AddSettingItem(_T("Notes"),_T("MidiLinearControlsColor"),_T("MIDI controls"),true);
        AddSettingItem(_T("Notes"),_T("NotePixelWH"),_T("Note pixel size (W,H)"));
        AddSettingItem(_T("Notes"),_T("PercuPixelWH"),_T("Percussion pixel size (W,H)"));
        AddSettingItem(_T("Notes"),_T("PercuSharpPixelShift"),_T("Percussion sharp shift"));
        AddSettingItem(_T("Notes"),_T("SharpPixelShift"),_T("Sharp note shift"));
        AddSettingItem(_T("Notes"),_T("VelocityMinimumPercent"),_T("Minimum brightness (%)"));
        AddSettingItem(_T("Notes"),_T("VelocityCurve"),_T("Velocity curve"));
        AddSettingItem(_T("Notes"),_T("MinimumNoteDisplayTimeMs"),_T("Minimum note display time (ms)"));
    } else if(page==3) {
        AddSettingItem(_T("Display"),_T("FirstNote"),_T("First visible MIDI note"));
        AddSettingItem(_T("Display"),_T("LastNote"),_T("Last visible MIDI note"));
        AddSettingItem(_T("Display"),_T("LineThickness"),_T("Guide line thickness"));
        AddSettingItem(_T("Display"),_T("LineHarpeCcolor"),_T("Harp C string markers"),true);
        AddSettingItem(_T("Display"),_T("LineHarpeFcolor"),_T("Harp F string markers"),true);
        AddSettingItem(_T("Display"),_T("LineHarpeDEGABcolor"),_T("Harp D E G A B string markers"),true);
        AddSettingItem(_T("Display"),_T("DisplayRowY"),_T("First row vertical position (pixels)"));
        AddSettingItem(_T("Display"),_T("Lines"),_T("Guide lines"),true);
        AddSettingItem(_T("Display"),_T("LinesMiddleC3color"),_T("Middle C3 marker"),true);
        AddSettingItem(_T("Display"),_T("LinesCOctavesCcolor"),_T("Other C markers"),true);
        AddSettingItem(_T("Display"),_T("verticalPanCenterLine"),_T("Pan center line"),true);
        AddSettingItem(_T("Display"),_T("TrackTitleFontSize"),_T("Track title font size"));
        AddSettingItem(_T("Display"),_T("TextesFontSize"),_T("Lyrics / marker font size"));
        AddSettingItem(_T("Display"),_T("InstrumentFontSize"),_T("Instrument font size"));
        AddSettingItem(_T("Display"),_T("MusicdataFontSize"),_T("Information font size"));
        AddSettingItem(_T("Display"),_T("BottomTextsFontColor"),_T("Bottom text color"),true);
    } else if(page==4) {
        AddSettingItem(_T("Progress"),_T("ProgressTopEdge"),_T("Progress top edge"),true);
        AddSettingItem(_T("Progress"),_T("ProgressBar"),_T("Progress bar"),true);
        AddSettingItem(_T("Progress"),_T("ProgressBackground"),_T("Progress background"),true);
        AddSettingItem(_T("Progress"),_T("ProgressHeight"),_T("Progress bar height"));
    } else if(page==5) {
        AddSettingItem(_T("Footer"),_T("FooterHeight"),_T("Footer height (pixels)"));
        AddSettingItem(_T("Footer"),_T("TransportZoneBackground"),_T("Transport zone background"),true);
        AddSettingItem(_T("Footer"),_T("AppNameFontSize"),_T("Application name size"));
        AddSettingItem(_T("Footer"),_T("AppNameColor"),_T("Application name color"),true);
        AddSettingItem(_T("Footer"),_T("AuthorFontSize"),_T("Author size"));
        AddSettingItem(_T("Footer"),_T("AuthorColor"),_T("Author color"),true);
        AddSettingItem(_T("Footer"),_T("VersionFontSize"),_T("Version size"));
        AddSettingItem(_T("Footer"),_T("VersionColor"),_T("Version color"),true);
    } else if(page==6) {
        AddSettingItem(_T("Keyboard"),_T("Play"),_T("Play"));
        AddSettingItem(_T("Keyboard"),_T("Stop"),_T("Pause, then Stop"));
        AddSettingItem(_T("Keyboard"),_T("PlayPause"),_T("Play / Pause toggle"));
        AddSettingItem(_T("Keyboard"),_T("MarkerNext"),_T("Next marker"));
        AddSettingItem(_T("Keyboard"),_T("MarkerPrevious"),_T("Previous marker"));
        AddSettingItem(_T("Keyboard"),_T("Left"),_T("Seek backward"));
        AddSettingItem(_T("Keyboard"),_T("Right"),_T("Seek forward"));
        AddSettingItem(_T("Keyboard"),_T("VolumeUp"),_T("Volume up"));
        AddSettingItem(_T("Keyboard"),_T("VolumeDown"),_T("Volume down"));
        AddSettingItem(_T("Keyboard"),_T("MidiPanic"),_T("MIDI Panic"));
        AddSettingItem(_T("Keyboard"),_T("MiniMode"),_T("Mini mode toggle"));
        AddSettingItem(_T("Keyboard"),_T("Settings"),_T("Settings window"));
        AddSettingItem(_T("Keyboard"),_T("DisplayMode"),_T("Canal / pistes toggle"));
        AddSettingItem(_T("Keyboard"),_T("FullScreen"),_T("Full Screen toggle"));
        AddSettingItem(_T("Keyboard"),_T("Close"),_T("Close application"));
        AddSettingItem(_T("Keyboard"),_T("Infos"),_T("Song information window"));
        static const TCHAR* presetSettingKeys[9]={_T("Recallpreset1"),_T("Recallpreset2"),_T("Recallpreset3"),_T("Recallpreset4"),_T("Recallpreset5"),_T("Recallpreset6"),_T("Recallpreset7"),_T("Recallpreset8"),_T("Recallpreset9")};
        static const TCHAR* presetSettingLabels[9]={_T("Recall user preset 1"),_T("Recall user preset 2"),_T("Recall user preset 3"),_T("Recall user preset 4"),_T("Recall user preset 5"),_T("Recall user preset 6"),_T("Recall user preset 7"),_T("Recall user preset 8"),_T("Recall user preset 9")};
        for(int i=0;i<9;++i)AddSettingItem(_T("Keyboard"),presetSettingKeys[i],presetSettingLabels[i]);
        AddSettingItem(_T("Keyboard"),_T("SeekSeconds"),_T("Seek interval (seconds)"));
    } else if(page==7) {
        AddSettingItem(_T("Full Screen"),_T("FullScreen_NotePixelWH"),_T("Note pixel size (W,H)"));
        AddSettingItem(_T("Full Screen"),_T("FullScreen_LineThickness"),_T("Guide line thickness"));
        AddSettingItem(_T("Full Screen"),_T("FullScreen_DisplayRowY"),_T("First row vertical position (pixels)"));
        AddSettingItem(_T("Full Screen"),_T("FullScreen_InterlinesH"),_T("Interline gap (pixels)"));
        AddSettingItem(_T("Full Screen"),_T("FullScreen_SharpPixelShift"),_T("Sharp note shift"));
        AddSettingItem(_T("Full Screen"),_T("FullScreen_TrackTitleFontSize"),_T("Track title font size"));
        AddSettingItem(_T("Full Screen"),_T("FullScreen_InstrumentFontSize"),_T("Instrument font size"));
        AddSettingItem(_T("Full Screen"),_T("FullScreen_PercuPixelWH"),_T("Percussion pixel size (W,H)"));
        AddSettingItem(_T("Full Screen"),_T("FullScreen_PercuSharpPixelShift"),_T("Percussion sharp shift"));
    }
}
struct SettingsValue { std::basic_string<TCHAR> section,key,value; };
static std::vector<SettingsValue> g_settingsOriginal,g_settingsDraft;
static bool g_settingsOriginalUseMapper=false;
static UINT g_settingsOriginalDevice=(UINT)-1;
static std::basic_string<TCHAR> GetDraftSettingValue(const TCHAR* section,const TCHAR* key,const TCHAR* fallback) {
    for(size_t i=0;i<g_settingsDraft.size();++i)
        if(_tcsicmp(g_settingsDraft[i].section.c_str(),section)==0&&_tcsicmp(g_settingsDraft[i].key.c_str(),key)==0)return g_settingsDraft[i].value;
    return fallback?fallback:_T("");
}
static void SetDraftSettingValue(const TCHAR* section,const TCHAR* key,const TCHAR* value) {
    for(size_t i=0;i<g_settingsDraft.size();++i)
        if(_tcsicmp(g_settingsDraft[i].section.c_str(),section)==0&&_tcsicmp(g_settingsDraft[i].key.c_str(),key)==0){g_settingsDraft[i].value=value?value:_T("");return;}
    SettingsValue item;item.section=section;item.key=key;item.value=value?value:_T("");g_settingsDraft.push_back(item);
}
static void BeginSettingsTransaction() {
    g_settingsOriginal.clear();g_settingsDraft.clear();
    for(int page=1;page<=7;++page) {
        LoadSettingsPageItems(page);
        for(size_t i=0;i<g_settingItems.size();++i) {
            TCHAR value[128]={};GetIniValueAnySection(g_settingItems[i].key,value,128,_T(""));
            SettingsValue item;item.section=g_settingItems[i].section;item.key=g_settingItems[i].key;item.value=value;
            g_settingsOriginal.push_back(item);g_settingsDraft.push_back(item);
        }
    }
    // Keep settings without a dedicated page control in the preset transaction.
    const TCHAR* extraPresetKeys[]={
        _T("InstrumentFontColor"),_T("g_buttonsFontSize"),_T("g_modeFontSize"),_T("InterlinesH"),
        _T("OndeMartenotColor"),_T("OndePixelDiameter"),_T("OndePixelShift"),_T("NoteCC11H1H2"),
        _T("OndeNoteCC11D1D2"),_T("PitchbendMPE"),_T("PitchbendLineH"),_T("FullScreen_PitchbendLineH"),
        _T("OndePitchbendLineH"),_T("FullScreen_OndePitchbendLineH"),_T("pitchbandColor"),
        _T("OndePitchbendMPE"),_T("OndeMinimumExpression"),_T("OndeExpressionCurve"),
        _T("FullScreen_OndePixelDiameter"),_T("FullScreen_OndePixelShift"),
        _T("FullScreen_NoteCC11H1H2"),_T("FullScreen_OndeNoteCC11D1D2"),
        _T("FullScreen_SharpPixelShift"),_T("FullScreen_DisplayRowY"),
        _T("FullScreen_TrackTitleFontSize"),_T("FullScreen_InstrumentFontSize"),_T("LeftdisplayCC")
    };
    const TCHAR* extraPresetSections[]={
        _T("Interface"),_T("Footer"),_T("Footer"),_T("Display"),
        _T("Notes"),_T("Notes"),_T("Notes"),_T("Notes"),
        _T("Notes"),_T("Notes"),_T("Notes"),_T("Notes"),
        _T("Notes"),_T("Notes"),_T("Notes"),_T("Notes"),
        _T("Notes"),_T("Notes"),_T("Full Screen"),_T("Full Screen"),
        _T("Full Screen"),_T("Full Screen"),_T("Full Screen"),_T("Full Screen"),
        _T("Full Screen"),_T("Full Screen"),_T("Interface")
    };
    for(size_t k=0;k<sizeof(extraPresetKeys)/sizeof(extraPresetKeys[0]);++k){TCHAR value[128]={};GetIniValueAnySection(extraPresetKeys[k],value,128,_T(""));
      SettingsValue item;item.section=extraPresetSections[k];item.key=extraPresetKeys[k];item.value=value;
      g_settingsOriginal.push_back(item);g_settingsDraft.push_back(item); }
    g_settingsOriginalUseMapper=g_useMidiMapper;g_settingsOriginalDevice=g_selectedMidiDevice;
    LoadSettingsPageItems(g_settingsPage);
}
static void WriteSettingsValues(const std::vector<SettingsValue>& values) {
    // Rewrite existing key lines in one pass. This avoids the repeated profile-API
    // rewrites that were introducing extra blank CR/LF lines after preset changes.
    FILE* in=NULL;
    if(_tfopen_s(&in,g_iniPath,_T("rt"))!=0||!in)return;
    std::vector<std::basic_string<TCHAR>> lines;
    TCHAR buffer[2048];
    while(_fgetts(buffer,(int)(sizeof(buffer)/sizeof(buffer[0])),in)){
        // Drop empty/whitespace-only lines so repeated preset loads cannot accumulate them.
        TCHAR* p=buffer;while(*p==_T(' ')||*p==_T('\\t')||*p==_T('\\r')||*p==_T('\\n'))++p;
        if(!*p)continue;
        lines.push_back(buffer);
    }
    fclose(in);
    std::vector<bool> written(values.size(),false);
    std::basic_string<TCHAR> currentSection;
    for(size_t li=0;li<lines.size();++li){
        std::basic_string<TCHAR>& line=lines[li];
        size_t p=0;while(p<line.size()&&(line[p]==_T(' ')||line[p]==_T('\t')))++p;
        if(p>=line.size()||line[p]==_T(';')||line[p]==_T('#'))continue;
        if(line[p]==_T('[')){
            size_t close=line.find(_T(']'),p+1);
            if(close!=std::basic_string<TCHAR>::npos)currentSection=line.substr(p+1,close-p-1);
            continue;
        }
        size_t eq=line.find(_T('='),p);if(eq==std::basic_string<TCHAR>::npos)continue;
        size_t keyEnd=eq;while(keyEnd>p&&(line[keyEnd-1]==_T(' ')||line[keyEnd-1]==_T('\t')))--keyEnd;
        std::basic_string<TCHAR> key=line.substr(p,keyEnd-p);
        for(size_t vi=0;vi<values.size();++vi)
            if(_tcsicmp(currentSection.c_str(),values[vi].section.c_str())==0&&_tcsicmp(key.c_str(),values[vi].key.c_str())==0){
                line.resize(p);line+=values[vi].key;line+=_T("=");line+=values[vi].value;line+=_T("\n");written[vi]=true;break;
            }
    }
    // Add only genuinely absent keys, under their declared organizational section.
    for(size_t vi=0;vi<values.size();++vi)if(!written[vi]){
        size_t sectionStart=lines.size(),sectionEnd=lines.size();
        for(size_t li=0;li<lines.size();++li){
            size_t p=0;while(p<lines[li].size()&&(lines[li][p]==_T(' ')||lines[li][p]==_T('\t')))++p;
            if(p<lines[li].size()&&lines[li][p]==_T('[')){
                size_t close=lines[li].find(_T(']'),p+1);
                if(close!=std::basic_string<TCHAR>::npos){
                    std::basic_string<TCHAR> section=lines[li].substr(p+1,close-p-1);
                    if(_tcsicmp(section.c_str(),values[vi].section.c_str())==0){sectionStart=li;sectionEnd=lines.size();for(size_t j=li+1;j<lines.size();++j){size_t q=0;while(q<lines[j].size()&&(lines[j][q]==_T(' ')||lines[j][q]==_T('\t')))++q;if(q<lines[j].size()&&lines[j][q]==_T('[')){sectionEnd=j;break;}}break;}
                }
            }
        }
        std::basic_string<TCHAR> entry=values[vi].key+_T("=")+values[vi].value+_T("\n");
        if(sectionStart<lines.size())lines.insert(lines.begin()+sectionEnd,entry);
        else {if(!lines.empty()&&!lines.back().empty()&&lines.back().back()!=_T('\n'))lines.back()+=_T("\n");lines.push_back(_T("\n"));lines.push_back(_T("[")+values[vi].section+_T("]\n"));lines.push_back(entry);}
    }
    FILE* out=NULL;
    if(_tfopen_s(&out,g_iniPath,_T("wt"))!=0||!out)return;
    for(size_t i=0;i<lines.size();++i)_fputts(lines[i].c_str(),out);
    fclose(out);
}

static void SaveSettingsPage(HWND hwnd);
static void BuildSettingsPage(HWND hwnd,int page);
static void BuildUserPresetsDirectory(TCHAR* path,DWORD size) {
    lstrcpyn(path,g_iniPath,(int)size);
    TCHAR* slash=_tcsrchr(path,_T('\\'));if(slash)*(slash+1)=0;
    _tcsncat_s(path,size,_T("datas utilisateur\\"),_TRUNCATE);
}
static void RefreshUserPresetCombo() {
    if(!g_presetCombo)return;
    SendMessage(g_presetCombo,CB_RESETCONTENT,0,0);
    TCHAR dir[MAX_PATH]={};BuildUserPresetsDirectory(dir,MAX_PATH);
    TCHAR pattern[MAX_PATH]={};_tcscpy_s(pattern,MAX_PATH,dir);_tcscat_s(pattern,MAX_PATH,_T("*.ini"));
    WIN32_FIND_DATA fd={};HANDLE h=FindFirstFile(pattern,&fd);
    if(h!=INVALID_HANDLE_VALUE) {
        do { if(!(fd.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY))SendMessage(g_presetCombo,CB_ADDSTRING,0,(LPARAM)fd.cFileName); } while(FindNextFile(h,&fd));
        FindClose(h);
    }
}

static bool GetProfileValueInSection(const TCHAR* path,const TCHAR* wantedSection,const TCHAR* wantedKey,TCHAR* output,DWORD outputSize,const TCHAR* fallback){
 if(!output||!outputSize)return false;
 lstrcpyn(output,fallback?fallback:_T(""),(int)outputSize);
 FILE* file=NULL;if(_tfopen_s(&file,path,_T("rt"))!=0||!file)return false;
 TCHAR line[1024];TCHAR currentSection[128]={};bool found=false;
 while(_fgetts(line,1024,file)){
  TCHAR* p=line;while(*p==_T(' ')||*p==_T('\t'))++p;
  if(!*p||*p==_T(';')||*p==_T('#'))continue;
  if(*p==_T('[')){TCHAR* close=_tcschr(p,_T(']'));if(close){*close=0;lstrcpyn(currentSection,p+1,128);}continue;}
  if(_tcsicmp(currentSection,wantedSection?wantedSection:_T(""))!=0)continue;
  TCHAR* equal=_tcschr(p,_T('='));if(!equal)continue;
  TCHAR* keyEnd=equal;while(keyEnd>p&&(keyEnd[-1]==_T(' ')||keyEnd[-1]==_T('\t')))--keyEnd;
  TCHAR saved=*keyEnd;*keyEnd=0;bool match=_tcsicmp(p,wantedKey)==0;*keyEnd=saved;
  if(!match)continue;
  TCHAR* value=equal+1;while(*value==_T(' ')||*value==_T('\t'))++value;
  TCHAR* tail=value+_tcslen(value);while(tail>value&&(tail[-1]==_T('\r')||tail[-1]==_T('\n')||tail[-1]==_T(' ')||tail[-1]==_T('\t')))--tail;
  *tail=0;lstrcpyn(output,value,(int)outputSize);found=true;break;
 }
 fclose(file);return found;
}
static void ApplyUserPresetFile(HWND owner,const TCHAR* fileName) {
    if(!fileName||!*fileName)return;
    TCHAR dir[MAX_PATH]={},path[MAX_PATH]={};BuildUserPresetsDirectory(dir,MAX_PATH);
    _tcscpy_s(path,MAX_PATH,dir);_tcscat_s(path,MAX_PATH,fileName);
    if(GetFileAttributes(path)==INVALID_FILE_ATTRIBUTES)return;
    BeginSettingsTransaction();
    for(int page=1;page<=7;++page) {
        LoadSettingsPageItems(page);
        for(size_t i=0;i<g_settingItems.size();++i) {
            TCHAR value[128]={};
            std::basic_string<TCHAR> fallback=GetDraftSettingValue(g_settingItems[i].section,g_settingItems[i].key,_T(""));
            GetProfileValueInSection(path,g_settingItems[i].section,g_settingItems[i].key,value,128,fallback.c_str());
            SetDraftSettingValue(g_settingItems[i].section,g_settingItems[i].key,value);
        }
    }
    const TCHAR* extraPresetKeys[]={
        _T("InstrumentFontColor"),_T("g_buttonsFontSize"),_T("g_modeFontSize"),_T("InterlinesH"),
        _T("OndeMartenotColor"),_T("OndePixelDiameter"),_T("OndePixelShift"),_T("NoteCC11H1H2"),
        _T("OndeNoteCC11D1D2"),_T("PitchbendMPE"),_T("PitchbendLineH"),_T("FullScreen_PitchbendLineH"),
        _T("OndePitchbendLineH"),_T("FullScreen_OndePitchbendLineH"),_T("pitchbandColor"),
        _T("OndePitchbendMPE"),_T("OndeMinimumExpression"),_T("OndeExpressionCurve"),
        _T("FullScreen_OndePixelDiameter"),_T("FullScreen_OndePixelShift"),
        _T("FullScreen_NoteCC11H1H2"),_T("FullScreen_OndeNoteCC11D1D2"),
        _T("FullScreen_SharpPixelShift"),_T("FullScreen_DisplayRowY"),
        _T("FullScreen_TrackTitleFontSize"),_T("FullScreen_InstrumentFontSize"),_T("LeftdisplayCC")
    };
    const TCHAR* extraPresetSections[]={
        _T("Interface"),_T("Footer"),_T("Footer"),_T("Display"),
        _T("Notes"),_T("Notes"),_T("Notes"),_T("Notes"),
        _T("Notes"),_T("Notes"),_T("Notes"),_T("Notes"),
        _T("Notes"),_T("Notes"),_T("Notes"),_T("Notes"),
        _T("Notes"),_T("Notes"),_T("Full Screen"),_T("Full Screen"),
        _T("Full Screen"),_T("Full Screen"),_T("Full Screen"),_T("Full Screen"),
        _T("Full Screen"),_T("Full Screen"),_T("Interface")
    };
    for(size_t k=0;k<sizeof(extraPresetKeys)/sizeof(extraPresetKeys[0]);++k){TCHAR value[128]={};std::basic_string<TCHAR> fallback=GetDraftSettingValue(extraPresetSections[k],extraPresetKeys[k],_T(""));
      GetProfileValueInSection(path,extraPresetSections[k],extraPresetKeys[k],value,128,fallback.c_str());
      SetDraftSettingValue(extraPresetSections[k],extraPresetKeys[k],value); }
    WriteSettingsValues(g_settingsDraft);
    LoadColorPalette();LoadInterfaceColors();LoadInstrumentDisplaySettings();LoadKeyboardSettings();
    DestroyBackBuffer();
    if(owner)InvalidateRect(owner,NULL,FALSE);
}
static void ApplyMasterPresetFile(HWND owner,const TCHAR* presetPath) {
    if(!presetPath||!*presetPath)return;
    // Flush the Windows profile API cache before replacing the active INI.
    WritePrivateProfileString(NULL,NULL,NULL,g_iniPath);
    if(!CopyFile(presetPath,g_iniPath,FALSE)) {
        TCHAR message[256]={};
        _stprintf_s(message,_T("Unable to replace SETTINGS.INI (error %lu)."),GetLastError());
        MessageBox(owner,message,_T("User preset 1"),MB_OK|MB_ICONWARNING);
        return;
    }
    // The master preset is now the exact active SETTINGS.INI: reload from disk.
    BeginSettingsTransaction();
    LoadColorPalette();
    LoadInterfaceColors();
    LoadInstrumentDisplaySettings();
    LoadKeyboardSettings();
    DestroyBackBuffer();
    if(owner)InvalidateRect(owner,NULL,FALSE);
}
static bool LoadUserPresetShortcut(HWND owner,int index) {
    if(index<0||index>=9)return false;
    TCHAR dir[MAX_PATH]={},pattern[MAX_PATH]={};BuildUserPresetsDirectory(dir,MAX_PATH);
    _tcscpy_s(pattern,MAX_PATH,dir);_tcscat_s(pattern,MAX_PATH,_T("*.ini"));
    WIN32_FIND_DATA fd={};HANDLE h=FindFirstFile(pattern,&fd);if(h==INVALID_HANDLE_VALUE)return false;
    int found=0;bool loaded=false;
    do {
        if(!(fd.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)) {
            if(found==index){
                if(index==0){TCHAR presetPath[MAX_PATH]={};_tcscpy_s(presetPath,MAX_PATH,dir);_tcscat_s(presetPath,MAX_PATH,fd.cFileName);ApplyMasterPresetFile(owner,presetPath);}
                else ApplyUserPresetFile(owner,fd.cFileName);
                loaded=true;break;
            }
            ++found;
        }
    } while(FindNextFile(h,&fd));
    FindClose(h);return loaded;
}

static void LoadUserPreset(HWND hwnd,const TCHAR* fileName) {
    if(!fileName||!*fileName)return;
    SaveSettingsPage(hwnd);
    TCHAR dir[MAX_PATH]={},path[MAX_PATH]={};BuildUserPresetsDirectory(dir,MAX_PATH);
    _tcscpy_s(path,MAX_PATH,dir);_tcscat_s(path,MAX_PATH,fileName);
    for(int page=1;page<=7;++page) {
        LoadSettingsPageItems(page);
        for(size_t i=0;i<g_settingItems.size();++i) {
            TCHAR value[128]={};
            std::basic_string<TCHAR> fallback=GetDraftSettingValue(g_settingItems[i].section,g_settingItems[i].key,_T(""));
            GetProfileValueInSection(path,g_settingItems[i].section,g_settingItems[i].key,value,128,fallback.c_str());
            SetDraftSettingValue(g_settingItems[i].section,g_settingItems[i].key,value);
        }
    }
    const TCHAR* extraPresetKeys[]={
        _T("InstrumentFontColor"),_T("g_buttonsFontSize"),_T("g_modeFontSize"),_T("InterlinesH"),
        _T("OndeMartenotColor"),_T("OndePixelDiameter"),_T("OndePixelShift"),_T("NoteCC11H1H2"),
        _T("OndeNoteCC11D1D2"),_T("PitchbendMPE"),_T("PitchbendLineH"),_T("FullScreen_PitchbendLineH"),
        _T("OndePitchbendLineH"),_T("FullScreen_OndePitchbendLineH"),_T("pitchbandColor"),
        _T("OndePitchbendMPE"),_T("OndeMinimumExpression"),_T("OndeExpressionCurve"),
        _T("FullScreen_OndePixelDiameter"),_T("FullScreen_OndePixelShift"),
        _T("FullScreen_NoteCC11H1H2"),_T("FullScreen_OndeNoteCC11D1D2"),
        _T("FullScreen_SharpPixelShift"),_T("FullScreen_DisplayRowY"),
        _T("FullScreen_TrackTitleFontSize"),_T("FullScreen_InstrumentFontSize"),_T("LeftdisplayCC")
    };
    const TCHAR* extraPresetSections[]={
        _T("Interface"),_T("Footer"),_T("Footer"),_T("Display"),
        _T("Notes"),_T("Notes"),_T("Notes"),_T("Notes"),
        _T("Notes"),_T("Notes"),_T("Notes"),_T("Notes"),
        _T("Notes"),_T("Notes"),_T("Notes"),_T("Notes"),
        _T("Notes"),_T("Notes"),_T("Full Screen"),_T("Full Screen"),
        _T("Full Screen"),_T("Full Screen"),_T("Full Screen"),_T("Full Screen"),
        _T("Full Screen"),_T("Full Screen"),_T("Interface")
    };
    for(size_t k=0;k<sizeof(extraPresetKeys)/sizeof(extraPresetKeys[0]);++k){TCHAR value[128]={};std::basic_string<TCHAR> fallback=GetDraftSettingValue(extraPresetSections[k],extraPresetKeys[k],_T(""));
      GetProfileValueInSection(path,extraPresetSections[k],extraPresetKeys[k],value,128,fallback.c_str());
      SetDraftSettingValue(extraPresetSections[k],extraPresetKeys[k],value); }
    BuildSettingsPage(hwnd,0);
}
static void SaveUserPreset(HWND hwnd) {
    SaveSettingsPage(hwnd);
    TCHAR name[MAX_PATH]={};GetWindowText(g_presetNameEdit,name,MAX_PATH);
    if(!name[0]){MessageBox(hwnd,_T("Enter a name for this preset."),_T("User preset"),MB_OK|MB_ICONINFORMATION);SetFocus(g_presetNameEdit);return;}
    if(_tcschr(name,_T('\\'))||_tcschr(name,_T('/'))||_tcschr(name,_T(':'))||_tcschr(name,_T('*'))||_tcschr(name,_T('?'))||_tcschr(name,_T('"'))||_tcschr(name,_T('<'))||_tcschr(name,_T('>'))||_tcschr(name,_T('|'))) {
        MessageBox(hwnd,_T("The preset name contains an invalid character."),_T("User preset"),MB_OK|MB_ICONWARNING);return;
    }
    size_t n=_tcslen(name);if(n<4||_tcsicmp(name+n-4,_T(".ini"))!=0)_tcscat_s(name,MAX_PATH,_T(".ini"));
    TCHAR dir[MAX_PATH]={},path[MAX_PATH]={};BuildUserPresetsDirectory(dir,MAX_PATH);
    CreateDirectory(dir,NULL);_tcscpy_s(path,MAX_PATH,dir);_tcscat_s(path,MAX_PATH,name);
    if(GetFileAttributes(path)!=INVALID_FILE_ATTRIBUTES) {
        if(MessageBox(hwnd,_T("This preset already exists. Replace it?"),_T("User preset"),MB_YESNO|MB_ICONQUESTION)!=IDYES)return;
    }
    for(size_t i=0;i<g_settingsDraft.size();++i) {
        if(_tcsicmp(g_settingsDraft[i].section.c_str(),_T("Keyboard"))==0)continue;
        WritePrivateProfileString(g_settingsDraft[i].section.c_str(),g_settingsDraft[i].key.c_str(),g_settingsDraft[i].value.c_str(),path);
    }
    RefreshUserPresetCombo();
    int count=(int)SendMessage(g_presetCombo,CB_GETCOUNT,0,0);
    for(int i=0;i<count;++i){TCHAR item[MAX_PATH]={};SendMessage(g_presetCombo,CB_GETLBTEXT,i,(LPARAM)item);if(_tcsicmp(item,name)==0){SendMessage(g_presetCombo,CB_SETCURSEL,i,0);break;}}
    MessageBox(hwnd,_T("Preset saved."),_T("User preset"),MB_OK|MB_ICONINFORMATION);
}

static void SettingsCreateLabel(HWND hwnd,const TCHAR* text,int x,int y,int w,int h,int id) {
    HWND c=CreateWindowEx(0,_T("STATIC"),text,WS_CHILD|WS_VISIBLE,x,y,w,h,hwnd,(HMENU)(INT_PTR)id,NULL,NULL);
    if(g_settingsFont)SendMessage(c,WM_SETFONT,(WPARAM)g_settingsFont,TRUE);
}
static void UpdateSettingsControlVisibility(HWND hwnd) {
    for(int id=SETTINGS_FIELD_BASE;id<SETTINGS_FIELD_BASE+200;++id) {
        HWND c=GetDlgItem(hwnd,id);if(!c)continue;
        RECT r;GetWindowRect(c,&r);MapWindowPoints(NULL,hwnd,(POINT*)&r,2);
        ShowWindow(c,(r.bottom>18&&r.top<383)?SW_SHOWNA:SW_HIDE);
    }
}
static void BuildSettingsPage(HWND hwnd,int page) {
    g_settingsPage=page;g_settingsScroll=0;
    for(int id=SETTINGS_FIELD_BASE;id<SETTINGS_FIELD_BASE+200;++id){HWND c=GetDlgItem(hwnd,id);if(c)DestroyWindow(c);}
    ShowWindow(GetDlgItem(hwnd,101),page==0?SW_SHOW:SW_HIDE);
    ShowWindow(GetDlgItem(hwnd,102),page==0?SW_SHOW:SW_HIDE);
    ShowWindow(GetDlgItem(hwnd,105),page==0?SW_SHOW:SW_HIDE);
    ShowWindow(GetDlgItem(hwnd,112),page==0?SW_SHOW:SW_HIDE);
    ShowWindow(GetDlgItem(hwnd,113),page==0?SW_SHOW:SW_HIDE);
    ShowWindow(g_presetCombo,page==0?SW_SHOW:SW_HIDE);
    ShowWindow(g_presetNameEdit,page==0?SW_SHOW:SW_HIDE);
    ShowWindow(GetDlgItem(hwnd,111),page==0?SW_SHOW:SW_HIDE);
    ShowWindow(g_settingsScrollBar,page==0?SW_HIDE:SW_SHOW);
    LoadSettingsPageItems(page);
    g_settingsMaxScroll=(int)g_settingItems.size()*27-340;if(g_settingsMaxScroll<0)g_settingsMaxScroll=0;
    if(g_settingsScrollBar){SCROLLINFO si={sizeof(si),SIF_RANGE|SIF_PAGE|SIF_POS,0,g_settingsMaxScroll+339,340,0};SetScrollInfo(g_settingsScrollBar,SB_CTL,&si,TRUE);}
    for(size_t i=0;i<g_settingItems.size();++i) {
        int y=28+(int)i*27-g_settingsScroll;
        SettingsCreateLabel(hwnd,g_settingItems[i].label,155,y+4,145,21,SETTINGS_FIELD_BASE+100+(int)i);
        std::basic_string<TCHAR> draft=GetDraftSettingValue(g_settingItems[i].section,g_settingItems[i].key,_T(""));
        TCHAR value[128]={};lstrcpyn(value,draft.c_str(),128);
        HWND edit=CreateWindowEx(WS_EX_CLIENTEDGE,_T("EDIT"),value,WS_CHILD|WS_VISIBLE|ES_AUTOHSCROLL,305,y,190,22,hwnd,(HMENU)(INT_PTR)(SETTINGS_FIELD_BASE+(int)i),NULL,NULL);
        if(g_settingsFont)SendMessage(edit,WM_SETFONT,(WPARAM)g_settingsFont,TRUE);
        if(g_settingItems[i].color) {
            HWND swatch=CreateWindowEx(0,_T("BUTTON"),_T(""),WS_CHILD|WS_VISIBLE|BS_OWNERDRAW,500,y,26,22,hwnd,(HMENU)(INT_PTR)(SETTINGS_FIELD_BASE+50+(int)i),NULL,NULL);
            if(g_settingsFont)SendMessage(swatch,WM_SETFONT,(WPARAM)g_settingsFont,TRUE);
        }
    }
    UpdateSettingsControlVisibility(hwnd);
    InvalidateRect(hwnd,NULL,TRUE);
}
static void SaveSettingsPage(HWND hwnd) {
    for(size_t i=0;i<g_settingItems.size();++i) {
        TCHAR value[128]={};HWND edit=GetDlgItem(hwnd,SETTINGS_FIELD_BASE+(int)i);
        if(!edit)continue;
        GetWindowText(edit,value,128);
        SetDraftSettingValue(g_settingItems[i].section,g_settingItems[i].key,value);
    }
}
static void ChooseSettingColor(HWND hwnd,int index) {
    if(index<0||(size_t)index>=g_settingItems.size()||!g_settingItems[index].color)return;
    HWND edit=GetDlgItem(hwnd,SETTINGS_FIELD_BASE+index);if(!edit)return;
    TCHAR value[128]={};GetWindowText(edit,value,128);
    int r=0,g=0,b=0;_stscanf_s(value,_T("%d , %d , %d"),&r,&g,&b);
    COLORREF custom[16]={};CHOOSECOLOR cc={sizeof(cc)};cc.hwndOwner=hwnd;cc.rgbResult=RGB(r,g,b);cc.lpCustColors=custom;cc.Flags=CC_FULLOPEN|CC_RGBINIT;
    if(ChooseColor(&cc)){_stprintf_s(value,_T("%d, %d, %d"),GetRValue(cc.rgbResult),GetGValue(cc.rgbResult),GetBValue(cc.rgbResult));SetWindowText(edit,value);HWND swatch=GetDlgItem(hwnd,SETTINGS_FIELD_BASE+50+index);if(swatch)InvalidateRect(swatch,NULL,TRUE);}
}
static void ApplyAllSettings(HWND hwnd,bool commit) {
    SaveSettingsPage(hwnd);
    g_useMidiMapper=SendMessage(g_mapperCheck,BM_GETCHECK,0,0)==BST_CHECKED;
    if(!g_useMidiMapper){int row=(int)SendMessage(g_outputCombo,CB_GETCURSEL,0,0);if(row>=0)g_selectedMidiDevice=(UINT)SendMessage(g_outputCombo,CB_GETITEMDATA,row,0);}
    WriteSettingsValues(g_settingsDraft);
    OpenMidiOutput(hwnd);
    LoadColorPalette();LoadInterfaceColors();LoadInstrumentDisplaySettings();LoadKeyboardSettings();
    if(commit)SaveMidiOutputSettings();
    else WriteSettingsValues(g_settingsOriginal);
    DestroyBackBuffer();HWND owner=GetParent(hwnd);if(owner)InvalidateRect(owner,NULL,FALSE);
}
static void CancelSettings(HWND hwnd) {
    WriteSettingsValues(g_settingsOriginal);
    g_useMidiMapper=g_settingsOriginalUseMapper;g_selectedMidiDevice=g_settingsOriginalDevice;
    OpenMidiOutput(hwnd);
    LoadColorPalette();LoadInterfaceColors();LoadInstrumentDisplaySettings();LoadKeyboardSettings();
    DestroyBackBuffer();HWND owner=GetParent(hwnd);if(owner)InvalidateRect(owner,NULL,FALSE);
    ShowWindow(hwnd,SW_HIDE);
}
static LRESULT CALLBACK SettingsWindowProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp) {
    switch(msg) {
    case WM_CREATE: {
        g_settingsFont=CreateFont(13,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH|FF_DONTCARE,_T("Segoe UI"));
        INITCOMMONCONTROLSEX icc={sizeof(icc),ICC_TREEVIEW_CLASSES};InitCommonControlsEx(&icc);
        g_settingsTree=CreateWindowEx(WS_EX_CLIENTEDGE,WC_TREEVIEW,_T(""),WS_CHILD|WS_VISIBLE|TVS_HASLINES|TVS_LINESATROOT|TVS_HASBUTTONS|TVS_SHOWSELALWAYS,10,18,130,365,hwnd,(HMENU)110,NULL,NULL);
        if(g_settingsFont)SendMessage(g_settingsTree,WM_SETFONT,(WPARAM)g_settingsFont,TRUE);
        SendMessage(g_settingsTree,TVM_SETBKCOLOR,0,(LPARAM)GetSysColor(COLOR_WINDOW));
        SendMessage(g_settingsTree,TVM_SETTEXTCOLOR,0,(LPARAM)GetSysColor(COLOR_WINDOWTEXT));
        for(int i=0;i<8;++i) {
            TVINSERTSTRUCT t={};t.hParent=TVI_ROOT;t.hInsertAfter=TVI_LAST;t.item.mask=TVIF_TEXT|TVIF_PARAM;
            t.item.pszText=(LPTSTR)g_settingsPageNames[i];t.item.lParam=i;
            HTREEITEM item=(HTREEITEM)SendMessage(g_settingsTree,TVM_INSERTITEM,0,(LPARAM)&t);
            if(i==0)SendMessage(g_settingsTree,TVM_SELECTITEM,TVGN_CARET,(LPARAM)item);
        }
        g_mapperCheck=CreateWindowEx(0,_T("BUTTON"),_T("Use MIDI Mapper"),WS_CHILD|BS_AUTOCHECKBOX,145,55,170,23,hwnd,(HMENU)101,NULL,NULL);
        g_outputCombo=CreateWindowEx(WS_EX_CLIENTEDGE,_T("COMBOBOX"),_T(""),WS_CHILD|WS_VSCROLL|CBS_DROPDOWNLIST,305,55,221,160,hwnd,(HMENU)102,NULL,NULL);
        HWND midiLabel=CreateWindowEx(0,_T("STATIC"),_T("Output device"),WS_CHILD,305,32,200,20,hwnd,(HMENU)105,NULL,NULL);
        HWND presetLabel=CreateWindowEx(0,_T("STATIC"),_T("User interface presets"),WS_CHILD,145,135,220,20,hwnd,(HMENU)112,NULL,NULL);
        HWND presetSaveLabel=CreateWindowEx(0,_T("STATIC"),_T("Save current interface as"),WS_CHILD,145,178,155,20,hwnd,(HMENU)113,NULL,NULL);
        g_presetCombo=CreateWindowEx(WS_EX_CLIENTEDGE,_T("COMBOBOX"),_T(""),WS_CHILD|WS_VSCROLL|CBS_DROPDOWNLIST,305,135,221,150,hwnd,(HMENU)108,NULL,NULL);
        g_presetNameEdit=CreateWindowEx(WS_EX_CLIENTEDGE,_T("EDIT"),_T(""),WS_CHILD|ES_AUTOHSCROLL,305,175,135,23,hwnd,(HMENU)109,NULL,NULL);
        HWND savePreset=CreateWindowEx(0,_T("BUTTON"),_T("SAVE"),WS_CHILD|BS_PUSHBUTTON,448,175,78,23,hwnd,(HMENU)111,NULL,NULL);
        g_settingsScrollBar=CreateWindowEx(0,_T("SCROLLBAR"),_T(""),WS_CHILD|SBS_VERT,535,18,16,365,hwnd,(HMENU)106,NULL,NULL);
        HWND ok=CreateWindowEx(0,_T("BUTTON"),_T("OK"),WS_CHILD|WS_VISIBLE|BS_DEFPUSHBUTTON,300,393,68,27,hwnd,(HMENU)103,NULL,NULL);
        HWND cancel=CreateWindowEx(0,_T("BUTTON"),_T("Cancel"),WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,375,393,68,27,hwnd,(HMENU)104,NULL,NULL);
        HWND apply=CreateWindowEx(0,_T("BUTTON"),_T("Apply"),WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,450,393,68,27,hwnd,(HMENU)107,NULL,NULL);
        if(g_settingsFont){SendMessage(midiLabel,WM_SETFONT,(WPARAM)g_settingsFont,TRUE);SendMessage(presetLabel,WM_SETFONT,(WPARAM)g_settingsFont,TRUE);SendMessage(presetSaveLabel,WM_SETFONT,(WPARAM)g_settingsFont,TRUE);SendMessage(g_mapperCheck,WM_SETFONT,(WPARAM)g_settingsFont,TRUE);SendMessage(g_outputCombo,WM_SETFONT,(WPARAM)g_settingsFont,TRUE);SendMessage(g_presetCombo,WM_SETFONT,(WPARAM)g_settingsFont,TRUE);SendMessage(g_presetNameEdit,WM_SETFONT,(WPARAM)g_settingsFont,TRUE);SendMessage(savePreset,WM_SETFONT,(WPARAM)g_settingsFont,TRUE);SendMessage(ok,WM_SETFONT,(WPARAM)g_settingsFont,TRUE);SendMessage(cancel,WM_SETFONT,(WPARAM)g_settingsFont,TRUE);SendMessage(apply,WM_SETFONT,(WPARAM)g_settingsFont,TRUE);}
        SendMessage(g_mapperCheck,BM_SETCHECK,g_useMidiMapper?BST_CHECKED:BST_UNCHECKED,0);RefreshOutputCombo();RefreshUserPresetCombo();
        BuildSettingsPage(hwnd,0);
        return 0;
    }
    case WM_NOTIFY: {
        NMHDR* hdr=(NMHDR*)lp;
        if(hdr&&hdr->idFrom==110&&hdr->code==TVN_SELCHANGED) {
            NMTREEVIEW* tv=(NMTREEVIEW*)lp;SaveSettingsPage(hwnd);BuildSettingsPage(hwnd,(int)tv->itemNew.lParam);return 0;
        }
        break;
    }
    case WM_VSCROLL: {
        if((HWND)lp==g_settingsScrollBar) {
            SCROLLINFO si={sizeof(si),SIF_TRACKPOS};GetScrollInfo(g_settingsScrollBar,SB_CTL,&si);
            int pos=g_settingsScroll;
            switch(LOWORD(wp)){case SB_LINEUP:pos-=27;break;case SB_LINEDOWN:pos+=27;break;case SB_PAGEUP:pos-=270;break;case SB_PAGEDOWN:pos+=270;break;case SB_THUMBTRACK:case SB_THUMBPOSITION:pos=si.nTrackPos;break;case SB_TOP:pos=0;break;case SB_BOTTOM:pos=g_settingsMaxScroll;break;}
            if(pos<0)pos=0;if(pos>g_settingsMaxScroll)pos=g_settingsMaxScroll;
            int delta=g_settingsScroll-pos;g_settingsScroll=pos;
            for(int id=SETTINGS_FIELD_BASE;id<SETTINGS_FIELD_BASE+200;++id){HWND c=GetDlgItem(hwnd,id);if(c){RECT r;GetWindowRect(c,&r);MapWindowPoints(NULL,hwnd,(POINT*)&r,2);SetWindowPos(c,NULL,r.left,r.top+delta,0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);}}UpdateSettingsControlVisibility(hwnd);
            SCROLLINFO out={sizeof(out),SIF_POS};out.nPos=pos;SetScrollInfo(g_settingsScrollBar,SB_CTL,&out,TRUE);return 0;
        }
        break;
    }
    case WM_MOUSEWHEEL: {
        POINT pt={GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};ScreenToClient(hwnd,&pt);
        if(pt.x>=145&&pt.x<555&&g_settingsPage!=0){int pos=g_settingsScroll-(GET_WHEEL_DELTA_WPARAM(wp)/WHEEL_DELTA)*54;if(pos<0)pos=0;if(pos>g_settingsMaxScroll)pos=g_settingsMaxScroll;int delta=g_settingsScroll-pos;g_settingsScroll=pos;for(int id=SETTINGS_FIELD_BASE;id<SETTINGS_FIELD_BASE+200;++id){HWND c=GetDlgItem(hwnd,id);if(c){RECT r;GetWindowRect(c,&r);MapWindowPoints(NULL,hwnd,(POINT*)&r,2);SetWindowPos(c,NULL,r.left,r.top+delta,0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);}}UpdateSettingsControlVisibility(hwnd);SCROLLINFO si={sizeof(si),SIF_POS};si.nPos=pos;SetScrollInfo(g_settingsScrollBar,SB_CTL,&si,TRUE);return 0;}
        break;
    }
    case WM_COMMAND: {
        int id=LOWORD(wp);
        if(id>=SETTINGS_FIELD_BASE+50&&id<SETTINGS_FIELD_BASE+100){ChooseSettingColor(hwnd,id-SETTINGS_FIELD_BASE-50);return 0;}
        if(id==101&&HIWORD(wp)==BN_CLICKED){EnableWindow(g_outputCombo,SendMessage(g_mapperCheck,BM_GETCHECK,0,0)!=BST_CHECKED);return 0;}
        if(id==108&&HIWORD(wp)==CBN_SELCHANGE){int row=(int)SendMessage(g_presetCombo,CB_GETCURSEL,0,0);if(row>=0){TCHAR name[MAX_PATH]={};SendMessage(g_presetCombo,CB_GETLBTEXT,row,(LPARAM)name);LoadUserPreset(hwnd,name);}return 0;}
        if(id==111&&HIWORD(wp)==BN_CLICKED){SaveUserPreset(hwnd);return 0;}
        if(id==103){ApplyAllSettings(hwnd,true);ShowWindow(hwnd,SW_HIDE);return 0;}
        if(id==104){CancelSettings(hwnd);return 0;}
        if(id==107){ApplyAllSettings(hwnd,false);return 0;}
        break;
    }
    case WM_DRAWITEM: {
        DRAWITEMSTRUCT* dis=(DRAWITEMSTRUCT*)lp;
        if(dis && dis->CtlID>=SETTINGS_FIELD_BASE+50 && dis->CtlID<SETTINGS_FIELD_BASE+100) {
            int index=(int)dis->CtlID-SETTINGS_FIELD_BASE-50;
            COLORREF color=RGB(128,128,128);
            if(index>=0&&(size_t)index<g_settingItems.size()) {
                HWND edit=GetDlgItem(hwnd,SETTINGS_FIELD_BASE+index);TCHAR value[128]={};
                if(edit)GetWindowText(edit,value,128);
                int r=128,g=128,b=128;if(_stscanf_s(value,_T("%d , %d , %d"),&r,&g,&b)==3)color=RGB(r,g,b);
            }
            FillRect(dis->hDC,&dis->rcItem,GetSysColorBrush(COLOR_3DFACE));
            RECT sample=dis->rcItem;InflateRect(&sample,-4,-4);
            HBRUSH brush=CreateSolidBrush(color);FillRect(dis->hDC,&sample,brush);DeleteObject(brush);
            FrameRect(dis->hDC,&sample,(HBRUSH)GetStockObject(GRAY_BRUSH));
            if(dis->itemState&ODS_FOCUS)DrawFocusRect(dis->hDC,&dis->rcItem);
            return TRUE;
        }
        break;
    }
    case WM_CTLCOLORSTATIC: {
        HDC dc=(HDC)wp;SetTextColor(dc,GetSysColor(COLOR_WINDOWTEXT));SetBkColor(dc,GetSysColor(COLOR_3DFACE));SetBkMode(dc,TRANSPARENT);return (LRESULT)GetSysColorBrush(COLOR_3DFACE);
    }
    case WM_CTLCOLORBTN: {
        HDC dc=(HDC)wp;SetTextColor(dc,GetSysColor(COLOR_BTNTEXT));SetBkColor(dc,GetSysColor(COLOR_3DFACE));return (LRESULT)GetSysColorBrush(COLOR_3DFACE);
    }
    case WM_CTLCOLOREDIT: {
        HDC dc=(HDC)wp;SetTextColor(dc,GetSysColor(COLOR_WINDOWTEXT));SetBkColor(dc,GetSysColor(COLOR_WINDOW));return (LRESULT)GetSysColorBrush(COLOR_WINDOW);
    }
    case WM_ERASEBKGND: {
        HDC dc=(HDC)wp;RECT r;GetClientRect(hwnd,&r);FillRect(dc,&r,GetSysColorBrush(COLOR_3DFACE));return 1;
    }
    case WM_CLOSE:CancelSettings(hwnd);return 0;
    case WM_DESTROY:if(g_settingsFont){DeleteObject(g_settingsFont);g_settingsFont=NULL;}return 0;
    }
    return DefWindowProc(hwnd,msg,wp,lp);
}
static void ShowMidiOutputSettings(HWND owner) {
    if(g_settingsWnd && IsWindowVisible(g_settingsWnd)){CancelSettings(g_settingsWnd);return;}
    if(!g_settingsWnd)g_settingsWnd=CreateWindowEx(WS_EX_TOOLWINDOW,_T("MIDI_PIXEL_SETTINGS_WINDOW"),_T("MIDI PIXEL - Settings"),WS_POPUP|WS_CAPTION|WS_SYSMENU|WS_BORDER,CW_USEDEFAULT,CW_USEDEFAULT,570,470,owner,NULL,(HINSTANCE)GetWindowLongPtr(owner,GWLP_HINSTANCE),NULL);
    if(g_settingsWnd){BeginSettingsTransaction();RECT wr;GetWindowRect(owner,&wr);SetWindowPos(g_settingsWnd,HWND_TOP,wr.left+25,wr.top+25,570,470,SWP_SHOWWINDOW);SendMessage(g_mapperCheck,BM_SETCHECK,g_useMidiMapper?BST_CHECKED:BST_UNCHECKED,0);RefreshOutputCombo();EnableWindow(g_outputCombo,!g_useMidiMapper);RefreshUserPresetCombo();BuildSettingsPage(g_settingsWnd,g_settingsPage);ShowWindow(g_settingsWnd,SW_SHOW);SetFocus(g_settingsTree);UpdateWindow(g_settingsWnd);}
}

static void BuildSideFilePath(const TCHAR* fileName,TCHAR* path,DWORD size) {
 lstrcpyn(path,g_iniPath,(int)size);TCHAR* slash=_tcsrchr(path,_T('\\\\'));if(slash)*(slash+1)=0;_tcsncat_s(path,size,_T("infos\\\\"),_TRUNCATE);_tcsncat_s(path,size,fileName,_TRUNCATE);
}
static bool IsValidUtf8(const unsigned char* s,size_t n) {
 size_t i=0;
 while(i<n) {
  unsigned char c=s[i++];
  if(c<=0x7f)continue;
  if(c>=0xc2&&c<=0xdf) {
   if(i>=n||(s[i]&0xc0)!=0x80)return false;
   ++i;continue;
  }
  if(c>=0xe0&&c<=0xef) {
   if(i+1>=n)return false;
   unsigned char c1=s[i],c2=s[i+1];
   if((c1&0xc0)!=0x80||(c2&0xc0)!=0x80)return false;
   if(c==0xe0&&c1<0xa0)return false;
   if(c==0xed&&c1>=0xa0)return false;
   i+=2;continue;
  }
  if(c>=0xf0&&c<=0xf4) {
   if(i+2>=n)return false;
   unsigned char c1=s[i],c2=s[i+1],c3=s[i+2];
   if((c1&0xc0)!=0x80||(c2&0xc0)!=0x80||(c3&0xc0)!=0x80)return false;
   if(c==0xf0&&c1<0x90)return false;
   if(c==0xf4&&c1>=0x90)return false;
   i+=3;continue;
  }
  return false;
 }
 return true;
}
static void LoadSideText(const TCHAR* fileName,int resourceId) {
 g_infoText.clear();TCHAR path[MAX_PATH]={};BuildSideFilePath(fileName,path,MAX_PATH);FILE* f=NULL;
 std::vector<char> bytes;size_t got=0;
 if(_tfopen_s(&f,path,_T("rb"))==0&&f) {
  fseek(f,0,SEEK_END);long size=ftell(f);fseek(f,0,SEEK_SET);
  if(size>0&&size<=2*1024*1024){bytes.assign((size_t)size+1,0);got=fread(bytes.data(),1,(size_t)size,f);}
  fclose(f);
 } else {
  HRSRC resource=FindResource(NULL,MAKEINTRESOURCE(resourceId),RT_RCDATA);
  if(resource) {
   HGLOBAL loaded=LoadResource(NULL,resource);DWORD size=SizeofResource(NULL,resource);
   const char* data=loaded?(const char*)LockResource(loaded):NULL;
   if(data&&size>0&&size<=2*1024*1024){bytes.assign(data,data+size);bytes.push_back(0);got=size;}
  }
 }
 if(!got)return;
 size_t offset=(got>=3&&(unsigned char)bytes[0]==0xef&&(unsigned char)bytes[1]==0xbb&&(unsigned char)bytes[2]==0xbf)?3:0;
 const char* textBytes=bytes.data()+offset;size_t textSize=got-offset;
 UINT cp=IsValidUtf8((const unsigned char*)textBytes,textSize)?CP_UTF8:CP_ACP;
 if(textSize>(size_t)INT_MAX)return;
#ifdef UNICODE
 int n=MultiByteToWideChar(cp,0,textBytes,(int)textSize,NULL,0);
 if(n>0){g_infoText.resize((size_t)n+1);MultiByteToWideChar(cp,0,textBytes,(int)textSize,g_infoText.data(),n);g_infoText[n]=0;}
#else
 int wn=MultiByteToWideChar(cp,0,textBytes,(int)textSize,NULL,0);
 if(wn>0){
  std::vector<WCHAR>w((size_t)wn+1,0);
  MultiByteToWideChar(cp,0,textBytes,(int)textSize,w.data(),wn);
  int n=WideCharToMultiByte(CP_ACP,0,w.data(),wn,NULL,0,NULL,NULL);
  if(n>0){g_infoText.resize((size_t)n+1);WideCharToMultiByte(CP_ACP,0,w.data(),wn,g_infoText.data(),n,NULL,NULL);g_infoText[n]=0;}
 }
#endif
}
static UINT AuthorsGifFrameDelay(UINT index) {
    if(index<g_gifFrameDelaysMs.size())return g_gifFrameDelaysMs[index];
    return 100;
}
static void CloseAuthorsGif(){if(g_infoWnd)KillTimer(g_infoWnd,2);delete g_authorsGif;g_authorsGif=NULL;if(g_authorsGifStream){g_authorsGifStream->Release();g_authorsGifStream=NULL;}g_gifFrameCount=0;g_gifFrameIndex=0;g_gifFrameDelaysMs.clear();}
static void LoadAuthorsGif(HWND hwnd) {
 CloseAuthorsGif();TCHAR path[MAX_PATH]={};BuildSideFilePath(_T("auteurs.GIF"),path,MAX_PATH);
#ifdef UNICODE
 const WCHAR* wp=path;
#else
 WCHAR wp[MAX_PATH]={};MultiByteToWideChar(CP_ACP,0,path,-1,wp,MAX_PATH);
#endif
 DWORD attr=GetFileAttributes(path);
  if(attr!=INVALID_FILE_ATTRIBUTES && !(attr&FILE_ATTRIBUTE_DIRECTORY)) {
   g_authorsGif=Gdiplus::Image::FromFile(wp,FALSE);
  } else {
   HRSRC resource=FindResource(NULL,MAKEINTRESOURCE(IDR_AUTHORS_GIF),RT_RCDATA);
   if(resource) {
    HGLOBAL loaded=LoadResource(NULL,resource);DWORD size=SizeofResource(NULL,resource);
    const void* data=loaded?LockResource(loaded):NULL;
    if(data&&size) {
     HGLOBAL memory=GlobalAlloc(GMEM_MOVEABLE,size);
     if(memory) {
      void* dest=GlobalLock(memory);
      if(dest){memcpy(dest,data,size);GlobalUnlock(memory);if(CreateStreamOnHGlobal(memory,TRUE,&g_authorsGifStream)==S_OK)g_authorsGif=new Gdiplus::Bitmap(g_authorsGifStream,FALSE);else GlobalFree(memory);}
      else GlobalFree(memory);
     }
    }
   }
  }
  if(!g_authorsGif||g_authorsGif->GetLastStatus()!=Gdiplus::Ok){delete g_authorsGif;g_authorsGif=NULL;if(g_authorsGifStream){g_authorsGifStream->Release();g_authorsGifStream=NULL;}return;}
 UINT n=g_authorsGif->GetFrameDimensionsCount();if(!n)return;std::vector<GUID> ids(n);g_authorsGif->GetFrameDimensionsList(ids.data(),n);
 for(UINT i=0;i<n;++i)if(ids[i]==Gdiplus::FrameDimensionTime){g_gifFrameDimension=ids[i];break;}
 g_gifFrameCount=g_authorsGif->GetFrameCount(&g_gifFrameDimension);
  g_gifFrameDelaysMs.assign(g_gifFrameCount,100);
  UINT propertySize=g_authorsGif->GetPropertyItemSize(0x5100);
  if(propertySize>0) {
   std::vector<BYTE> propertyBuffer(propertySize);
   if(g_authorsGif->GetPropertyItem(0x5100,propertySize,(Gdiplus::PropertyItem*)propertyBuffer.data())==Gdiplus::Ok) {
    Gdiplus::PropertyItem* item=(Gdiplus::PropertyItem*)propertyBuffer.data();
    ULONG* delays=(ULONG*)item->value;
    UINT count=item->length/(UINT)sizeof(ULONG);
    for(UINT i=0;i<g_gifFrameCount&&i<count;++i) {
     UINT delayMs=(UINT)delays[i]*10;
     if(delayMs<10)delayMs=10;
     g_gifFrameDelaysMs[i]=delayMs;
    }
   }
  }
  if(g_gifFrameCount>1)SetTimer(hwnd,2,AuthorsGifFrameDelay(0),NULL);
}
static void ShowSideContent(HWND owner,int content) {
  if(g_infoWnd && IsWindowVisible(g_infoWnd) && g_infoContent==content){CloseAuthorsGif();ShowWindow(g_infoWnd,SW_HIDE);return;}
  if(!g_infoWnd){RECT wr;GetWindowRect(owner,&wr);int ix=wr.right;if(ix+g_infoWindowWidth>GetSystemMetrics(SM_CXSCREEN))ix=wr.left-g_infoWindowWidth;
  g_infoWnd=CreateWindowEx(WS_EX_TOOLWINDOW,_T("MIDI_PIXEL_INFO_WINDOW"),_T(""),WS_POPUP|WS_BORDER,ix,wr.top,g_infoWindowWidth,wr.bottom-wr.top,owner,NULL,(HINSTANCE)GetWindowLongPtr(owner,GWLP_HINSTANCE),NULL);}
 if(!g_infoWnd)return;CloseAuthorsGif();g_infoContent=content;g_infoScroll=0;
 if(content==1)LoadSideText(_T("MIDIPIXELS.TXT"),IDR_MIDIPIXELS_TEXT);else if(content==2)LoadSideText(_T("history.TXT"),IDR_HISTORY_TEXT);else if(content==3){
  LoadAuthorsGif(g_infoWnd);LoadSideText(_T("auteurs.txt"),IDR_AUTHORS_TEXT);
  if(g_infoText.empty()) {
   const TCHAR fallback[]=
    _T("MIDIPIXELS\r\n")
    _T("Created through vibe-coding by Claude-Samuel Levine, late November 2026, in Etretat.\r\n")
    _T("Website: www.cslevine.com\r\n\r\n")
    _T("C++ source generated by ChatGPT (Lia).");
   g_infoText.assign(fallback,fallback+_tcslen(fallback));
  }
 }
 InvalidateRect(g_infoWnd,NULL,TRUE);ShowWindow(g_infoWnd,SW_SHOWNOACTIVATE);UpdateWindow(g_infoWnd);
}

static void DrawJustifiedLine(HDC dc,const TCHAR* line,int length,const RECT& area,int y,bool justify) {
    if(length<=0)return;
    SIZE extent={};GetTextExtentPoint32(dc,line,length,&extent);
    int spaces=0;for(int i=0;i<length;++i)if(line[i]==_T(' '))++spaces;
    if(justify&&spaces>0&&extent.cx<area.right-area.left)
        SetTextJustification(dc,(area.right-area.left)-extent.cx,spaces);
    else SetTextJustification(dc,0,0);
    TextOut(dc,area.left,y,line,length);
    SetTextJustification(dc,0,0);
}
static int DrawJustifiedText(HDC dc,const TCHAR* text,const RECT& area,int lineHeight) {
    if(!text||!lineHeight)return 0;
    TEXTMETRIC tm={};GetTextMetrics(dc,&tm);
    int charWidth=tm.tmAveCharWidth>0?tm.tmAveCharWidth:8;
    int y=area.top;
    const TCHAR* p=text;
    while(*p&&y<area.bottom) {
        const TCHAR* paragraphStart=p;
        while(*p&&*p!=_T('\r')&&*p!=_T('\n'))++p;
        std::basic_string<TCHAR> paragraph(paragraphStart,p);
        while(!paragraph.empty()&&(paragraph.back()==_T(' ')||paragraph.back()==_T('\t')))paragraph.pop_back();
        size_t first=0;
        int indentColumns=0;
        while(first<paragraph.size()&&(paragraph[first]==_T(' ')||paragraph[first]==_T('\t'))) {
            if(paragraph[first]==_T('\t'))indentColumns=((indentColumns/4)+1)*4;
            else ++indentColumns;
            ++first;
        }
        if(first==paragraph.size()) {
            y+=lineHeight+3;
        } else {
            RECT paragraphArea=area;
            paragraphArea.left+=indentColumns*charWidth;
            if(paragraphArea.left>=paragraphArea.right-charWidth)paragraphArea.left=paragraphArea.right-charWidth;
            std::vector<std::basic_string<TCHAR>> words;
            size_t pos=first;
            while(pos<paragraph.size()) {
                while(pos<paragraph.size()&&(paragraph[pos]==_T(' ')||paragraph[pos]==_T('\t')))++pos;
                size_t wordStart=pos;
                while(pos<paragraph.size()&&paragraph[pos]!=_T(' ')&&paragraph[pos]!=_T('\t'))++pos;
                if(pos>wordStart)words.push_back(paragraph.substr(wordStart,pos-wordStart));
            }
            std::basic_string<TCHAR> line;
            for(size_t i=0;i<words.size();++i) {
                std::basic_string<TCHAR> candidate=line.empty()?words[i]:line+_T(" ")+words[i];
                SIZE extent={};GetTextExtentPoint32(dc,candidate.c_str(),(int)candidate.size(),&extent);
                if(!line.empty()&&extent.cx>paragraphArea.right-paragraphArea.left) {
                    DrawJustifiedLine(dc,line.c_str(),(int)line.size(),paragraphArea,y,true);
                    y+=lineHeight;line=words[i];
                } else line.swap(candidate);
            }
            if(!line.empty()&&y<area.bottom) {
                DrawJustifiedLine(dc,line.c_str(),(int)line.size(),paragraphArea,y,false);
                y+=lineHeight+3;
            }
        }
        if(*p==_T('\r')){++p;if(*p==_T('\n'))++p;}
        else if(*p==_T('\n'))++p;
    }
    return y-area.top;
}
static HFONT CreateDocumentFont(int size) {
    return CreateFont(size,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,FIXED_PITCH|FF_MODERN,_T("Courier New"));
}
static LRESULT CALLBACK InfoWindowProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp) {
    switch(msg) {
    case WM_ERASEBKGND: return 1;
    case WM_TIMER: {if(wp==2&&g_authorsGif&&g_gifFrameCount>1){g_gifFrameIndex=(g_gifFrameIndex+1)%g_gifFrameCount;/* Keep GDI+ GIF frame composition/disposal semantics: transparent pixels may reveal preceding frames. */g_authorsGif->SelectActiveFrame(&g_gifFrameDimension,g_gifFrameIndex);SetTimer(hwnd,2,AuthorsGifFrameDelay(g_gifFrameIndex),NULL);RECT imageRect;GetClientRect(hwnd,&imageRect);imageRect.left=10;imageRect.top=43;imageRect.bottom=43+(imageRect.bottom-55)*2/5;imageRect.right-=10;InvalidateRect(hwnd,&imageRect,FALSE);return 0;}break;}
    case WM_MOUSEWHEEL: {
        RECT client; GetClientRect(hwnd,&client);
        int maxScroll=(int)(g_infoText.size()*18)-(client.bottom-48);
        if(g_infoContent==0) {
            size_t chars=0;
            for(size_t i=0;i<g_midiText.size();++i)
                if(g_midiText[i].label=="Text"||g_midiText[i].label=="Lyric"||g_midiText[i].label=="Cue")chars+=g_midiText[i].text.size();
            maxScroll=(int)(chars/38)*14+100-(client.bottom-48);
        }
        if(maxScroll<0)maxScroll=0;
        g_infoScroll-=GET_WHEEL_DELTA_WPARAM(wp)/WHEEL_DELTA*57;
        if(g_infoScroll<0)g_infoScroll=0;if(g_infoScroll>maxScroll)g_infoScroll=maxScroll;
        if(g_infoContent==3) {
            RECT textRect;GetClientRect(hwnd,&textRect);
            textRect.top=43+(textRect.bottom-55)*2/5+14;
            textRect.left=14;textRect.right-=14;textRect.bottom-=12;
            InvalidateRect(hwnd,&textRect,FALSE);
        } else InvalidateRect(hwnd,NULL,FALSE);
        return 0;
    }
    case WM_LBUTTONDOWN: {
        RECT r; GetClientRect(hwnd,&r);
        if(LOWORD(lp)>=r.right-38 && HIWORD(lp)<30){CloseAuthorsGif();ShowWindow(hwnd,SW_HIDE);return 0;}
        break;
    }
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC dc=BeginPaint(hwnd,&ps); RECT r; GetClientRect(hwnd,&r);
        FillRectColor(dc,r,g_uiBackground);
        const TCHAR* panelTitle=g_infoContent==1?_T("MIDIPIXELS"):g_infoContent==2?_T("HISTORY"):g_infoContent==3?_T("AUTHORS"):_T("MIDI INFO");
        Txt(dc,14,10,panelTitle,RGB(235,235,242),12,FW_SEMIBOLD);
        Txt(dc,r.right-25,8,_T("X"),RGB(235,235,242),14,FW_BOLD);
        HPEN pen=CreatePen(PS_SOLID,1,g_uiLines); HPEN old=(HPEN)SelectObject(dc,pen);
        MoveToEx(dc,10,31,NULL); LineTo(dc,r.right-10,31); SelectObject(dc,old); DeleteObject(pen);
        if(g_infoContent==3){
            int gifBottom=43+(r.bottom-55)*2/5;
            RECT imageRect={10,43,r.right-10,gifBottom};
            RECT textRect={14,gifBottom+14,r.right-14,r.bottom-12};
            if(g_authorsGif){
                Gdiplus::Graphics gr(dc);gr.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
                UINT iw=g_authorsGif->GetWidth(),ih=g_authorsGif->GetHeight();
                if(iw&&ih&&imageRect.right>imageRect.left&&imageRect.bottom>imageRect.top){
                    double z=(double)(imageRect.right-imageRect.left-8)/iw;
                    double zh=(double)(imageRect.bottom-imageRect.top-8)/ih;
                    if(zh<z)z=zh;
                    int dw=(int)(iw*z),dh=(int)(ih*z);
                    gr.DrawImage(g_authorsGif,(r.right-dw)/2,(imageRect.top+imageRect.bottom-dh)/2,dw,dh);
                }
            } else Txt(dc,14,48,_T("Place auteurs.GIF in the infos folder"),RGB(205,210,225),10);
            HPEN ap=CreatePen(PS_SOLID,1,g_uiLines);HPEN ao=(HPEN)SelectObject(dc,ap);
            MoveToEx(dc,10,gifBottom,NULL);LineTo(dc,r.right-10,gifBottom);
            SelectObject(dc,ao);DeleteObject(ap);
            if(g_infoText.empty())Txt(dc,14,textRect.top,_T("auteurs.txt not found in the infos folder."),RGB(205,210,225),10);
            else {
                RECT tr=textRect;tr.top-=g_infoScroll;
                SetTextColor(dc,RGB(225,225,232));SetBkMode(dc,TRANSPARENT);
                int clipState=SaveDC(dc);
                IntersectClipRect(dc,textRect.left,textRect.top,textRect.right,textRect.bottom);
                HFONT authorFont=CreateDocumentFont(g_textesFontSize);
                HFONT oldAuthorFont=(HFONT)SelectObject(dc,authorFont);
                TEXTMETRIC tm={};GetTextMetrics(dc,&tm);
                DrawJustifiedText(dc,g_infoText.data(),tr,tm.tmHeight+2);
                SelectObject(dc,oldAuthorFont);DeleteObject(authorFont);
                RestoreDC(dc,clipState);
            }
            EndPaint(hwnd,&ps);return 0;
        }
        if(g_infoContent==1||g_infoContent==2){
            if(g_infoText.empty())Txt(dc,14,48,_T("Text file not found in the infos folder."),RGB(205,210,225),10);
            else {
                RECT tr={14,43-g_infoScroll,r.right-14,r.bottom-12};
                SetTextColor(dc,RGB(225,225,232));SetBkMode(dc,TRANSPARENT);
                int clipState=SaveDC(dc);IntersectClipRect(dc,14,43,r.right-14,r.bottom-12);
                HFONT docFont=CreateDocumentFont(g_textesFontSize);HFONT oldDocFont=(HFONT)SelectObject(dc,docFont);
                TEXTMETRIC tm={};GetTextMetrics(dc,&tm);
                DrawJustifiedText(dc,g_infoText.data(),tr,tm.tmHeight+2);
                SelectObject(dc,oldDocFont);DeleteObject(docFont);RestoreDC(dc,clipState);
            }
            EndPaint(hwnd,&ps);return 0;
        }
        int y=43;
        const char* labels[3]={"Text","Lyric","Cue"};
        const TCHAR* headings[3]={_T("TEXT"),_T("0x05  LYRICS"),_T("0x07  CUE POINT")};
        for(int section=0;section<3;++section) {
            bool hasItems=false;
            for(size_t i=0;i<g_midiText.size();++i)if(g_midiText[i].label==labels[section]){hasItems=true;break;}
            if(!hasItems)continue;
            Txt(dc,14,y-g_infoScroll,headings[section],RGB(160,170,195),9,FW_BOLD); y+=18;
            for(size_t i=0;i<g_midiText.size();++i)if(g_midiText[i].label==labels[section]) {
                TCHAR buf[4096]={};
#ifdef UNICODE
                MultiByteToWideChar(CP_ACP,0,g_midiText[i].text.c_str(),-1,buf,4096);
#else
                lstrcpynA(buf,g_midiText[i].text.c_str(),4096);
#endif
                RECT draw={14,y-g_infoScroll,r.right-14,r.bottom-12};
                SetTextColor(dc,RGB(225,225,232));SetBkMode(dc,TRANSPARENT);
                HFONT infoFont=CreateDocumentFont(g_textesFontSize);HFONT oldInfoFont=(HFONT)SelectObject(dc,infoFont);
                TEXTMETRIC tm={};GetTextMetrics(dc,&tm);
                int clipState=SaveDC(dc);IntersectClipRect(dc,14,43,r.right-14,r.bottom-12);
                int used=DrawJustifiedText(dc,buf,draw,tm.tmHeight+2);
                RestoreDC(dc,clipState);SelectObject(dc,oldInfoFont);DeleteObject(infoFont);
                y+=used+7;
            }
            y+=5;
        }
        EndPaint(hwnd,&ps); return 0;
    }
    case WM_CLOSE: CloseAuthorsGif();ShowWindow(hwnd,SW_HIDE); return 0;
    }
    return DefWindowProc(hwnd,msg,wp,lp);
}
static LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_PAINT: Paint(hwnd); return 0;
    case WM_SIZE:
        DestroyBackBuffer(); InvalidateRect(hwnd,NULL,FALSE);
        if(g_infoWnd) {
            if(IsIconic(hwnd))ShowWindow(g_infoWnd,SW_HIDE);
            else {RECT wr;GetWindowRect(hwnd,&wr);int ix=wr.right;if(ix+g_infoWindowWidth>GetSystemMetrics(SM_CXSCREEN))ix=wr.left-g_infoWindowWidth;SetWindowPos(g_infoWnd,NULL,ix,wr.top,g_infoWindowWidth,wr.bottom-wr.top,SWP_NOZORDER|SWP_NOACTIVATE);}
        }
        return 0;
    case WM_MOVE:
        if(g_infoWnd && IsWindowVisible(g_infoWnd)){RECT wr;GetWindowRect(hwnd,&wr);int ix=wr.right;if(ix+g_infoWindowWidth>GetSystemMetrics(SM_CXSCREEN))ix=wr.left-g_infoWindowWidth;SetWindowPos(g_infoWnd,NULL,ix,wr.top,g_infoWindowWidth,wr.bottom-wr.top,SWP_NOZORDER|SWP_NOACTIVATE);}
        return 0;
    case WM_TIMER: if(wp==1)AdvancePlayback(hwnd); return 0;
    case WM_SETCURSOR: {
        if(LOWORD(lp)==HTCLIENT) {
            POINT pt;GetCursorPos(&pt);ScreenToClient(hwnd,&pt);
            RECT client;GetClientRect(hwnd,&client);
            const int controlsY=g_miniMode?g_progressHeight+9:client.bottom-g_footerHeight+g_progressHeight+9;
            int loadX=0,infoX=0; LoadInfoPositionsForWindow(hwnd,client.right,g_buttonsFontSize,loadX,infoX);
            int stopX=0,pauseX=0,playX=0; RightTransportPositionsForWindow(hwnd,client.right,g_buttonsFontSize,stopX,pauseX,playX);
            RECT hit=TextHitRect(hwnd,loadX,controlsY,_T("LOAD"),g_buttonsFontSize,FW_SEMIBOLD);
            bool hand=PointInRect(hit,pt.x,pt.y);
            hit=TextHitRect(hwnd,infoX,controlsY,_T("INFO"),g_buttonsFontSize,FW_SEMIBOLD);hand=hand||PointInRect(hit,pt.x,pt.y);
            hit=TextHitRect(hwnd,stopX,controlsY,_T("STOP"),g_buttonsFontSize,FW_SEMIBOLD);hand=hand||PointInRect(hit,pt.x,pt.y);
            hit=TextHitRect(hwnd,pauseX,controlsY,_T("PAUSE"),g_buttonsFontSize,FW_SEMIBOLD);hand=hand||PointInRect(hit,pt.x,pt.y);
            hit=TextHitRect(hwnd,playX,controlsY,_T("PLAY"),g_buttonsFontSize,FW_SEMIBOLD);hand=hand||PointInRect(hit,pt.x,pt.y);
            hit=TextHitRect(hwnd,40,controlsY,_T("SETTINGS"),g_buttonsFontSize);hand=hand||PointInRect(hit,pt.x,pt.y);
            if(!g_miniMode){hit=ModeLabelHitRect(hwnd,client.bottom);hand=hand||PointInRect(hit,pt.x,pt.y);}
            if(hand){SetCursor(LoadCursor(NULL,IDC_HAND));return TRUE;}
        }
        break;
    }
    case WM_MOUSEMOVE: {
        TRACKMOUSEEVENT tme={sizeof(tme),TME_LEAVE,hwnd,0};
        TrackMouseEvent(&tme);
        RECT client;GetClientRect(hwnd,&client);
        bool over=(!g_miniMode && HIWORD(lp)<27 && LOWORD(lp)>=client.right-120);
        if(over!=g_windowButtonsHover) {
            g_windowButtonsHover=over;
            RECT topStrip={client.right-125,0,client.right,30};
            InvalidateRect(hwnd,&topStrip,FALSE);
        }
        return 0;
    }
    case WM_MOUSELEAVE: {
        if(g_windowButtonsHover) {
            g_windowButtonsHover=false;
            RECT client;GetClientRect(hwnd,&client);
            RECT topStrip={client.right-125,0,client.right,30};
            InvalidateRect(hwnd,&topStrip,FALSE);
        }
        return 0;
    }
    case WM_DROPFILES: {
        HDROP drop=(HDROP)wp; TCHAR path[MAX_PATH]={};
        if(DragQueryFile(drop,0,path,MAX_PATH))OpenMidiPath(hwnd,path,true);
        DragFinish(drop); return 0;
    }
    case WM_LBUTTONDOWN: {
        RECT client; GetClientRect(hwnd, &client);
        if(g_miniMode){
            int x=LOWORD(lp),y=HIWORD(lp),controlsY=g_progressHeight+9;
            if(g_loaded&&y>=0&&y<g_progressHeight){SeekPlayback(hwnd,x);return 0;}
            int miniTop=MiniScreenTop();
            RECT miniHit={MINI_SCREEN_X,miniTop,MINI_SCREEN_X+MINI_SCREEN_W,miniTop+MINI_SCREEN_H};
            if(x>=miniHit.left&&x<miniHit.right&&y>=miniHit.top&&y<miniHit.bottom){ToggleMiniMode(hwnd);return 0;}
            RECT settingsHit=TextHitRect(hwnd,40,controlsY,_T("SETTINGS"),g_buttonsFontSize);
            int loadX=0,infoX=0; LoadInfoPositionsForWindow(hwnd,client.right,g_buttonsFontSize,loadX,infoX);
            int stopX=0,pauseX=0,playX=0; RightTransportPositionsForWindow(hwnd,client.right,g_buttonsFontSize,stopX,pauseX,playX);
            RECT loadHit=TextHitRect(hwnd,loadX,controlsY,_T("LOAD"),g_buttonsFontSize,FW_SEMIBOLD);
            RECT infoHit=TextHitRect(hwnd,infoX,controlsY,_T("INFO"),g_buttonsFontSize,FW_SEMIBOLD);
            RECT stopHit=TextHitRect(hwnd,stopX,controlsY,_T("STOP"),g_buttonsFontSize,FW_SEMIBOLD);
            RECT pauseHit=TextHitRect(hwnd,pauseX,controlsY,_T("PAUSE"),g_buttonsFontSize,FW_SEMIBOLD);
            RECT playHit=TextHitRect(hwnd,playX,controlsY,_T("PLAY"),g_buttonsFontSize,FW_SEMIBOLD);
            if(PointInRect(playHit,x,y)){StartPlayback();InvalidateDynamic(hwnd);return 0;}
            if(PointInRect(pauseHit,x,y)){PausePlayback();InvalidateDynamic(hwnd);return 0;}
            if(PointInRect(stopHit,x,y)){StopPlayback();InvalidateDynamic(hwnd);return 0;}
            if(PointInRect(settingsHit,x,y)){ShowMidiOutputSettings(hwnd);return 0;}
            if(PointInRect(loadHit,x,y)){LoadDialog(hwnd);return 0;}
            if(PointInRect(infoHit,x,y)){ShowSideContent(hwnd,0);return 0;}
            RECT appHit=FooterLabelHitRect(hwnd,client.right,client.bottom,0);
            RECT versionHit=FooterLabelHitRect(hwnd,client.right,client.bottom,1);
            RECT authorsHit=FooterLabelHitRect(hwnd,client.right,client.bottom,2);
            if(PointInRect(appHit,x,y)){ShowSideContent(hwnd,1);return 0;}
            if(PointInRect(versionHit,x,y)){ShowSideContent(hwnd,2);return 0;}
            if(PointInRect(authorsHit,x,y)){ShowSideContent(hwnd,3);return 0;}
            ReleaseCapture();SendMessage(hwnd,WM_NCLBUTTONDOWN,HTCAPTION,0);return 0;
        }
        int x = LOWORD(lp), y = HIWORD(lp), barY = client.bottom - g_footerHeight;
        if (g_loaded && y >= barY && y < barY + g_progressHeight) {
            SeekPlayback(hwnd, x);
            return 0;
        }
        if(y>=4&&y<24){
            const int buttonW=21,buttonGap=3,closeX=client.right-27,maxX=closeX-buttonW-buttonGap,minX=maxX-buttonW-buttonGap,miniX=minX-buttonW-buttonGap;
            if(x>=miniX&&x<miniX+buttonW){ToggleMiniMode(hwnd);return 0;}
            if(x>=closeX&&x<closeX+buttonW){SendMessage(hwnd,WM_CLOSE,0,0);return 0;}
            if(x>=maxX&&x<maxX+buttonW){ToggleFullscreen(hwnd);return 0;}
            if(x>=minX&&x<minX+buttonW){ShowWindow(hwnd,SW_MINIMIZE);return 0;}
        }
        if (y >= barY + g_progressHeight) {
            const int controlsY=barY+g_progressHeight+9;
            RECT settingsHit=TextHitRect(hwnd,40,controlsY,_T("SETTINGS"),g_buttonsFontSize);
            RECT modeHit=ModeLabelHitRect(hwnd,client.bottom);
            RECT appHit=FooterLabelHitRect(hwnd,client.right,client.bottom,0);
            RECT versionHit=FooterLabelHitRect(hwnd,client.right,client.bottom,1);
            RECT authorsHit=FooterLabelHitRect(hwnd,client.right,client.bottom,2);
            int loadX=0,infoX=0; LoadInfoPositionsForWindow(hwnd,client.right,g_buttonsFontSize,loadX,infoX);
            int stopX=0,pauseX=0,playX=0; RightTransportPositionsForWindow(hwnd,client.right,g_buttonsFontSize,stopX,pauseX,playX);
            RECT loadHit=TextHitRect(hwnd,loadX,controlsY,_T("LOAD"),g_buttonsFontSize,FW_SEMIBOLD);
            RECT infoHit=TextHitRect(hwnd,infoX,controlsY,_T("INFO"),g_buttonsFontSize,FW_SEMIBOLD);
            RECT stopHit=TextHitRect(hwnd,stopX,controlsY,_T("STOP"),g_buttonsFontSize,FW_SEMIBOLD);
            RECT pauseHit=TextHitRect(hwnd,pauseX,controlsY,_T("PAUSE"),g_buttonsFontSize,FW_SEMIBOLD);
            RECT playHit=TextHitRect(hwnd,playX,controlsY,_T("PLAY"),g_buttonsFontSize,FW_SEMIBOLD);
            bool handled=false;
            if(PointInRect(playHit,x,y)){StartPlayback();handled=true;}
            else if(PointInRect(pauseHit,x,y)){PausePlayback();handled=true;}
            else if(PointInRect(stopHit,x,y)){StopPlayback();handled=true;}
            else if(PointInRect(modeHit,x,y)){g_trackMode=!g_trackMode;SaveInstrumentDisplaySettings();DestroyBackBuffer();InvalidateRect(hwnd,NULL,FALSE);InvalidateDynamic(hwnd);handled=true;}
            else if(PointInRect(settingsHit,x,y)){ShowMidiOutputSettings(hwnd);handled=true;}
            else if(PointInRect(loadHit,x,y)){LoadDialog(hwnd);handled=true;}
            else if(PointInRect(infoHit,x,y)){ShowSideContent(hwnd,0);handled=true;}
            else if(PointInRect(appHit,x,y)){ShowSideContent(hwnd,1);handled=true;}
            else if(PointInRect(versionHit,x,y)){ShowSideContent(hwnd,2);handled=true;}
            else if(PointInRect(authorsHit,x,y)){ShowSideContent(hwnd,3);handled=true;}
            if(!handled){ReleaseCapture();SendMessage(hwnd,WM_NCLBUTTONDOWN,HTCAPTION,0);}
            InvalidateDynamic(hwnd);
        }
        return 0;
    }
    case WM_CHAR:
        if(g_keyMidiPanicByChar && wp=='!') { MidiPanic(); InvalidateDynamic(hwnd); return 0; }
        break;
    case WM_KEYDOWN:
        for(int i=0;i<9;++i)if(IsConfiguredKey(wp,lp,g_keyPresets[i]) && LoadUserPresetShortcut(hwnd,i)){InvalidateDynamic(hwnd);return 0;}
        if(IsConfiguredKey(wp,lp,g_keyPlay)){StartPlayback();InvalidateDynamic(hwnd);return 0;}
        if(IsConfiguredKey(wp,lp,g_keyStop)) {
            if(g_playing) { g_playing=false; g_lastMs=0; AllNotesOff(); g_numpadZeroPaused=true; }
            else if(g_numpadZeroPaused) { StopPlayback(); g_numpadZeroPaused=false; }
            else g_numpadZeroPaused=true;
            InvalidateDynamic(hwnd); return 0;
        }
        if(IsConfiguredKey(wp,lp,g_keyMarkerNext)){SeekMarker(hwnd,1);return 0;}
        if(IsConfiguredKey(wp,lp,g_keyMarkerPrevious)){SeekMarker(hwnd,-1);return 0;}
        if(!g_keyMidiPanicByChar && IsConfiguredKey(wp,lp,g_keyMidiPanic)){MidiPanic();InvalidateDynamic(hwnd);return 0;}
        if(IsConfiguredKey(wp,lp,g_keyMiniMode)){ToggleMiniMode(hwnd);return 0;}
        if(IsConfiguredKey(wp,lp,g_keySettings)){ShowMidiOutputSettings(hwnd);return 0;}
        if(IsConfiguredKey(wp,lp,g_keyDisplayMode)){g_trackMode=!g_trackMode;SaveInstrumentDisplaySettings();DestroyBackBuffer();InvalidateRect(hwnd,NULL,FALSE);InvalidateDynamic(hwnd);return 0;}
        if(IsConfiguredKey(wp,lp,g_keyFullscreen)){ToggleFullscreen(hwnd);return 0;}
        if(IsConfiguredKey(wp,lp,g_keyClose)){SendMessage(hwnd,WM_CLOSE,0,0);return 0;}
        if(IsConfiguredKey(wp,lp,g_keyInfos)){ShowSideContent(hwnd,0);return 0;}
        if(IsConfiguredKey(wp,lp,g_keyPlayPause)) {
            if(g_playing){g_playing=false;g_lastMs=0;AllNotesOff();}
            else StartPlayback();
            InvalidateDynamic(hwnd);return 0;
        }
        if(IsConfiguredKey(wp,lp,g_keyLeft)){SeekRelative(hwnd,-1);return 0;}
        if(IsConfiguredKey(wp,lp,g_keyRight)){SeekRelative(hwnd,1);return 0;}
        if(IsConfiguredKey(wp,lp,g_keyVolumeUp)){AdjustMidiVolume(1);return 0;}
        if(IsConfiguredKey(wp,lp,g_keyVolumeDown)){AdjustMidiVolume(-1);return 0;}
        break;
    case WM_CLOSE: KillTimer(hwnd,1);if(g_infoWnd)CloseAuthorsGif();SaveInstrumentDisplaySettings();SaveWindow(hwnd);if(g_settingsWnd)DestroyWindow(g_settingsWnd);if(g_infoWnd)DestroyWindow(g_infoWnd);CloseMidiOutput();DestroyBackBuffer();DestroyWindow(hwnd);return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProc(hwnd, msg, wp, lp);
}
// Keep a saved window rectangle usable when the primary display resolution changes.
// External-monitor placement is intentionally not handled here.
static void FitStartupWindowToWorkArea(int& x,int& y,int& w,int& h) {
    RECT work={};
    if(!SystemParametersInfo(SPI_GETWORKAREA,0,&work,0)) return;
    const int areaW=work.right-work.left;
    const int areaH=work.bottom-work.top;
    if(areaW<1||areaH<1) return;
    if(w>areaW-2) w=areaW-2;
    if(h>areaH-2) h=areaH-2;
    if(x<work.left || x+w>work.right) x=work.left+1;
    if(y<work.top || y+h>work.bottom) y=work.top+1;
    if(x+w>work.right) w=work.right-x-1;
    if(y+h>work.bottom) h=work.bottom-y-1;
    if(w<1) w=1;
    if(h<1) h=1;
}

int APIENTRY WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int show) {
    Gdiplus::GdiplusStartupInput gdiplusStartupInput;if(Gdiplus::GdiplusStartup(&g_gdiplusToken,&gdiplusStartupInput,NULL)!=Gdiplus::Ok)return 1;
    TCHAR exe[MAX_PATH]; GetModuleFileName(NULL, exe, MAX_PATH);
    lstrcpyn(g_iniPath, exe, MAX_PATH);
    TCHAR* slash = _tcsrchr(g_iniPath, _T('\\')); if (slash) *(slash + 1) = 0;
    _tcscat_s(g_iniPath, MAX_PATH, _T("SETTINGS.INI"));
    LoadLogoImage();

    LoadColorPalette();
    LoadInterfaceColors();
    LoadInstrumentDisplaySettings();
    LoadKeyboardSettings();
    LoadProgramNames();
    LoadMidiOutputSettings();
    int x = GetIniIntAnySection(_T("windowX"),100);
    int y = GetIniIntAnySection(_T("windowY"),100);
    int w = GetIniIntAnySection(_T("windowWidth"),WIN_W);
    int h = GetIniIntAnySection(_T("windowHeight"),WIN_H);
    g_startFullscreen=GetIniIntAnySection(_T("WindowsState"),0)!=0;
    if (w < 500) w = WIN_W; if (h < 350) h = WIN_H;
    FitStartupWindowToWorkArea(x,y,w,h);
    const TCHAR CLASS_NAME[] = _T("MIDI_PIXEL_FIRST_WINDOW");
    WNDCLASS wc = {}; wc.lpfnWndProc = WindowProc; wc.hInstance = instance; wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW); wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    if (!RegisterClass(&wc)) return 1;
    WNDCLASS swc={};swc.lpfnWndProc=SettingsWindowProc;swc.hInstance=instance;swc.lpszClassName=_T("MIDI_PIXEL_SETTINGS_WINDOW");swc.hCursor=LoadCursor(NULL,IDC_ARROW);swc.hbrBackground=GetSysColorBrush(COLOR_3DFACE);if(!RegisterClass(&swc))return 1;
    WNDCLASS iwc={}; iwc.lpfnWndProc=InfoWindowProc; iwc.hInstance=instance; iwc.lpszClassName=_T("MIDI_PIXEL_INFO_WINDOW");
    iwc.hCursor=LoadCursor(NULL,IDC_ARROW); iwc.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);
    if(!RegisterClass(&iwc))return 1;
    TCHAR title[128]; _stprintf_s(title, _T("MIDI PIXEL %s"), VERSION);
    HWND hwnd = CreateWindowEx(0, CLASS_NAME, title, WS_POPUP | WS_THICKFRAME,
        x, y, w, h, NULL, NULL, instance, NULL);
    if (!hwnd) return 2;
    OpenMidiOutput(hwnd);
    DragAcceptFiles(hwnd,TRUE);
    ShowWindow(hwnd, show); UpdateWindow(hwnd);
    if(g_startFullscreen)ToggleFullscreen(hwnd);
    SetTimer(hwnd, 1, 10, NULL);
    int argc=0;
    LPWSTR* argv=CommandLineToArgvW(GetCommandLineW(),&argc);
    if(argv) {
        bool opened=false;
        // Some file managers pass an unquoted %1 path. Reassemble consecutive
        // command-line tokens until they form an existing file path.
        for(int first=1;first<argc && !opened;++first) {
            WCHAR candidate[32768]={};
            for(int last=first;last<argc;++last) {
                size_t used=wcslen(candidate);
                if(used && used+1<sizeof(candidate)/sizeof(candidate[0])) {
                    candidate[used]=L' '; candidate[used+1]=0;
                }
                used=wcslen(candidate);
                size_t remaining=sizeof(candidate)/sizeof(candidate[0])-used-1;
                wcsncat_s(candidate,sizeof(candidate)/sizeof(candidate[0]),argv[last],remaining);
                if(GetFileAttributesW(candidate)!=INVALID_FILE_ATTRIBUTES) {
                    TCHAR initialPath[MAX_PATH]={};
#ifdef UNICODE
                    lstrcpyn(initialPath,candidate,MAX_PATH);
#else
                    WideCharToMultiByte(CP_ACP,0,candidate,-1,initialPath,MAX_PATH,NULL,NULL);
#endif
                    OpenMidiPath(hwnd,initialPath,true);
                    opened=true;
                    break;
                }
            }
        }
        LocalFree(argv);
    }
    MSG msg; while (GetMessage(&msg, NULL, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessage(&msg); }
    CloseAuthorsGif();if(g_logoImage){delete g_logoImage;g_logoImage=NULL;}if(g_gdiplusToken)Gdiplus::GdiplusShutdown(g_gdiplusToken);
    return (int)msg.wParam;
}