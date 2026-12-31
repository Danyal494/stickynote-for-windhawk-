// ==WindhawkMod==
// @id              floating-notepad-widget
// @name            Sticky Notes Widget
// @description     Soft sticky notes with smooth edges, index tabs, reminders, checkboxes, a whiteboard and a glass (transparency) effect
// @version         1.6
// @author          Danyal Khan
// @include         explorer.exe
// @compilerOptions -lgdi32 -lgdiplus -lwinmm
// ==/WindhawkMod==

// ==WindhawkModReadme==
/*
Sticky notes widget.
- Small index tabs on the left (or right, see Settings), in the same color as
  their note. The selected tab is a little wider. Click a tab to switch notes.
- Top bar: checkbox, bell (reminder), whiteboard, bin (delete this note),
  + (new note), pin, colors. The bin deletes the current note right away.
- Checkbox button: adds a checkbox to the current line. Click it again on a
  line that already has a checkbox to remove it.
- Bell: write a line, put the cursor on it (or select text) and click the
  bell. Pick a time and press "Set reminder". When it is due, a notification
  slides in at the bottom-right of the screen and plays a tune (Snooze / Done
  stop it). Times can be shown as a 24-hour or a 12-hour (AM/PM) clock, see
  Settings > Alarm tune > Time format.
- Whiteboard: a temporary drawing board with pens, shapes, colors and an
  eraser. "Save image" saves a PNG in Pictures\Whiteboard and copies it to the
  clipboard. Drag the title bar to move it, drag any edge or corner to resize
  it. Closing it (x) erases everything.
- Colors popup has three rows: Note color, Text color ("A" = automatic) and
  Tab color ("=" = same as the note). Colors fade smoothly when they change.
  Under the colors there is one "Glass opacity" slider that controls the note
  and the tabs together (100% = solid, lower = see-through like glass). The
  text stays sharp. It applies to all notes and is remembered.
- Pin = always on top and locked in place. Unpinned = drag by the top bar,
  resize by dragging the right edge, bottom edge or bottom-right corner.
- Click a checkbox to tick it: the item gets a line through it. Enter on a
  checkbox line starts a new one.
- Settings tab: show / hide shortcut, tab side, tab size, notepad size, the
  time format and the alarm tune (tune, volume, repeat, or your own .wav file).
Data lives in %APPDATA%\WhNotepad.
*/
// ==/WindhawkModReadme==

// ==WindhawkModSettings==
/*
- hotkey:
  - ctrl: true
    $name: Ctrl
  - alt: true
    $name: Alt
  - shift: false
    $name: Shift
  - win: false
    $name: Win
  - key: N
    $name: Key
    $description: A letter, a number, or F1 - F12
  $name: Show / hide shortcut
- tabs:
  - right: false
    $name: Tabs on the right side
    $description: Off = tabs on the left of the note, on = tabs on the right
  - width: 16
    $name: Tab width
    $description: Width of a resting tab in pixels (8 - 40)
  - activeWidth: 24
    $name: Selected tab width
    $description: Width of the tab of the note you are on (8 - 40)
  - height: 40
    $name: Tab height
    $description: Height of each tab in pixels (16 - 56)
  - gap: 1
    $name: Gap between tabs
    $description: Empty space between two tabs in pixels (0 - 12)
  $name: Tabs
- size:
  - width: 340
    $name: Notepad width
    $description: Width of the whole widget in pixels, tabs included (290 - 1600). Applied when you save the settings.
  - height: 400
    $name: Notepad height
    $description: Height of the whole widget in pixels (360 - 1600). Applied when you save the settings.
  $name: Notepad size
- alarm:
  - timeFormat: h24
    $name: Time format
    $description: How times are shown in the reminder popup and in the notification
    $options:
    - h24: 24-hour clock
    - h12: 12-hour clock (AM/PM)
  - sound: true
    $name: Play a tune
    $description: Plays when a reminder notification appears. It stops when you press Done or Snooze, or close the notification.
  - tune: chime
    $name: Tune
    $options:
    - chime: Chime
    - melody: Cheerful melody
    - bell: Soft bell
    - digital: Digital alarm clock
  - volume: 70
    $name: Volume
    $description: Loudness of the built-in tunes in percent (10 - 100)
  - repeat: 2
    $name: Repeat
    $description: How many times the tune plays (1 - 6)
  - file: ""
    $name: Own sound file (optional)
    $description: Full path of a .wav file. Leave empty to use the tune above.
  $name: Alarm tune
*/
// ==/WindhawkModSettings==

#include <windows.h>
#include <mmsystem.h>
#include <gdiplus.h>
#include <wchar.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <string>
#include <vector>

namespace G = Gdiplus;

#define WM_WIDGET_QUIT (WM_APP + 1)
#define WM_WIDGET_SETTINGS (WM_APP + 2)
#define ID_SAVE_TIMER 1
#define ID_REMIND_TIMER 2
#define ID_SCROLL_TIMER 3
#define ID_COLOR_TIMER 5
#define HOTKEY_ID 1

// ============================================================================
//  >>> TAB SIZE (1/4): the tab width / height VALUES <<<
//  These are normally filled from the mod's Settings tab (group "Tabs"), see
//  ReadLayoutSettings() below. The numbers here are only the starting values.
//  To change them for good, edit the defaults in the Settings block at the
//  top of this file (width, activeWidth, height, gap).
// ============================================================================
static int g_tabW = 16;         // width of a resting tab
static int g_tabActiveW = 24;   // width of the selected tab
static int g_tabH = 40;         // height of one tab
static int g_tabGap = 1;        // empty gap between two tabs
static bool g_tabsRight = false;  // false = tabs on the left, true = on the right
static int g_strip = 24;        // width of the strip the tabs live in (set from the widths above)
static int g_cfgW = 340, g_cfgH = 400;  // notepad size from the settings
static bool g_hour12 = false;   // false = 24-hour clock, true = 12-hour clock with AM/PM
static const int TAB_TOP = 30;  // distance from the top of the widget to the first tab

static const bool TAB_NUMBERS = false;  // show 1, 2, 3 on the tabs
static const int TOP_H = 44;
static const int BTN = 24;
static const int MAX_NOTES = 8;
static const int RADIUS = 14;      // corner radius of the note (try 10..15)
static const int MIN_W = 290;
static const int MIN_H = 360;
static const int STRIKE_W = 2;     // thickness of the line through ticked items
static const wchar_t CH_OFF = 0x2610;  // empty box
static const wchar_t CH_ON = 0x2611;   // ticked box

// glass effect: opacity of the note body and of the tabs, in percent (100 = solid)
static const int ALPHA_MIN = 10;

enum { B_CHECK = 1, B_BELL, B_BOARD, B_BIN, B_ADD, B_PIN, B_COLOR };

// number of swatches in each row of the color popup (each array below has this many)
static const int SW_N = 13;

// soft pastel note colors (first PALETTE_N are used for new notes)
static const COLORREF NOTE_COLORS[SW_N] = { RGB(40, 40, 43),
    RGB(255, 233, 168), RGB(255, 211, 182), RGB(249, 198, 208), RGB(205, 234, 192),
    RGB(191, 221, 245), RGB(217, 204, 240), RGB(250, 243, 224), RGB(255, 224, 178),
    RGB(235, 200, 230), RGB(190, 236, 230), RGB(200, 205, 245), RGB(226, 226, 222)};
static const int PALETTE_N = 6;

// text colors (first = automatic)
static const COLORREF TEXT_COLORS[SW_N] = {
    CLR_INVALID, RGB(242 ,242 ,242),       RGB(72, 64, 56),   RGB(70, 80, 95),    RGB(44, 62, 100),
    RGB(30, 90, 92),    RGB(46, 84, 64),   RGB(100, 52, 90),   RGB(150, 50, 60),
    RGB(110, 70, 40),   RGB(120, 120, 120), RGB(255, 250, 240), RGB(255, 255, 255)};

// tab colors (first = same color as the note)
static const COLORREF TAB_COLORS[SW_N] = {
    CLR_INVALID,   RGB(40, 40, 43),     RGB(236, 178, 70), RGB(238, 140, 100), RGB(230, 120, 150),
    RGB(120, 196, 140), RGB(100, 165, 225), RGB(165, 135, 222), RGB(90, 200, 190),
    RGB(225, 100, 100), RGB(200, 170, 120), RGB(150, 160, 175), RGB(235, 210, 90)};

// color popup layout (3 color sections: Note, Text, Tab, then 2 glass sliders)
static const int POP_PAD = 14, POP_SW = 24, POP_GAP = 8, POP_COLS = 7, POP_LABEL_H = 20;
static const int POP_SEC = POP_LABEL_H + 2 * (POP_SW + POP_GAP) + 4;
static const int POP_W = POP_PAD * 2 + POP_COLS * POP_SW + (POP_COLS - 1) * POP_GAP;
static const int POP_SL_Y = POP_PAD + 3 * POP_SEC - 4;  // where the slider block starts
static const int POP_SL_H = 38;                          // height of one slider (label + track)
static const int POP_H = POP_SL_Y + POP_SL_H + POP_PAD - 4;  // one glass slider

// reminder popup / toast sizes
static const int REM_W = 300;
static const int TOAST_W = 320, TOAST_H = 96, TOAST_M = 14;  // card size and shadow margin

// one minute / one day in FILETIME units (100 ns)
static const ULONGLONG FT_MIN = 600000000ULL;
static const ULONGLONG FT_DAY = FT_MIN * 1440ULL;

struct Note {
    std::wstring text;
    COLORREF color;      // note body
    COLORREF textColor;  // CLR_INVALID = automatic
    COLORREF tabColor;   // CLR_INVALID = same as the note
};

struct Reminder {
    std::wstring text;
    ULONGLONG when;      // local time as FILETIME units
    COLORREF color;      // color of the note it came from
};

struct Toast {
    HWND hwnd = nullptr;
    std::wstring text;
    ULONGLONG when = 0;
    COLORREF color = 0;
    int anim = 0;        // slide-in progress 0..100
    int hover = 0;       // 1 snooze, 2 done, 3 close
    bool tracking = false;
};

static std::vector<Note> g_notes;
static std::vector<Reminder> g_reminders;  // sorted by time
static std::vector<Toast*> g_toasts;
static int g_active = 0;
static bool g_pinned = false;
static bool g_closing = false;
static int g_lastFirst = -1, g_lastCount = -1;

// glass effect (applies to all notes)
static int g_bodyAlpha = 100;  // opacity of the note body, 10..100 percent
static int g_tabAlpha = 100;   // opacity of the tabs, 10..100 percent

// colors as currently shown on screen; they glide toward the real colors of the notes
static COLORREF g_bodyShown = RGB(255, 233, 168);
static COLORREF g_textShown = RGB(72, 64, 56);
static COLORREF g_tabShown[MAX_NOTES];
static bool g_colorAnimRunning = false;

// manual resizing
static int g_dragMode = 0;  // 1 = right edge, 2 = bottom edge, 3 = both
static POINT g_dragStart;
static SIZE g_dragSize;

static HWND g_popup = nullptr;       // color popup
static int g_popHover = -1;
static int g_popDrag = -1;           // glass slider being dragged (0 = note, 1 = tab), -1 = none
static bool g_popTracking = false;
static DWORD g_popClosedAt = 0;

static HWND g_remPopup = nullptr;    // reminder popup
static ULONGLONG g_remTarget = 0;
static std::wstring g_remText;
static int g_remHover = 0;
static bool g_remTracking = false;
static DWORD g_remClosedAt = 0;

static Toast* g_paintToast = nullptr;

static std::vector<BYTE> g_wav;      // the alarm tune, kept alive while it plays
static std::wstring g_alarmSig;      // last alarm settings, to preview the tune when they change

static ULONG_PTR g_gdipToken = 0;
static HANDLE g_mutex = nullptr;
static HANDLE g_thread = nullptr;
static HWND g_hwnd = nullptr;   // layered, smooth-edged note window
static HWND g_host = nullptr;   // small window that holds the text box
static HWND g_edit = nullptr;
static WNDPROC g_editProc = nullptr;
static HFONT g_font = nullptr;
static HBRUSH g_bgBrush = nullptr;
static int g_lineH = 22;

static void Render();

// ---------- helpers ----------
static int ClampInt(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

static COLORREF Mix(COLORREF a, COLORREF b, int pctB) {
    return RGB(GetRValue(a) + (GetRValue(b) - GetRValue(a)) * pctB / 100,
               GetGValue(a) + (GetGValue(b) - GetGValue(a)) * pctB / 100,
               GetBValue(a) + (GetBValue(b) - GetBValue(a)) * pctB / 100);
}
static bool IsLight(COLORREF c) {
    return (GetRValue(c) * 299 + GetGValue(c) * 587 + GetBValue(c) * 114) / 1000 > 140;
}
static COLORREF TextColorOf(const Note& n) {
    if (n.textColor != CLR_INVALID) return n.textColor;
    return IsLight(n.color) ? RGB(72, 64, 56) : RGB(245, 243, 240);
}
static COLORREF TabColorOf(const Note& n) {
    return n.tabColor == CLR_INVALID ? n.color : n.tabColor;
}
static G::Color GC(COLORREF c, int a = 255) {
    return G::Color(a, GetRValue(c), GetGValue(c), GetBValue(c));
}

// size of the note window, always taken from the window itself
static RECT SelfRect() {
    RECT r = {0, 0, MIN_W, MIN_H};
    if (g_hwnd) {
        GetWindowRect(g_hwnd, &r);
        OffsetRect(&r, -r.left, -r.top);
    }
    return r;
}

// where the note body is: the tab strip takes g_strip pixels on one side
static int BodyL() { return g_tabsRight ? 0 : g_strip; }
static int BodyR(int W) { return g_tabsRight ? W - g_strip : W; }
// x where the tabs are attached to the body
static int TabAttachX(int W) { return g_tabsRight ? W - g_strip : g_strip; }
// distance from the top of one tab to the top of the next
static int TabStride() { return g_tabH + g_tabGap; }
// the widget must be tall enough for all tabs
static int MinH() {
    int need = TAB_TOP + MAX_NOTES * TabStride() + 8;
    return need > MIN_H ? need : MIN_H;
}

// the area (in note-window coordinates) where the text box sits
static RECT TextAreaRect() {
    RECT s = SelfRect();
    RECT r;
    r.left = BodyL() + 14;
    r.top = TOP_H + 10;
    r.right = r.left + (s.right - g_strip - 14 - 24);
    r.bottom = r.top + (s.bottom - TOP_H - 10 - 18);
    return r;
}

// reads the Tabs, Notepad size and Time format settings
static void ReadLayoutSettings() {
    g_tabsRight = Wh_GetIntSetting(L"tabs.right") != 0;
    g_tabW = ClampInt(Wh_GetIntSetting(L"tabs.width"), 8, 40);
    g_tabActiveW = ClampInt(Wh_GetIntSetting(L"tabs.activeWidth"), 8, 40);
    g_tabH = ClampInt(Wh_GetIntSetting(L"tabs.height"), 16, 56);
    g_tabGap = ClampInt(Wh_GetIntSetting(L"tabs.gap"), 0, 12);
    g_strip = g_tabW > g_tabActiveW ? g_tabW : g_tabActiveW;
    g_cfgW = ClampInt(Wh_GetIntSetting(L"size.width"), MIN_W, 1600);
    g_cfgH = ClampInt(Wh_GetIntSetting(L"size.height"), MinH(), 1600);

    PCWSTR tf = Wh_GetStringSetting(L"alarm.timeFormat");
    g_hour12 = tf && wcscmp(tf, L"h12") == 0;
    if (tf) Wh_FreeStringSetting(tf);
}

static std::wstring DataDir() {
    wchar_t appdata[MAX_PATH];
    GetEnvironmentVariableW(L"APPDATA", appdata, MAX_PATH);
    std::wstring dir = std::wstring(appdata) + L"\\WhNotepad";
    CreateDirectoryW(dir.c_str(), nullptr);
    return dir;
}

static void WriteUtf8(const std::wstring& path, const std::wstring& text) {
    int bytes = WideCharToMultiByte(CP_UTF8, 0, text.c_str(), (int)text.size(), nullptr, 0, nullptr, nullptr);
    std::string u(bytes, '\0');
    if (bytes) WideCharToMultiByte(CP_UTF8, 0, text.c_str(), (int)text.size(), &u[0], bytes, nullptr, nullptr);
    HANDLE f = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f != INVALID_HANDLE_VALUE) {
        DWORD w;
        WriteFile(f, u.data(), (DWORD)u.size(), &w, nullptr);
        CloseHandle(f);
    }
}

static std::wstring ReadUtf8(const std::wstring& path) {
    HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) return L"";
    DWORD size = GetFileSize(f, nullptr), read = 0;
    std::string u(size, '\0');
    if (size) ReadFile(f, &u[0], size, &read, nullptr);
    CloseHandle(f);
    if (!read) return L"";
    int chars = MultiByteToWideChar(CP_UTF8, 0, u.data(), read, nullptr, 0);
    std::wstring t(chars, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, u.data(), read, &t[0], chars);
    return t;
}

static void WriteInt(const std::wstring& ini, const std::wstring& sec, const wchar_t* key, int v) {
    WritePrivateProfileStringW(sec.c_str(), key, std::to_wstring(v).c_str(), ini.c_str());
}

static bool EditAlive() { return g_edit && !g_closing && IsWindow(g_edit); }

static std::wstring GetEditText() {
    int len = GetWindowTextLengthW(g_edit);
    std::wstring t(len + 1, L'\0');
    GetWindowTextW(g_edit, &t[0], len + 1);
    t.resize(len);
    return t;
}

static void SyncFromEdit() {
    if (EditAlive() && !g_notes.empty()) g_notes[g_active].text = GetEditText();
}

static wchar_t LineFirstChar(int line) {
    wchar_t buf[8] = {};
    *(WORD*)buf = 7;
    int n = (int)SendMessageW(g_edit, EM_GETLINE, line, (LPARAM)buf);
    return n > 0 ? buf[0] : 0;
}

// ---------- time helpers (local time, as FILETIME units) ----------
static ULONGLONG NowFT() {
    SYSTEMTIME st;
    GetLocalTime(&st);
    FILETIME ft;
    SystemTimeToFileTime(&st, &ft);
    return ((ULONGLONG)ft.dwHighDateTime << 32) | ft.dwLowDateTime;
}

static ULONGLONG FloorMin(ULONGLONG t) { return t - t % FT_MIN; }

static SYSTEMTIME FtToSt(ULONGLONG t) {
    FILETIME ft;
    ft.dwLowDateTime = (DWORD)(t & 0xFFFFFFFFULL);
    ft.dwHighDateTime = (DWORD)(t >> 32);
    SYSTEMTIME st;
    FileTimeToSystemTime(&ft, &st);
    return st;
}

static const wchar_t* WEEKDAYS[7] = {L"Sun", L"Mon", L"Tue", L"Wed", L"Thu", L"Fri", L"Sat"};
static const wchar_t* MONTHS[12] = {L"Jan", L"Feb", L"Mar", L"Apr", L"May", L"Jun",
                                    L"Jul", L"Aug", L"Sep", L"Oct", L"Nov", L"Dec"};

// "14:30" or, with the 12-hour option, "2:30 PM"
static std::wstring TimeStr(ULONGLONG t) {
    SYSTEMTIME st = FtToSt(t);
    wchar_t buf[24];
    if (g_hour12) {
        int h = st.wHour % 12;
        if (h == 0) h = 12;
        wsprintfW(buf, L"%d:%02d %s", h, (int)st.wMinute, st.wHour >= 12 ? L"PM" : L"AM");
    } else {
        wsprintfW(buf, L"%02d:%02d", (int)st.wHour, (int)st.wMinute);
    }
    return buf;
}

// "Today" / "Tomorrow" / "Thu 23 Oct"
static std::wstring DayLong(ULONGLONG t) {
    ULONGLONG today = NowFT() / FT_DAY, d = t / FT_DAY;
    if (d == today) return L"Today";
    if (d == today + 1) return L"Tomorrow";
    SYSTEMTIME st = FtToSt(t);
    wchar_t buf[40];
    wsprintfW(buf, L"%s %d %s", WEEKDAYS[st.wDayOfWeek % 7], (int)st.wDay, MONTHS[(st.wMonth + 11) % 12]);
    return buf;
}

// "09:20", "Tmrw 09:20", "Thu 09:20"
static std::wstring WhenStr(ULONGLONG t) {
    ULONGLONG today = NowFT() / FT_DAY, d = t / FT_DAY;
    std::wstring tm = TimeStr(t);
    if (d == today) return tm;
    if (d == today + 1) return L"Tmrw " + tm;
    SYSTEMTIME st = FtToSt(t);
    return std::wstring(WEEKDAYS[st.wDayOfWeek % 7]) + L" " + tm;
}

// ---------- alarm tune ----------
// The built-in tunes are synthesized here into a small WAV in memory and played with
// PlaySound, so no sound files are needed. Pick the tune, volume and repeat count in the
// mod's Settings tab, or point "Own sound file" at a .wav of your choice.
static const int SND_RATE = 22050;  // samples per second

// adds one note (a sine with a few extra harmonics and a fading envelope) to the mix buffer
//   timbre 0 = soft, 1 = bell (inharmonic partials), 2 = digital (odd harmonics)
static void AddTone(std::vector<float>& buf, int startMs, float freq, int ms, float gain, float decay, int timbre) {
    int start = SND_RATE * startMs / 1000;
    int n = SND_RATE * ms / 1000;
    if ((int)buf.size() < start + n) buf.resize(start + n, 0.0f);
    int attack = SND_RATE * 8 / 1000;
    int release = SND_RATE * 12 / 1000;
    for (int i = 0; i < n; i++) {
        float t = (float)i / (float)SND_RATE;
        float env = expf(-decay * t);
        if (i < attack) env *= (float)i / (float)attack;
        if (i > n - release) env *= (float)(n - i) / (float)release;
        float ph = 6.2831853f * freq * t;
        float s;
        if (timbre == 1) {
            s = sinf(ph) + 0.5f * sinf(ph * 2.76f) * expf(-4.0f * t) + 0.3f * sinf(ph * 5.4f) * expf(-8.0f * t);
            s *= 0.55f;
        } else if (timbre == 2) {
            s = sinf(ph) + 0.33f * sinf(ph * 3.0f) + 0.2f * sinf(ph * 5.0f);
            s *= 0.5f;
        } else {
            s = sinf(ph) + 0.28f * sinf(ph * 2.0f) + 0.1f * sinf(ph * 3.0f);
            s *= 0.7f;
        }
        buf[start + i] += s * env * gain;
    }
}

static std::vector<BYTE> BuildTuneWav(const std::wstring& tune, float vol, int repeat) {
    std::vector<float> cycle;
    if (tune == L"melody") {
        const float notes[6] = {523.25f, 659.25f, 783.99f, 659.25f, 783.99f, 1046.5f};
        for (int i = 0; i < 5; i++) AddTone(cycle, i * 190, notes[i], 420, 0.8f, 5.0f, 0);
        AddTone(cycle, 5 * 190, notes[5], 900, 0.9f, 3.0f, 0);
    } else if (tune == L"bell") {
        AddTone(cycle, 0, 880.0f, 1500, 0.85f, 2.2f, 1);
        AddTone(cycle, 700, 1174.66f, 1700, 0.85f, 2.0f, 1);
    } else if (tune == L"digital") {
        for (int i = 0; i < 4; i++) AddTone(cycle, i * 170, 1000.0f, 95, 0.55f, 0.0f, 2);
    } else {  // chime
        AddTone(cycle, 0, 659.25f, 600, 0.9f, 4.5f, 0);
        AddTone(cycle, 180, 783.99f, 600, 0.9f, 4.5f, 0);
        AddTone(cycle, 360, 1046.5f, 1000, 0.9f, 3.5f, 0);
    }

    // repeat the tune with a short pause in between
    int cycleLen = (int)cycle.size();
    int gap = SND_RATE * 700 / 1000;
    int stride = cycleLen + gap;
    std::vector<float> all((size_t)repeat * (size_t)stride, 0.0f);
    for (int r = 0; r < repeat; r++)
        for (int i = 0; i < cycleLen; i++) all[(size_t)r * stride + i] += cycle[i];

    // build the WAV file in memory: 16-bit mono PCM
    int n = (int)all.size();
    std::vector<BYTE> wav(44 + (size_t)n * 2);
    DWORD v32;
    WORD v16;
    memcpy(&wav[0], "RIFF", 4);
    v32 = 36 + n * 2;  memcpy(&wav[4], &v32, 4);
    memcpy(&wav[8], "WAVEfmt ", 8);
    v32 = 16;          memcpy(&wav[16], &v32, 4);
    v16 = 1;           memcpy(&wav[20], &v16, 2);  // PCM
    v16 = 1;           memcpy(&wav[22], &v16, 2);  // mono
    v32 = SND_RATE;    memcpy(&wav[24], &v32, 4);
    v32 = SND_RATE * 2; memcpy(&wav[28], &v32, 4);
    v16 = 2;           memcpy(&wav[32], &v16, 2);
    v16 = 16;          memcpy(&wav[34], &v16, 2);
    memcpy(&wav[36], "data", 4);
    v32 = n * 2;       memcpy(&wav[40], &v32, 4);
    for (int i = 0; i < n; i++) {
        float v = all[i] * vol;
        if (v > 1.0f) v = 1.0f;
        if (v < -1.0f) v = -1.0f;
        short s = (short)(v * 30000.0f);
        memcpy(&wav[44 + (size_t)i * 2], &s, 2);
    }
    return wav;
}

static void StopAlarmTune() {
    PlaySoundW(nullptr, nullptr, 0);
}

// repeatOverride > 0: play the tune that many times instead of the "Repeat" setting (used for the preview)
static void PlayAlarmTune(int repeatOverride) {
    if (!Wh_GetIntSetting(L"alarm.sound")) return;

    // your own .wav file, if one is set
    std::wstring path;
    PCWSTR f = Wh_GetStringSetting(L"alarm.file");
    if (f) {
        path = f;
        Wh_FreeStringSetting(f);
    }
    while (!path.empty() && (path[0] == L' ' || path[0] == L'"')) path.erase(0, 1);
    while (!path.empty() && (path.back() == L' ' || path.back() == L'"')) path.pop_back();
    if (!path.empty() && GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES) {
        PlaySoundW(path.c_str(), nullptr, SND_FILENAME | SND_ASYNC | SND_NODEFAULT);
        return;
    }

    std::wstring tune = L"chime";
    PCWSTR t = Wh_GetStringSetting(L"alarm.tune");
    if (t) {
        tune = t;
        Wh_FreeStringSetting(t);
    }
    int vol = ClampInt(Wh_GetIntSetting(L"alarm.volume"), 10, 100);
    int rep = repeatOverride > 0 ? repeatOverride : ClampInt(Wh_GetIntSetting(L"alarm.repeat"), 1, 6);

    StopAlarmTune();
    g_wav = BuildTuneWav(tune, vol / 100.0f, rep);
    PlaySoundW((LPCWSTR)g_wav.data(), nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
}

// all alarm settings in one string, to notice when they change
// (the time format is not part of it, so changing it does not replay the tune)
static std::wstring AlarmSignature() {
    std::wstring s = std::to_wstring(Wh_GetIntSetting(L"alarm.sound")) + L"|";
    PCWSTR t = Wh_GetStringSetting(L"alarm.tune");
    if (t) {
        s += t;
        Wh_FreeStringSetting(t);
    }
    s += L"|" + std::to_wstring(Wh_GetIntSetting(L"alarm.volume")) + L"|" +
         std::to_wstring(Wh_GetIntSetting(L"alarm.repeat")) + L"|";
    PCWSTR f = Wh_GetStringSetting(L"alarm.file");
    if (f) {
        s += f;
        Wh_FreeStringSetting(f);
    }
    return s;
}

// ---------- reminders: storage ----------
static void SaveReminders() {
    std::wstring out;
    for (auto& r : g_reminders) {
        std::wstring t = r.text;
        for (auto& ch : t)
            if (ch == L'\t' || ch == L'\r' || ch == L'\n') ch = L' ';
        out += std::to_wstring(r.when) + L"\t" + std::to_wstring((unsigned long long)r.color) + L"\t" + t + L"\n";
    }
    std::wstring path = DataDir() + L"\\reminders.txt";
    if (out.empty()) DeleteFileW(path.c_str());
    else WriteUtf8(path, out);
}

static void InsertReminderSorted(const Reminder& r) {
    size_t i = 0;
    while (i < g_reminders.size() && g_reminders[i].when <= r.when) i++;
    g_reminders.insert(g_reminders.begin() + i, r);
}

static void LoadReminders() {
    g_reminders.clear();
    std::wstring all = ReadUtf8(DataDir() + L"\\reminders.txt");
    size_t pos = 0;
    while (pos < all.size()) {
        size_t end = all.find(L'\n', pos);
        if (end == std::wstring::npos) end = all.size();
        std::wstring line = all.substr(pos, end - pos);
        pos = end + 1;
        size_t a = line.find(L'\t');
        if (a == std::wstring::npos) continue;
        size_t b = line.find(L'\t', a + 1);
        if (b == std::wstring::npos) continue;
        Reminder r;
        r.when = wcstoull(line.c_str(), nullptr, 10);
        r.color = (COLORREF)wcstoul(line.c_str() + a + 1, nullptr, 10);
        r.text = line.substr(b + 1);
        if (r.when) InsertReminderSorted(r);
    }
}

// ---------- save / load of the notes ----------
static void SaveAll() {
    if (!g_hwnd || g_notes.empty()) return;
    SyncFromEdit();
    std::wstring dir = DataDir(), ini = dir + L"\\state.ini";
    WriteInt(ini, L"s", L"ver", 3);
    WriteInt(ini, L"s", L"count", (int)g_notes.size());
    WriteInt(ini, L"s", L"active", g_active);
    WriteInt(ini, L"s", L"pinned", g_pinned ? 1 : 0);
    WriteInt(ini, L"s", L"bodyalpha", g_bodyAlpha);
    WriteInt(ini, L"s", L"tabalpha", g_tabAlpha);
    RECT r;
    GetWindowRect(g_hwnd, &r);
    WriteInt(ini, L"pos", L"x", r.left);
    WriteInt(ini, L"pos", L"y", r.top);
    WriteInt(ini, L"pos", L"w", r.right - r.left);
    WriteInt(ini, L"pos", L"h", r.bottom - r.top);
    for (int i = 0; i < (int)g_notes.size(); i++) {
        std::wstring sec = L"n" + std::to_wstring(i);
        WriteUtf8(dir + L"\\note_" + std::to_wstring(i) + L".txt", g_notes[i].text);
        WriteInt(ini, sec, L"color", (int)g_notes[i].color);
        WriteInt(ini, sec, L"tauto", g_notes[i].textColor == CLR_INVALID ? 1 : 0);
        WriteInt(ini, sec, L"tcolor", g_notes[i].textColor == CLR_INVALID ? 0 : (int)g_notes[i].textColor);
        WriteInt(ini, sec, L"tabauto", g_notes[i].tabColor == CLR_INVALID ? 1 : 0);
        WriteInt(ini, sec, L"tab", g_notes[i].tabColor == CLR_INVALID ? 0 : (int)g_notes[i].tabColor);
    }
    for (int i = (int)g_notes.size(); i < MAX_NOTES; i++)
        DeleteFileW((dir + L"\\note_" + std::to_wstring(i) + L".txt").c_str());
}

static void LoadAll() {
    std::wstring dir = DataDir(), ini = dir + L"\\state.ini";
    int ver = GetPrivateProfileIntW(L"s", L"ver", 0, ini.c_str());
    int count = GetPrivateProfileIntW(L"s", L"count", 0, ini.c_str());
    if (count > MAX_NOTES) count = MAX_NOTES;
    for (int i = 0; i < count; i++) {
        std::wstring sec = L"n" + std::to_wstring(i);
        Note n;
        n.text = ReadUtf8(dir + L"\\note_" + std::to_wstring(i) + L".txt");
        if (ver >= 2) {
            n.color = GetPrivateProfileIntW(sec.c_str(), L"color", (int)NOTE_COLORS[i % PALETTE_N], ini.c_str());
            n.textColor = GetPrivateProfileIntW(sec.c_str(), L"tauto", 1, ini.c_str())
                              ? CLR_INVALID
                              : (COLORREF)GetPrivateProfileIntW(sec.c_str(), L"tcolor", 0, ini.c_str());
        } else {
            n.color = NOTE_COLORS[i % PALETTE_N];
            n.textColor = CLR_INVALID;
        }
        // older versions stored separate tab colors: tabs now follow the note color
        if (ver >= 3 && !GetPrivateProfileIntW(sec.c_str(), L"tabauto", 1, ini.c_str()))
            n.tabColor = (COLORREF)GetPrivateProfileIntW(sec.c_str(), L"tab", 0, ini.c_str());
        else
            n.tabColor = CLR_INVALID;
        g_notes.push_back(n);
    }
    if (g_notes.empty()) {  // first run (or migrate the v0.1 notes.txt)
        Note n;
        n.text = ReadUtf8(dir + L"\\notes.txt");
        n.color = NOTE_COLORS[0];
        n.textColor = CLR_INVALID;
        n.tabColor = CLR_INVALID;
        g_notes.push_back(n);
    }
    g_active = GetPrivateProfileIntW(L"s", L"active", 0, ini.c_str());
    if (g_active < 0 || g_active >= (int)g_notes.size()) g_active = 0;
    g_pinned = GetPrivateProfileIntW(L"s", L"pinned", 0, ini.c_str()) != 0;
    g_bodyAlpha = ClampInt(GetPrivateProfileIntW(L"s", L"bodyalpha", 100, ini.c_str()), ALPHA_MIN, 100);
    g_tabAlpha = g_bodyAlpha;  // one slider controls both
}

// ---------- layout ----------

// ============================================================================
//  >>> TAB SIZE (2/4): TAB WIDTH is decided here <<<
//  The selected tab uses g_tabActiveW, all other tabs use g_tabW.
// ============================================================================
static int TabWidth(int i) {
    return (i == g_active) ? g_tabActiveW : g_tabW;
}

// ============================================================================
//  >>> TAB SIZE (3/4): TAB HEIGHT and POSITION are decided here <<<
//  top    = TAB_TOP + i * (g_tabH + g_tabGap)   (where tab number i starts)
//  bottom = top + g_tabH                         (g_tabH = the height of a tab)
//  Left tabs stick out to the left of the note, right tabs to the right.
// ============================================================================
static RECT TabRect(int i, int W) {
    int top = TAB_TOP + i * TabStride();
    int ax = TabAttachX(W), w = TabWidth(i);
    RECT r;
    r.top = top;
    r.bottom = top + g_tabH;
    if (g_tabsRight) {
        r.left = ax;
        r.right = ax + w;
    } else {
        r.left = ax - w;
        r.right = ax;
    }
    return r;
}

static RECT BtnRect(int id, const RECT& rc) {
    int bl = BodyL(), br = BodyR(rc.right);
    int x;
    switch (id) {
        case B_CHECK: x = bl + 16; break;
        case B_BELL:  x = bl + 16 + BTN + 6; break;
        case B_BOARD: x = bl + 16 + 2 * (BTN + 6); break;  // whiteboard, next to the bell
        case B_COLOR: x = br - 16 - BTN; break;
        case B_PIN:   x = br - 16 - 2 * BTN - 6; break;
        case B_ADD:   x = br - 16 - 3 * BTN - 12; break;
        default:      x = br - 16 - 4 * BTN - 18; break;  // B_BIN, next to the add button
    }
    int y = (TOP_H - BTN) / 2;
    RECT r = {x, y, x + BTN, y + BTN};
    return r;
}

static int HitButton(POINT pt) {
    RECT rc = SelfRect();
    for (int id = B_CHECK; id <= B_COLOR; id++) {
        RECT r = BtnRect(id, rc);
        if (PtInRect(&r, pt)) return id;
    }
    return 0;
}

// the hit area of a tab includes the small gap below it, so clicks never fall in between
static int HitTab(POINT pt) {
    RECT s = SelfRect();
    for (int i = 0; i < (int)g_notes.size(); i++) {
        RECT r = TabRect(i, s.right);
        r.bottom = r.top + TabStride();
        if (PtInRect(&r, pt)) return i;
    }
    return -1;
}

// 1 = right edge of the note, 2 = bottom edge, 3 = corner
static int EdgeAt(POINT pt) {
    RECT s = SelfRect();
    int bl = BodyL(), br = BodyR(s.right);
    int r = (pt.x >= br - 8 && pt.x < br) ? 1 : 0;
    int b = (pt.y >= s.bottom - 8 && pt.x >= bl && pt.x < br) ? 2 : 0;
    return r | b;
}

// ---------- vector icons (GDI+, anti-aliased, colorful) ----------
static void RoundRectPath(G::GraphicsPath& p, float x, float y, float w, float h, float r) {
    float d = r * 2;
    p.AddArc(x, y, d, d, 180, 90);
    p.AddArc(x + w - d, y, d, d, 270, 90);
    p.AddArc(x + w - d, y + h - d, d, d, 0, 90);
    p.AddArc(x, y + h - d, d, d, 90, 90);
    p.CloseFigure();
}

static void FillPill(G::Graphics& g, const RECT& r, COLORREF c, float rad) {
    G::GraphicsPath p;
    RoundRectPath(p, (float)r.left, (float)r.top, (float)(r.right - r.left), (float)(r.bottom - r.top), rad);
    G::SolidBrush b(GC(c));
    g.FillPath(&b, &p);
}

// the Icon* functions draw in a 28x28 box whose origin is already translated

static void IconCheck(G::Graphics& g) {
    G::GraphicsPath p;
    RoundRectPath(p, 6.5f, 6.5f, 15.0f, 15.0f, 4.0f);
    G::SolidBrush b(G::Color(255, 96, 184, 128));
    g.FillPath(&b, &p);
    G::Pen pen(G::Color(255, 255, 255, 255), 2.2f);
    pen.SetStartCap(G::LineCapRound);
    pen.SetEndCap(G::LineCapRound);
    pen.SetLineJoin(G::LineJoinRound);
    G::PointF pts[3] = {G::PointF(10.3f, 14.2f), G::PointF(13.0f, 17.0f), G::PointF(18.0f, 11.2f)};
    g.DrawLines(&pen, pts, 3);
}

static void IconBell(G::Graphics& g) {
    G::SolidBrush gold(G::Color(255, 250, 190, 60));
    G::SolidBrush deep(G::Color(255, 235, 165, 40));
    g.FillEllipse(&gold, 8.0f, 5.5f, 12.0f, 12.0f);  // dome
    G::PointF body[4] = {G::PointF(8.2f, 12.0f), G::PointF(19.8f, 12.0f), G::PointF(22.6f, 19.2f),
                         G::PointF(5.4f, 19.2f)};
    g.FillPolygon(&gold, body, 4);                    // flared lower body
    G::GraphicsPath rim;
    RoundRectPath(rim, 4.6f, 18.4f, 18.8f, 2.8f, 1.4f);
    g.FillPath(&deep, &rim);
    g.FillEllipse(&deep, 12.6f, 3.2f, 2.8f, 2.8f);    // knob
    G::SolidBrush clap(G::Color(255, 200, 120, 30));
    g.FillEllipse(&clap, 11.8f, 21.4f, 4.4f, 3.6f);   // clapper
    G::Pen hi(G::Color(160, 255, 255, 255), 1.4f);
    hi.SetStartCap(G::LineCapRound);
    hi.SetEndCap(G::LineCapRound);
    g.DrawLine(&hi, 11.2f, 10.0f, 10.4f, 14.8f);      // highlight
}

// a small whiteboard on two legs, with a red squiggle on it
static void IconBoard(G::Graphics& g) {
    G::GraphicsPath bd;
    RoundRectPath(bd, 4.5f, 5.5f, 19.0f, 14.0f, 3.0f);
    G::SolidBrush white(G::Color(255, 255, 255, 255));
    g.FillPath(&white, &bd);
    G::Pen frame(G::Color(255, 110, 140, 185), 1.6f);
    frame.SetStartCap(G::LineCapRound);
    frame.SetEndCap(G::LineCapRound);
    g.DrawPath(&frame, &bd);
    G::Pen scribble(G::Color(255, 229, 75, 75), 1.8f);
    scribble.SetStartCap(G::LineCapRound);
    scribble.SetEndCap(G::LineCapRound);
    scribble.SetLineJoin(G::LineJoinRound);
    G::PointF w[5] = {G::PointF(8.5f, 15.0f), G::PointF(11.0f, 10.5f), G::PointF(14.0f, 15.5f),
                      G::PointF(16.8f, 11.0f), G::PointF(19.5f, 14.0f)};
    g.DrawLines(&scribble, w, 5);
    g.DrawLine(&frame, 9.5f, 19.5f, 7.5f, 24.0f);
    g.DrawLine(&frame, 18.5f, 19.5f, 20.5f, 24.0f);
}

// red bin (delete the current note)
static void IconTrash(G::Graphics& g) {
    g.TranslateTransform(14.0f, 14.5f);
    g.ScaleTransform(1.2f, 1.2f);
    G::SolidBrush body(G::Color(255, 232, 112, 112));
    G::SolidBrush lid(G::Color(255, 205, 80, 80));
    G::PointF b[4] = {G::PointF(-4.5f, -1.5f), G::PointF(4.5f, -1.5f), G::PointF(3.6f, 6.0f), G::PointF(-3.6f, 6.0f)};
    g.FillPolygon(&body, b, 4);
    G::GraphicsPath l;
    RoundRectPath(l, -6.0f, -4.6f, 12.0f, 2.4f, 1.2f);
    g.FillPath(&lid, &l);
    G::GraphicsPath hdl;
    RoundRectPath(hdl, -2.2f, -6.8f, 4.4f, 2.4f, 1.0f);
    g.FillPath(&lid, &hdl);
    G::Pen w(G::Color(200, 255, 255, 255), 1.0f);
    g.DrawLine(&w, -1.5f, 0.5f, -1.3f, 4.5f);
    g.DrawLine(&w, 1.5f, 0.5f, 1.3f, 4.5f);
}

static void IconPlus(G::Graphics& g) {
    G::SolidBrush b(G::Color(255, 90, 160, 225));
    g.FillEllipse(&b, 6.0f, 6.0f, 16.0f, 16.0f);
    G::Pen pen(G::Color(255, 255, 255, 255), 2.2f);
    pen.SetStartCap(G::LineCapRound);
    pen.SetEndCap(G::LineCapRound);
    g.DrawLine(&pen, 14.0f, 10.5f, 14.0f, 17.5f);
    g.DrawLine(&pen, 10.5f, 14.0f, 17.5f, 14.0f);
}

static void IconPin(G::Graphics& g, bool pinned) {
    g.TranslateTransform(14.0f, 14.0f);
    if (!pinned) g.RotateTransform(-35.0f);  // tilted when not pinned, upright when pinned
    g.TranslateTransform(-14.0f, -14.0f);
    G::SolidBrush red(G::Color(255, 240, 95, 95));
    G::Pen redPen(G::Color(255, 240, 95, 95), 1.2f);
    redPen.SetLineJoin(G::LineJoinRound);
    G::GraphicsPath cap;
    RoundRectPath(cap, 9.0f, 3.0f, 10.0f, 3.6f, 1.6f);
    g.FillPath(&red, &cap);
    G::PointF body[8] = {G::PointF(10.5f, 6.5f),  G::PointF(17.5f, 6.5f),  G::PointF(18.2f, 13.5f),
                         G::PointF(21.5f, 16.5f), G::PointF(22.2f, 18.5f), G::PointF(5.8f, 18.5f),
                         G::PointF(6.5f, 16.5f),  G::PointF(9.8f, 13.5f)};
    g.FillPolygon(&red, body, 8);
    g.DrawPolygon(&redPen, body, 8);
    G::Pen needle(G::Color(255, 120, 122, 130), 2.0f);
    needle.SetEndCap(G::LineCapRound);
    g.DrawLine(&needle, 14.0f, 18.5f, 14.0f, 25.0f);
}

static void IconPalette(G::Graphics& g, COLORREF holeColor) {
    G::SolidBrush base(G::Color(255, 244, 214, 170));
    G::Pen outline(G::Color(255, 210, 175, 125), 1.0f);
    g.FillEllipse(&base, 4.0f, 5.0f, 20.0f, 18.0f);
    g.DrawEllipse(&outline, 4.0f, 5.0f, 20.0f, 18.0f);
    G::SolidBrush hole(GC(holeColor));
    g.FillEllipse(&hole, 15.5f, 15.5f, 5.5f, 5.5f);
    G::SolidBrush red(G::Color(255, 235, 90, 90)), yellow(G::Color(255, 250, 200, 60)),
        green(G::Color(255, 110, 190, 120)), blue(G::Color(255, 90, 150, 230));
    g.FillEllipse(&red, 7.5f, 9.0f, 4.0f, 4.0f);
    g.FillEllipse(&yellow, 13.0f, 7.0f, 4.0f, 4.0f);
    g.FillEllipse(&green, 18.0f, 9.5f, 4.0f, 4.0f);
    g.FillEllipse(&blue, 7.0f, 14.5f, 4.0f, 4.0f);
}

// ---------- layered (per-pixel alpha) rendering ----------
typedef void (*PaintFn)(G::Graphics&, int, int);

// W and H must be the real size of the window, so the window is never resized by this call
static void RenderLayered(HWND hwnd, int W, int H, PaintFn fn) {
    if (!hwnd || W <= 0 || H <= 0) return;
    HDC screen = GetDC(nullptr);
    HDC mem = CreateCompatibleDC(screen);
    BITMAPINFO bi = {};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = W;
    bi.bmiHeader.biHeight = -H;  // top-down
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    HBITMAP dib = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (dib && bits) {
        HGDIOBJ old = SelectObject(mem, dib);
        memset(bits, 0, (size_t)W * H * 4);
        {
            G::Bitmap bmp(W, H, W * 4, PixelFormat32bppPARGB, (BYTE*)bits);
            G::Graphics gfx(&bmp);
            fn(gfx, W, H);
        }
        POINT src = {0, 0};
        SIZE sz = {W, H};
        BLENDFUNCTION bf = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
        UpdateLayeredWindow(hwnd, screen, nullptr, &sz, mem, &src, 0, &bf, ULW_ALPHA);
        SelectObject(mem, old);
    }
    if (dib) DeleteObject(dib);
    DeleteDC(mem);
    ReleaseDC(nullptr, screen);
}

static void DrawScrollThumb(G::Graphics& g, int W, int H) {
    if (!EditAlive()) return;
    int total = (int)SendMessageW(g_edit, EM_GETLINECOUNT, 0, 0);
    RECT er;
    GetClientRect(g_edit, &er);
    int vis = er.bottom / g_lineH;
    if (vis < 1) vis = 1;
    if (total <= vis) return;
    int first = (int)SendMessageW(g_edit, EM_GETFIRSTVISIBLELINE, 0, 0);
    int maxFirst = total - vis;
    if (first > maxFirst) first = maxFirst;
    int trackTop = TOP_H + 10, trackH = H - TOP_H - 10 - 18;
    int thumbH = trackH * vis / total;
    if (thumbH < 24) thumbH = 24;
    int y = trackTop + (trackH - thumbH) * first / maxFirst;
    G::GraphicsPath p;
    RoundRectPath(p, (float)(BodyR(W) - 13), (float)y, 3.0f, (float)thumbH, 1.5f);
    G::SolidBrush b(GC(Mix(g_bodyShown, g_textShown, 32)));
    g.FillPath(&b, &p);
}

// ---------- index-divider tabs ----------

// ============================================================================
//  >>> TAB SIZE (4/4): TAB SHAPE <<<
//  Drawn as a tab sticking out to the LEFT of the note (right tabs are the
//  same shape, mirrored in DrawTab):
//    f = radius of the curved shoulders where the tab meets the note (max 7)
//    r = radius of the outer rounded corners (max 8)
//    T = taper: positive = the outer end is a bit shorter than the base
//  The overall width and height of a tab come from TabRect() above.
// ============================================================================
static void TabPath(G::GraphicsPath& p, float xl, float xr, float top, float bot, float T) {
    float w = xr - xl;
    float f = (w * 0.42f < 7.0f) ? w * 0.42f : 7.0f;  // shoulder radius
    float r = (w * 0.42f < 8.0f) ? w * 0.42f : 8.0f;  // outer corner radius
    const float E = 8.0f;                              // runs under the note, hidden
    p.StartFigure();
    p.AddLine(xr + E, top - f, xr, top - f);
    p.AddArc(xr - 2 * f, top - 2 * f, 2 * f, 2 * f, 0.0f, 90.0f);
    p.AddLine(xr - f, top, xl + r, top + T);
    p.AddArc(xl, top + T, 2 * r, 2 * r, 270.0f, -90.0f);
    p.AddLine(xl, top + T + r, xl, bot - T - r);
    p.AddArc(xl, bot - T - 2 * r, 2 * r, 2 * r, 180.0f, -90.0f);
    p.AddLine(xl + r, bot - T, xr - f, bot);
    p.AddArc(xr - 2 * f, bot, 2 * f, 2 * f, 270.0f, 90.0f);
    p.AddLine(xr, bot + f, xr + E, bot + f);
    p.CloseFigure();
}

static void DrawTab(G::Graphics& g, int i, int W) {
    RECT t = TabRect(i, W);
    int ax = TabAttachX(W);
    float w = (float)(t.right - t.left);
    // the path is built as a left-facing tab; for right tabs it is mirrored around the note edge
    float xr = (float)ax, xl = xr - w;
    G::GraphicsPath p;
    TabPath(p, xl, xr, (float)t.top, (float)t.bottom, 3.0f);
    if (g_tabsRight) {
        G::Matrix m(-1.0f, 0.0f, 0.0f, 1.0f, 2.0f * ax, 0.0f);
        p.Transform(&m);
    }
    COLORREF c = g_tabShown[i];
    G::SolidBrush tb(GC(c));
    g.FillPath(&tb, &p);
    G::Pen op(GC(Mix(c, RGB(0, 0, 0), 14)), 1.0f);
    g.DrawPath(&op, &p);

    if (TAB_NUMBERS) {
        G::FontFamily ff(L"Segoe UI");
        G::Font f(&ff, 12.0f, G::FontStyleBold, G::UnitPixel);
        G::StringFormat sf;
        sf.SetAlignment(G::StringAlignmentCenter);
        sf.SetLineAlignment(G::StringAlignmentCenter);
        G::SolidBrush nb(GC(TextColorOf(g_notes[i])));
        wchar_t num[8];
        wsprintfW(num, L"%d", i + 1);
        G::RectF rf((float)t.left, (float)t.top, w, (float)(t.bottom - t.top));
        g.DrawString(num, -1, &f, rf, &sf, &nb);
    }
}

static void PaintMain(G::Graphics& g, int W, int H) {
    if (g_notes.empty()) return;
    g.SetSmoothingMode(G::SmoothingModeAntiAlias);
    g.SetTextRenderingHint(G::TextRenderingHintAntiAlias);
    RECT rc = {0, 0, W, H};
    int n = (int)g_notes.size();
    int bl = BodyL(), br = BodyR(W), ax = TabAttachX(W);

    // almost invisible strips in the gaps between tabs, so the mouse does not fall through
    for (int i = 0; i + 1 < n; i++) {
        RECT a = TabRect(i, W), b = TabRect(i + 1, W);
        G::SolidBrush gap(G::Color(3, 0, 0, 0));
        if (g_tabsRight) {
            int right = a.right > b.right ? a.right : b.right;
            g.FillRectangle(&gap, ax, (int)a.bottom, right - ax, (int)(b.top - a.bottom));
        } else {
            int left = a.left < b.left ? a.left : b.left;
            g.FillRectangle(&gap, left, (int)a.bottom, ax - left, (int)(b.top - a.bottom));
        }
    }

    // the note body outline; it is also used to cut the tabs, so that the inner end of a
    // tab never shows through the (see-through) body
    G::GraphicsPath body;
    RoundRectPath(body, (float)bl, 0.0f, (float)(W - g_strip), (float)H, (float)RADIUS);

    // tabs (the selected tab is drawn last)
    g.SetClip(&body, G::CombineModeExclude);
    if (g_tabAlpha >= 100) {
        for (int i = 0; i < n; i++)
            if (i != g_active) DrawTab(g, i, W);
        DrawTab(g, g_active, W);
    } else {
        // glass tabs: draw them solid on a separate layer first, then blend the whole layer
        // once, so tabs that overlap each other do not get darker where they meet
        G::Bitmap layer(W, H, PixelFormat32bppARGB);
        {
            G::Graphics lg(&layer);
            lg.SetSmoothingMode(G::SmoothingModeAntiAlias);
            for (int i = 0; i < n; i++)
                if (i != g_active) DrawTab(lg, i, W);
            DrawTab(lg, g_active, W);
        }
        G::ColorMatrix cm;
        memset(&cm, 0, sizeof(cm));
        cm.m[0][0] = cm.m[1][1] = cm.m[2][2] = cm.m[4][4] = 1.0f;
        cm.m[3][3] = g_tabAlpha / 100.0f;
        G::ImageAttributes ia;
        ia.SetColorMatrix(&cm, G::ColorMatrixFlagsDefault, G::ColorAdjustTypeBitmap);
        g.SetInterpolationMode(G::InterpolationModeNearestNeighbor);
        g.DrawImage(&layer, G::Rect(0, 0, W, H), 0, 0, W, H, G::UnitPixel, &ia);
    }
    g.ResetClip();

    // body
    G::SolidBrush bb(GC(g_bodyShown, g_bodyAlpha * 255 / 100));
    g.FillPath(&bb, &body);

    // top bar separator
    G::Pen sep(GC(Mix(g_bodyShown, RGB(0, 0, 0), 10)), 1.0f);
    g.DrawLine(&sep, (float)(bl + 16), TOP_H + 0.5f, (float)(br - 16), TOP_H + 0.5f);

    // buttons (small icons)
    for (int id = B_CHECK; id <= B_COLOR; id++) {
        RECT r = BtnRect(id, rc);
        COLORREF bg = (id == B_PIN && g_pinned) ? Mix(g_bodyShown, RGB(0, 0, 0), 14)
                                                : Mix(g_bodyShown, RGB(255, 255, 255), 45);
        FillPill(g, r, bg, 8.0f);
        g.TranslateTransform(r.left + BTN / 2.0f, r.top + BTN / 2.0f);
        g.ScaleTransform(0.78f, 0.78f);
        g.TranslateTransform(-14.0f, -14.0f);
        switch (id) {
            case B_CHECK: IconCheck(g); break;
            case B_BELL:  IconBell(g); break;
            case B_BOARD: IconBoard(g); break;
            case B_BIN:   IconTrash(g); break;
            case B_ADD:   IconPlus(g); break;
            case B_PIN:   IconPin(g, g_pinned); break;
            default:      IconPalette(g, bg); break;
        }
        g.ResetTransform();

        if (id == B_BELL && !g_reminders.empty()) {  // number of pending reminders
            G::SolidBrush red(G::Color(255, 235, 90, 90));
            g.FillEllipse(&red, (float)(r.right - 9), (float)(r.top - 4), 12.0f, 12.0f);
            G::FontFamily ff(L"Segoe UI");
            G::Font bf(&ff, 9.0f, G::FontStyleBold, G::UnitPixel);
            G::StringFormat sf;
            sf.SetAlignment(G::StringAlignmentCenter);
            sf.SetLineAlignment(G::StringAlignmentCenter);
            G::SolidBrush white(G::Color(255, 255, 255, 255));
            wchar_t cnt[8];
            int c = (int)g_reminders.size();
            wsprintfW(cnt, c > 9 ? L"9+" : L"%d", c);
            G::RectF rf((float)(r.right - 9), (float)(r.top - 4), 12.0f, 12.0f);
            g.DrawString(cnt, -1, &bf, rf, &sf, &white);
        }
    }

    DrawScrollThumb(g, W, H);
}

static void Render() {
    if (!g_hwnd) return;
    RECT wr;
    GetWindowRect(g_hwnd, &wr);
    RenderLayered(g_hwnd, wr.right - wr.left, wr.bottom - wr.top, PaintMain);
}

static void LayoutHost() {
    if (!g_host || !g_hwnd) return;
    RECT wr;
    GetWindowRect(g_hwnd, &wr);
    int W = wr.right - wr.left, H = wr.bottom - wr.top;
    SetWindowPos(g_host, nullptr, wr.left + BodyL() + 14, wr.top + TOP_H + 10,
                 W - g_strip - 14 - 24, H - TOP_H - 10 - 18, SWP_NOZORDER | SWP_NOACTIVATE);
}

// ---------- smooth color transitions ----------
static int StepCh(int cur, int target) {
    int d = target - cur;
    if (d > -3 && d < 3) return target;
    int s = d * 22 / 100;  // move 22% of the remaining distance each frame
    if (s == 0) s = (d > 0) ? 1 : -1;
    return cur + s;
}

static COLORREF StepColor(COLORREF c, COLORREF t) {
    return RGB(StepCh(GetRValue(c), GetRValue(t)), StepCh(GetGValue(c), GetGValue(t)),
               StepCh(GetBValue(c), GetBValue(t)));
}

// jump straight to the real colors (no fade)
static void SnapTabs() {
    for (int i = 0; i < (int)g_notes.size() && i < MAX_NOTES; i++) g_tabShown[i] = TabColorOf(g_notes[i]);
}

static void SnapColors() {
    if (g_notes.empty()) return;
    g_bodyShown = g_notes[g_active].color;
    g_textShown = TextColorOf(g_notes[g_active]);
    SnapTabs();
}

// one animation frame; returns true while something is still moving
static bool StepColors() {
    if (g_notes.empty()) return false;
    bool moving = false;
    COLORREF nb = StepColor(g_bodyShown, g_notes[g_active].color);
    COLORREF nt = StepColor(g_textShown, TextColorOf(g_notes[g_active]));
    if (nb != g_bodyShown || nt != g_textShown) moving = true;
    g_bodyShown = nb;
    g_textShown = nt;
    for (int i = 0; i < (int)g_notes.size() && i < MAX_NOTES; i++) {
        COLORREF nx = StepColor(g_tabShown[i], TabColorOf(g_notes[i]));
        if (nx != g_tabShown[i]) moving = true;
        g_tabShown[i] = nx;
    }
    return moving;
}

static bool ColorsSettled() {
    if (g_notes.empty()) return true;
    if (g_bodyShown != g_notes[g_active].color) return false;
    if (g_textShown != TextColorOf(g_notes[g_active])) return false;
    for (int i = 0; i < (int)g_notes.size() && i < MAX_NOTES; i++)
        if (g_tabShown[i] != TabColorOf(g_notes[i])) return false;
    return true;
}

// the text box paints with this brush, so it follows the fading body color.
// The text window is color-keyed with the same color: everything painted in the body
// color is see-through, so the glass body shows through behind the text (the letters stay solid).
static void UpdateBrush() {
    if (g_bgBrush) DeleteObject(g_bgBrush);
    g_bgBrush = CreateSolidBrush(g_bodyShown);
    if (g_host) InvalidateRect(g_host, nullptr, TRUE);
    if (EditAlive()) {
        InvalidateRect(g_edit, nullptr, TRUE);
        UpdateWindow(g_edit);  // repaint now, so the new key color matches the new paint
    }
    if (g_host) SetLayeredWindowAttributes(g_host, g_bodyShown, 0, LWA_COLORKEY);
}

// call after any color change: fades to the new colors
static void StartColorAnim() {
    if (ColorsSettled()) {
        UpdateBrush();
        Render();
        return;
    }
    if (!g_colorAnimRunning && g_hwnd) {
        SetTimer(g_hwnd, ID_COLOR_TIMER, 15, nullptr);
        g_colorAnimRunning = true;
    }
}

static void ApplyTheme() { StartColorAnim(); }

// ---------- actions ----------
static void SwitchTab(int t) {
    SyncFromEdit();
    g_active = t;
    SetWindowTextW(g_edit, g_notes[g_active].text.c_str());
    ApplyTheme();
}

static void AddNote() {
    if ((int)g_notes.size() >= MAX_NOTES) { MessageBeep(MB_ICONEXCLAMATION); return; }
    SyncFromEdit();
    Note n;
    n.color = NOTE_COLORS[g_notes.size() % PALETTE_N];  // each new note gets the next color
    n.textColor = CLR_INVALID;
    n.tabColor = CLR_INVALID;  // tab follows the note color
    g_notes.push_back(n);
    SnapTabs();  // the new tab appears in its color right away
    SwitchTab((int)g_notes.size() - 1);
    SetFocus(g_edit);
    SaveAll();
}

static void DeleteNote(int t) {
    SyncFromEdit();
    if (g_notes.size() == 1) {
        g_notes[0].text.clear();  // last note: just clear it
    } else {
        g_notes.erase(g_notes.begin() + t);
        if (g_active > t) g_active--;
        else if (g_active >= (int)g_notes.size()) g_active = (int)g_notes.size() - 1;
    }
    SnapTabs();  // tabs moved up, so no fading for them
    SetWindowTextW(g_edit, g_notes[g_active].text.c_str());
    ApplyTheme();
    SaveAll();
}

// the checkbox button: adds a box to the current line, or removes it if the line already has one
static void AddCheckbox() {
    DWORD s = 0, e = 0;
    SendMessageW(g_edit, EM_GETSEL, (WPARAM)&s, (LPARAM)&e);
    int line = (int)SendMessageW(g_edit, EM_LINEFROMCHAR, s, 0);
    int start = (int)SendMessageW(g_edit, EM_LINEINDEX, line, 0);
    wchar_t c = LineFirstChar(line);
    if (c == CH_OFF || c == CH_ON) {
        // the line already has a box: remove it (and the space after it)
        std::wstring t = GetEditText();
        int n = 1;
        if (start + 1 < (int)t.size() && t[start + 1] == L' ') n = 2;
        SendMessageW(g_edit, EM_SETSEL, start, start + n);
        SendMessageW(g_edit, EM_REPLACESEL, TRUE, (LPARAM)L"");
        InvalidateRect(g_edit, nullptr, TRUE);  // repaint so the line through the text goes away
    } else {
        SendMessageW(g_edit, EM_SETSEL, start, start);
        wchar_t box[3] = {CH_OFF, L' ', 0};
        SendMessageW(g_edit, EM_REPLACESEL, TRUE, (LPARAM)box);
    }
    SetFocus(g_edit);
}

static void TogglePin() {
    g_pinned = !g_pinned;
    SetWindowPos(g_hwnd, g_pinned ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    Render();
    SaveAll();
}

// ---------- keyboard shortcut (from the mod settings) ----------
static void ApplyHotkey() {
    UINT mods = MOD_NOREPEAT, vk = 'N';
    if (Wh_GetIntSetting(L"hotkey.ctrl")) mods |= MOD_CONTROL;
    if (Wh_GetIntSetting(L"hotkey.alt")) mods |= MOD_ALT;
    if (Wh_GetIntSetting(L"hotkey.shift")) mods |= MOD_SHIFT;
    if (Wh_GetIntSetting(L"hotkey.win")) mods |= MOD_WIN;
    if (!(mods & (MOD_CONTROL | MOD_ALT | MOD_SHIFT | MOD_WIN))) mods |= MOD_CONTROL | MOD_ALT;

    PCWSTR orig = Wh_GetStringSetting(L"hotkey.key");
    PCWSTR k = orig;
    if (k) {
        while (*k == L' ') k++;
        if ((k[0] == L'F' || k[0] == L'f') && k[1] >= L'0' && k[1] <= L'9') {
            int num = k[1] - L'0';
            if (k[2] >= L'0' && k[2] <= L'9') num = num * 10 + (k[2] - L'0');
            if (num >= 1 && num <= 24) vk = VK_F1 + num - 1;
        } else if (k[0] >= L'a' && k[0] <= L'z') {
            vk = k[0] - L'a' + L'A';
        } else if ((k[0] >= L'A' && k[0] <= L'Z') || (k[0] >= L'0' && k[0] <= L'9')) {
            vk = k[0];
        }
    }
    if (orig) Wh_FreeStringSetting(orig);

    UnregisterHotKey(g_hwnd, HOTKEY_ID);
    if (!RegisterHotKey(g_hwnd, HOTKEY_ID, mods, vk)) MessageBeep(MB_ICONEXCLAMATION);  // already taken
}

static void RenderRemind();

// the settings were saved: new shortcut, tab side / size, notepad size, time format and alarm tune
static void ApplySettingsChange() {
    bool oldRight = g_tabsRight;
    int oldStrip = g_strip, oldCfgW = g_cfgW, oldCfgH = g_cfgH;
    ReadLayoutSettings();
    ApplyHotkey();

    // changed the tune, volume or file: play it once as a preview
    std::wstring sig = AlarmSignature();
    if (sig != g_alarmSig) {
        g_alarmSig = sig;
        PlayAlarmTune(1);
    }

    RECT wr;
    GetWindowRect(g_hwnd, &wr);
    int nx = wr.left, nw = wr.right - wr.left, nh = wr.bottom - wr.top;
    // keep the note body where it is on screen when the tab side or strip width changes
    int oldBodyL = oldRight ? 0 : oldStrip;
    int newBodyL = g_tabsRight ? 0 : g_strip;
    nx += oldBodyL - newBodyL;
    if (g_cfgW != oldCfgW) nw = g_cfgW;
    if (g_cfgH != oldCfgH) nh = g_cfgH;
    if (nw < MIN_W) nw = MIN_W;
    if (nh < MinH()) nh = MinH();
    SetWindowPos(g_hwnd, nullptr, nx, wr.top, nw, nh, SWP_NOZORDER | SWP_NOACTIVATE);
    LayoutHost();
    Render();
    RenderRemind();  // an open reminder popup picks up a new time format right away
    SaveAll();
}

// ---------- reminders: adding ----------
static void AddReminder(const std::wstring& text, ULONGLONG when, COLORREF color) {
    Reminder r;
    r.text = text;
    r.when = when;
    r.color = color;
    InsertReminderSorted(r);
    SaveReminders();
    Render();  // updates the number on the bell
}

// the line the cursor is on, or the selected text
static std::wstring ReminderTextFromEdit() {
    if (!EditAlive()) return L"";
    DWORD s = 0, e = 0;
    SendMessageW(g_edit, EM_GETSEL, (WPARAM)&s, (LPARAM)&e);
    std::wstring t = GetEditText();
    if (s > t.size()) s = (DWORD)t.size();
    if (e > t.size()) e = (DWORD)t.size();
    std::wstring seg;
    if (e > s) {
        seg = t.substr(s, e - s);
    } else {
        size_t a = (s == 0) ? std::wstring::npos : t.rfind(L'\n', s - 1);
        size_t start = (a == std::wstring::npos) ? 0 : a + 1;
        size_t b = t.find_first_of(L"\r\n", s);
        if (b == std::wstring::npos) b = t.size();
        seg = t.substr(start, b - start);
    }
    for (auto& ch : seg)
        if (ch == L'\r' || ch == L'\n' || ch == L'\t') ch = L' ';
    size_t i = 0;
    while (i < seg.size() && (seg[i] == L' ' || seg[i] == CH_OFF || seg[i] == CH_ON)) i++;
    seg = seg.substr(i);
    while (!seg.empty() && seg.back() == L' ') seg.pop_back();
    if (seg.size() > 160) seg = seg.substr(0, 160);
    return seg;
}

// ---------- notification toast ----------
static RECT ToastSnoozeRect() { RECT r = {TOAST_M + 60, TOAST_M + 62, TOAST_M + 164, TOAST_M + 88}; return r; }
static RECT ToastDoneRect() { RECT r = {TOAST_M + 172, TOAST_M + 62, TOAST_M + 236, TOAST_M + 88}; return r; }
static RECT ToastCloseRect() { RECT r = {TOAST_M + TOAST_W - 30, TOAST_M + 8, TOAST_M + TOAST_W - 10, TOAST_M + 28}; return r; }

static int ToastHit(POINT pt) {
    RECT a = ToastSnoozeRect(), b = ToastDoneRect(), c = ToastCloseRect();
    if (PtInRect(&a, pt)) return 1;
    if (PtInRect(&b, pt)) return 2;
    if (PtInRect(&c, pt)) return 3;
    return 0;
}

static void ToastPaint(G::Graphics& g, int W, int H) {
    Toast* t = g_paintToast;
    if (!t) return;
    g.SetSmoothingMode(G::SmoothingModeAntiAlias);
    g.SetTextRenderingHint(G::TextRenderingHintAntiAlias);

    // soft shadow
    for (int i = 9; i >= 1; i--) {
        G::GraphicsPath sp;
        RoundRectPath(sp, (float)(TOAST_M - i), (float)(TOAST_M - i + 3), (float)(TOAST_W + 2 * i),
                      (float)(TOAST_H + 2 * i), (float)(14 + i));
        G::SolidBrush sb(G::Color(5, 40, 30, 20));
        g.FillPath(&sb, &sp);
    }

    // card
    G::GraphicsPath card;
    RoundRectPath(card, (float)TOAST_M, (float)TOAST_M, (float)TOAST_W, (float)TOAST_H, 14.0f);
    G::SolidBrush bg(G::Color(255, 253, 251, 247));
    g.FillPath(&bg, &card);
    G::Pen border(G::Color(255, 232, 224, 210), 1.0f);
    g.DrawPath(&border, &card);

    // bell on a circle in the note's color
    G::SolidBrush circ(GC(t->color));
    g.FillEllipse(&circ, (float)(TOAST_M + 14), (float)(TOAST_M + 14), 36.0f, 36.0f);
    g.TranslateTransform((float)(TOAST_M + 14 + 18), (float)(TOAST_M + 14 + 18));
    g.TranslateTransform(-14.0f, -14.0f);
    IconBell(g);
    g.ResetTransform();

    G::FontFamily ff(L"Segoe UI");
    G::Font small(&ff, 11.0f, G::FontStyleBold, G::UnitPixel);
    G::Font body(&ff, 13.0f, G::FontStyleRegular, G::UnitPixel);
    G::SolidBrush gray(G::Color(255, 160, 150, 138));
    G::SolidBrush dark(G::Color(255, 72, 64, 56));

    std::wstring head = L"Reminder  \u00B7  " + WhenStr(t->when);
    G::RectF hr((float)(TOAST_M + 60), (float)(TOAST_M + 10), (float)(TOAST_W - 100), 16.0f);
    G::StringFormat one;
    one.SetFormatFlags(G::StringFormatFlagsNoWrap);
    one.SetTrimming(G::StringTrimmingEllipsisCharacter);
    g.DrawString(head.c_str(), -1, &small, hr, &one, &gray);

    G::RectF tr((float)(TOAST_M + 60), (float)(TOAST_M + 28), (float)(TOAST_W - 60 - 16), 34.0f);
    G::StringFormat wrap;
    wrap.SetFormatFlags(G::StringFormatFlagsLineLimit);
    wrap.SetTrimming(G::StringTrimmingEllipsisWord);
    g.DrawString(t->text.c_str(), -1, &body, tr, &wrap, &dark);

    G::StringFormat center;
    center.SetAlignment(G::StringAlignmentCenter);
    center.SetLineAlignment(G::StringAlignmentCenter);

    // snooze button
    RECT sr = ToastSnoozeRect();
    FillPill(g, sr, t->hover == 1 ? RGB(232, 226, 214) : RGB(243, 239, 230), 12.0f);
    G::RectF srf((float)sr.left, (float)sr.top, (float)(sr.right - sr.left), (float)(sr.bottom - sr.top));
    g.DrawString(L"Snooze 10 min", -1, &small, srf, &center, &dark);

    // done button
    RECT dr = ToastDoneRect();
    FillPill(g, dr, t->hover == 2 ? RGB(70, 140, 210) : RGB(90, 160, 225), 12.0f);
    G::RectF drf((float)dr.left, (float)dr.top, (float)(dr.right - dr.left), (float)(dr.bottom - dr.top));
    G::SolidBrush white(G::Color(255, 255, 255, 255));
    g.DrawString(L"Done", -1, &small, drf, &center, &white);

    // close cross
    RECT cr = ToastCloseRect();
    float cx = (cr.left + cr.right) / 2.0f, cy = (cr.top + cr.bottom) / 2.0f;
    if (t->hover == 3) {
        G::SolidBrush hb(G::Color(255, 240, 234, 222));
        g.FillEllipse(&hb, cx - 10.0f, cy - 10.0f, 20.0f, 20.0f);
    }
    G::Pen xp(t->hover == 3 ? G::Color(255, 90, 80, 70) : G::Color(255, 170, 160, 148), 1.6f);
    xp.SetStartCap(G::LineCapRound);
    xp.SetEndCap(G::LineCapRound);
    g.DrawLine(&xp, cx - 4.0f, cy - 4.0f, cx + 4.0f, cy + 4.0f);
    g.DrawLine(&xp, cx - 4.0f, cy + 4.0f, cx + 4.0f, cy - 4.0f);
}

static void RenderToast(Toast* t) {
    g_paintToast = t;
    RenderLayered(t->hwnd, TOAST_W + 2 * TOAST_M, TOAST_H + 2 * TOAST_M, ToastPaint);
    g_paintToast = nullptr;
}

static void PlaceToast(Toast* t, int index) {
    RECT wa;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    int fx = wa.right - 16 - TOAST_W - TOAST_M;
    int fy = wa.bottom - 16 - TOAST_H - TOAST_M - index * (TOAST_H + 10);
    int off = (100 - t->anim) * (100 - t->anim) * 360 / 10000;  // slides in from the right
    SetWindowPos(t->hwnd, HWND_TOPMOST, fx + off, fy, 0, 0, SWP_NOSIZE | SWP_NOACTIVATE);
}

static void RelayoutToasts() {
    for (int i = 0; i < (int)g_toasts.size(); i++) PlaceToast(g_toasts[i], i);
}

static void CloseToast(Toast* t) {
    for (size_t i = 0; i < g_toasts.size(); i++) {
        if (g_toasts[i] == t) {
            g_toasts.erase(g_toasts.begin() + i);
            break;
        }
    }
    if (g_toasts.empty()) StopAlarmTune();  // the last notification is gone, so the tune stops
    HWND h = t->hwnd;
    SetWindowLongPtrW(h, GWLP_USERDATA, 0);
    DestroyWindow(h);
    delete t;
    RelayoutToasts();
}

static void DestroyAllToasts() {
    while (!g_toasts.empty()) CloseToast(g_toasts.back());
}

static LRESULT CALLBACK ToastProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    Toast* t = (Toast*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    switch (msg) {
    case WM_ERASEBKGND:
        return 1;

    case WM_PAINT:
        ValidateRect(hwnd, nullptr);
        return 0;

    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;  // clicking the toast never steals focus

    case WM_TIMER:
        if (t && wp == 1) {
            t->anim += 9;
            if (t->anim >= 100) {
                t->anim = 100;
                KillTimer(hwnd, 1);
            }
            for (int i = 0; i < (int)g_toasts.size(); i++)
                if (g_toasts[i] == t) PlaceToast(t, i);
        }
        return 0;

    case WM_MOUSEMOVE: {
        if (!t) return 0;
        POINT pt = {(short)LOWORD(lp), (short)HIWORD(lp)};
        int h = ToastHit(pt);
        if (h != t->hover) {
            t->hover = h;
            RenderToast(t);
        }
        if (!t->tracking) {
            TRACKMOUSEEVENT tme = {sizeof(tme), TME_LEAVE, hwnd, 0};
            TrackMouseEvent(&tme);
            t->tracking = true;
        }
        return 0;
    }

    case WM_MOUSELEAVE:
        if (t) {
            t->tracking = false;
            if (t->hover != 0) {
                t->hover = 0;
                RenderToast(t);
            }
        }
        return 0;

    case WM_SETCURSOR:
        if (t && t->hover) {
            SetCursor(LoadCursor(nullptr, IDC_HAND));
            return TRUE;
        }
        break;

    case WM_LBUTTONDOWN: {
        if (!t) return 0;
        POINT pt = {(short)LOWORD(lp), (short)HIWORD(lp)};
        int h = ToastHit(pt);
        if (h == 1) {  // snooze: remind again in 10 minutes
            std::wstring text = t->text;
            COLORREF color = t->color;
            CloseToast(t);
            AddReminder(text, FloorMin(NowFT()) + 10 * FT_MIN, color);
        } else if (h == 2 || h == 3) {
            CloseToast(t);
        }
        return 0;
    }
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static void ShowToast(const std::wstring& text, ULONGLONG when, COLORREF color) {
    Toast* t = new Toast();
    t->text = text;
    t->when = when;
    t->color = color;
    t->hwnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE,
                              L"WhToast", L"", WS_POPUP, 0, 0, TOAST_W + 2 * TOAST_M, TOAST_H + 2 * TOAST_M,
                              nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (!t->hwnd) {
        delete t;
        return;
    }
    SetWindowLongPtrW(t->hwnd, GWLP_USERDATA, (LONG_PTR)t);
    g_toasts.push_back(t);
    RenderToast(t);
    RelayoutToasts();
    ShowWindow(t->hwnd, SW_SHOWNOACTIVATE);
    SetTimer(t->hwnd, 1, 15, nullptr);
    PlayAlarmTune(0);  // the alarm tune (settings: Alarm tune)
}

// ---------- reminder popup (bell button) ----------
enum { RH_NONE = 0, RH_HUP, RH_HDN, RH_MUP, RH_MDN, RH_AMPM, RH_CHIP0 = 10, RH_SET = 20, RH_DEL0 = 30 };

struct RemLay {
    RECT preview, card, hUp, hDn, mUp, mDn, hNum, mNum, ampm, chip[4], setBtn;
};

// Layout of the reminder popup, top to bottom:
//   header 12..34 | text field 42..68 | time card 78..176 | chips 188..214 |
//   Set button 224..258 | "Upcoming" label 270 | list rows from 292
static RemLay RemLayout() {
    RemLay L;
    int cx = REM_W / 2, hx = cx - 42, mx = cx + 42;
    L.preview = {14, 42, REM_W - 14, 68};
    L.card = {14, 78, REM_W - 14, 176};
    L.hUp = {hx - 18, 84, hx + 18, 100};
    L.hNum = {hx - 34, 100, hx + 34, 138};
    L.hDn = {hx - 18, 138, hx + 18, 154};
    L.mUp = {mx - 18, 84, mx + 18, 100};
    L.mNum = {mx - 34, 100, mx + 34, 138};
    L.mDn = {mx - 18, 138, mx + 18, 154};
    L.ampm = {mx + 38, 108, mx + 84, 130};  // AM / PM button (12-hour clock only)
    int cw = (REM_W - 28 - 18) / 4;
    for (int i = 0; i < 4; i++) {
        int x = 14 + i * (cw + 6);
        L.chip[i] = {x, 188, x + cw, 214};
    }
    L.setBtn = {14, 224, REM_W - 14, 258};
    return L;
}

static int RemVisibleRows() {
    int n = (int)g_reminders.size();
    return n > 4 ? 4 : n;
}

static int RemHeight() {
    int n = RemVisibleRows();
    return n == 0 ? 274 : 292 + n * 26 + 14;
}

static RECT RemRowRect(int i) {
    RECT r = {14, 292 + i * 26, REM_W - 14, 292 + i * 26 + 26};
    return r;
}

static int RemHitTest(POINT pt) {
    RemLay L = RemLayout();
    if (PtInRect(&L.hUp, pt)) return RH_HUP;
    if (PtInRect(&L.hDn, pt)) return RH_HDN;
    if (PtInRect(&L.mUp, pt)) return RH_MUP;
    if (PtInRect(&L.mDn, pt)) return RH_MDN;
    if (g_hour12 && PtInRect(&L.ampm, pt)) return RH_AMPM;
    for (int i = 0; i < 4; i++)
        if (PtInRect(&L.chip[i], pt)) return RH_CHIP0 + i;
    if (PtInRect(&L.setBtn, pt)) return RH_SET;
    int n = RemVisibleRows();
    for (int i = 0; i < n; i++) {
        RECT row = RemRowRect(i);
        RECT del = {row.right - 26, row.top, row.right, row.bottom};
        if (PtInRect(&del, pt)) return RH_DEL0 + i;
    }
    return RH_NONE;
}

static void ClampRemTarget() {
    ULONGLONG minT = FloorMin(NowFT()) + FT_MIN;
    if (g_remTarget < minT) g_remTarget = minT;
}

static void DrawChevron(G::Graphics& g, const RECT& r, bool up, bool hot) {
    float cx = (r.left + r.right) / 2.0f, cy = (r.top + r.bottom) / 2.0f;
    G::SolidBrush b(hot ? G::Color(255, 90, 80, 70) : G::Color(255, 160, 150, 138));
    if (up) {
        G::PointF p[3] = {G::PointF(cx - 5, cy + 3), G::PointF(cx + 5, cy + 3), G::PointF(cx, cy - 3)};
        g.FillPolygon(&b, p, 3);
    } else {
        G::PointF p[3] = {G::PointF(cx - 5, cy - 3), G::PointF(cx + 5, cy - 3), G::PointF(cx, cy + 3)};
        g.FillPolygon(&b, p, 3);
    }
}

static void RemPaint(G::Graphics& g, int W, int H) {
    g.SetSmoothingMode(G::SmoothingModeAntiAlias);
    g.SetTextRenderingHint(G::TextRenderingHintAntiAlias);

    G::GraphicsPath bp;
    RoundRectPath(bp, 0.5f, 0.5f, W - 1.0f, H - 1.0f, 14.0f);
    G::SolidBrush bg(G::Color(255, 253, 251, 247));
    g.FillPath(&bg, &bp);
    G::Pen bpen(G::Color(255, 232, 224, 210), 1.0f);
    g.DrawPath(&bpen, &bp);

    G::FontFamily ff(L"Segoe UI");
    G::Font title(&ff, 13.0f, G::FontStyleBold, G::UnitPixel);
    G::Font label(&ff, 12.0f, G::FontStyleBold, G::UnitPixel);
    G::Font small(&ff, 11.0f, G::FontStyleBold, G::UnitPixel);
    G::Font text(&ff, 12.0f, G::FontStyleRegular, G::UnitPixel);
    G::Font big(&ff, 32.0f, G::FontStyleBold, G::UnitPixel);
    G::SolidBrush gray(G::Color(255, 160, 150, 138));
    G::SolidBrush mid(G::Color(255, 130, 120, 108));
    G::SolidBrush dark(G::Color(255, 72, 64, 56));
    G::SolidBrush white(G::Color(255, 255, 255, 255));

    G::StringFormat left;
    left.SetLineAlignment(G::StringAlignmentCenter);
    G::StringFormat center;
    center.SetAlignment(G::StringAlignmentCenter);
    center.SetLineAlignment(G::StringAlignmentCenter);
    G::StringFormat chipFmt;  // never wraps, so "Tomorrow" stays on one line
    chipFmt.SetAlignment(G::StringAlignmentCenter);
    chipFmt.SetLineAlignment(G::StringAlignmentCenter);
    chipFmt.SetFormatFlags(G::StringFormatFlagsNoWrap);
    chipFmt.SetTrimming(G::StringTrimmingNone);
    G::StringFormat ell;
    ell.SetLineAlignment(G::StringAlignmentCenter);
    ell.SetFormatFlags(G::StringFormatFlagsNoWrap);
    ell.SetTrimming(G::StringTrimmingEllipsisCharacter);

    RemLay L = RemLayout();
    int cx = W / 2;

    // header: small bell + title
    g.TranslateTransform(12.0f, 8.0f);
    g.ScaleTransform(0.8f, 0.8f);
    IconBell(g);
    g.ResetTransform();
    g.DrawString(L"Remind me", -1, &title, G::RectF(40.0f, 12.0f, 160.0f, 22.0f), &left, &dark);

    // the line that will become the reminder, in a soft field
    bool noText = g_remText.empty();
    std::wstring prev = noText ? L"Write a line in the note first" : g_remText;
    FillPill(g, L.preview, RGB(244, 240, 232), 10.0f);
    G::RectF pr((float)L.preview.left + 12.0f, (float)L.preview.top,
                (float)(L.preview.right - L.preview.left) - 24.0f, (float)(L.preview.bottom - L.preview.top));
    g.DrawString(prev.c_str(), -1, &text, pr, &ell, noText ? &gray : &mid);

    // time card
    FillPill(g, L.card, RGB(247, 243, 235), 14.0f);
    SYSTEMTIME st = FtToSt(g_remTarget);
    wchar_t hh[8], mm[8];
    int dispH = (int)st.wHour;
    if (g_hour12) {
        dispH %= 12;
        if (dispH == 0) dispH = 12;
    }
    wsprintfW(hh, g_hour12 ? L"%d" : L"%02d", dispH);
    wsprintfW(mm, L"%02d", (int)st.wMinute);
    g.DrawString(hh, -1, &big, G::RectF((float)L.hNum.left, (float)L.hNum.top, 68.0f, 38.0f), &center, &dark);
    g.DrawString(mm, -1, &big, G::RectF((float)L.mNum.left, (float)L.mNum.top, 68.0f, 38.0f), &center, &dark);
    g.DrawString(L":", -1, &big, G::RectF((float)(cx - 8), (float)L.hNum.top - 2.0f, 16.0f, 38.0f), &center, &gray);
    if (g_hour12) {  // AM / PM button: click it to flip between morning and evening
        FillPill(g, L.ampm, g_remHover == RH_AMPM ? RGB(226, 219, 205) : RGB(236, 230, 218), 9.0f);
        G::RectF ar((float)L.ampm.left, (float)L.ampm.top, (float)(L.ampm.right - L.ampm.left),
                    (float)(L.ampm.bottom - L.ampm.top));
        g.DrawString(st.wHour >= 12 ? L"PM" : L"AM", -1, &small, ar, &center, &dark);
    }
    DrawChevron(g, L.hUp, true, g_remHover == RH_HUP);
    DrawChevron(g, L.hDn, false, g_remHover == RH_HDN);
    DrawChevron(g, L.mUp, true, g_remHover == RH_MUP);
    DrawChevron(g, L.mDn, false, g_remHover == RH_MDN);
    std::wstring day = DayLong(g_remTarget);
    g.DrawString(day.c_str(), -1, &small,
                 G::RectF((float)L.card.left, 156.0f, (float)(L.card.right - L.card.left), 18.0f), &center, &mid);

    // quick chips
    const wchar_t* chipText[4] = {L"+10 min", L"+30 min", L"+1 hour", L"Tomorrow"};
    for (int i = 0; i < 4; i++) {
        bool hot = (g_remHover == RH_CHIP0 + i);
        FillPill(g, L.chip[i], hot ? RGB(234, 228, 216) : RGB(244, 240, 232), 11.0f);
        G::RectF rf((float)L.chip[i].left, (float)L.chip[i].top,
                    (float)(L.chip[i].right - L.chip[i].left), (float)(L.chip[i].bottom - L.chip[i].top));
        g.DrawString(chipText[i], -1, &small, rf, &chipFmt, &dark);
    }

    // set button
    COLORREF sc = noText ? RGB(214, 208, 198) : (g_remHover == RH_SET ? RGB(70, 140, 210) : RGB(90, 160, 225));
    FillPill(g, L.setBtn, sc, 16.0f);
    G::RectF sf((float)L.setBtn.left, (float)L.setBtn.top, (float)(L.setBtn.right - L.setBtn.left),
                (float)(L.setBtn.bottom - L.setBtn.top));
    g.DrawString(L"Set reminder", -1, &label, sf, &center, &white);

    // upcoming reminders
    int n = RemVisibleRows();
    if (n > 0) {
        g.DrawString(L"Upcoming", -1, &label, G::RectF(14.0f, 268.0f, 150.0f, 20.0f), &left, &gray);
        for (int i = 0; i < n; i++) {
            RECT row = RemRowRect(i);
            std::wstring when = WhenStr(g_reminders[i].when);
            float tw = g_hour12 ? 94.0f : 74.0f;  // the 12-hour clock needs a wider time column
            g.DrawString(when.c_str(), -1, &small, G::RectF((float)row.left, (float)row.top, tw, 26.0f), &ell, &dark);
            g.DrawString(g_reminders[i].text.c_str(), -1, &text,
                         G::RectF((float)row.left + tw + 4.0f, (float)row.top,
                                  (float)(row.right - row.left) - tw - 4.0f - 28.0f, 26.0f),
                         &ell, &mid);
            float dx = (float)(row.right - 13), dy = (row.top + row.bottom) / 2.0f;
            bool hot = (g_remHover == RH_DEL0 + i);
            if (hot) {
                G::SolidBrush hb(G::Color(255, 240, 234, 222));
                g.FillEllipse(&hb, dx - 10.0f, dy - 10.0f, 20.0f, 20.0f);
            }
            G::Pen xp(hot ? G::Color(255, 200, 80, 80) : G::Color(255, 170, 160, 148), 1.6f);
            xp.SetStartCap(G::LineCapRound);
            xp.SetEndCap(G::LineCapRound);
            g.DrawLine(&xp, dx - 3.5f, dy - 3.5f, dx + 3.5f, dy + 3.5f);
            g.DrawLine(&xp, dx - 3.5f, dy + 3.5f, dx + 3.5f, dy - 3.5f);
        }
    }
}

static void RenderRemind() {
    if (g_remPopup) RenderLayered(g_remPopup, REM_W, RemHeight(), RemPaint);
}

static void RemResizeAndRender() {
    if (!g_remPopup) return;
    SetWindowPos(g_remPopup, nullptr, 0, 0, REM_W, RemHeight(), SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    RenderRemind();
}

static void RemSetReminder(HWND hwnd) {
    if (g_remText.empty()) {
        MessageBeep(MB_ICONEXCLAMATION);
        return;
    }
    ClampRemTarget();
    AddReminder(g_remText, g_remTarget, g_notes[g_active].color);
    DestroyWindow(hwnd);
    if (g_edit) SetFocus(g_edit);
}

static LRESULT CALLBACK RemindProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_ERASEBKGND:
        return 1;

    case WM_PAINT:
        ValidateRect(hwnd, nullptr);
        return 0;

    case WM_MOUSEMOVE: {
        POINT pt = {(short)LOWORD(lp), (short)HIWORD(lp)};
        int h = RemHitTest(pt);
        if (h != g_remHover) {
            g_remHover = h;
            RenderRemind();
        }
        if (!g_remTracking) {
            TRACKMOUSEEVENT tme = {sizeof(tme), TME_LEAVE, hwnd, 0};
            TrackMouseEvent(&tme);
            g_remTracking = true;
        }
        return 0;
    }

    case WM_MOUSELEAVE:
        g_remTracking = false;
        if (g_remHover != 0) {
            g_remHover = 0;
            RenderRemind();
        }
        return 0;

    case WM_SETCURSOR:
        if (g_remHover != 0) {
            SetCursor(LoadCursor(nullptr, IDC_HAND));
            return TRUE;
        }
        break;

    case WM_MOUSEWHEEL: {  // wheel over the hours or the minutes
        POINT pt;
        GetCursorPos(&pt);
        ScreenToClient(hwnd, &pt);
        ULONGLONG step = (pt.x < REM_W / 2) ? 60 * FT_MIN : 5 * FT_MIN;
        if ((short)HIWORD(wp) > 0) g_remTarget += step;
        else if (g_remTarget > step) g_remTarget -= step;
        ClampRemTarget();
        RenderRemind();
        return 0;
    }

    case WM_LBUTTONDOWN: {
        POINT pt = {(short)LOWORD(lp), (short)HIWORD(lp)};
        int h = RemHitTest(pt);
        if (h == RH_HUP) g_remTarget += 60 * FT_MIN;
        else if (h == RH_HDN) g_remTarget = (g_remTarget > 60 * FT_MIN) ? g_remTarget - 60 * FT_MIN : g_remTarget;
        else if (h == RH_MUP) g_remTarget += 5 * FT_MIN;
        else if (h == RH_MDN) g_remTarget = (g_remTarget > 5 * FT_MIN) ? g_remTarget - 5 * FT_MIN : g_remTarget;
        else if (h == RH_AMPM) {  // flip AM <-> PM without picking a time in the past
            ULONGLONG half = 12 * 60 * FT_MIN;
            ULONGLONG minT = FloorMin(NowFT()) + FT_MIN;
            SYSTEMTIME cs = FtToSt(g_remTarget);
            if (cs.wHour >= 12 && g_remTarget >= minT + half) g_remTarget -= half;
            else g_remTarget += half;
        }
        else if (h == RH_CHIP0) g_remTarget = FloorMin(NowFT()) + 10 * FT_MIN;
        else if (h == RH_CHIP0 + 1) g_remTarget = FloorMin(NowFT()) + 30 * FT_MIN;
        else if (h == RH_CHIP0 + 2) g_remTarget = FloorMin(NowFT()) + 60 * FT_MIN;
        else if (h == RH_CHIP0 + 3) {  // tomorrow at 9:00
            SYSTEMTIME st = FtToSt(NowFT());
            st.wHour = 9;
            st.wMinute = 0;
            st.wSecond = 0;
            st.wMilliseconds = 0;
            FILETIME ft;
            SystemTimeToFileTime(&st, &ft);
            g_remTarget = (((ULONGLONG)ft.dwHighDateTime << 32) | ft.dwLowDateTime) + FT_DAY;
        } else if (h == RH_SET) {
            RemSetReminder(hwnd);
            return 0;
        } else if (h >= RH_DEL0) {
            int idx = h - RH_DEL0;
            if (idx >= 0 && idx < (int)g_reminders.size()) {
                g_reminders.erase(g_reminders.begin() + idx);
                SaveReminders();
                Render();
                RemResizeAndRender();
            }
            return 0;
        } else {
            return 0;
        }
        ClampRemTarget();
        RenderRemind();
        return 0;
    }

    case WM_KEYDOWN:
        if (wp == VK_ESCAPE) DestroyWindow(hwnd);
        else if (wp == VK_RETURN) RemSetReminder(hwnd);
        return 0;

    case WM_ACTIVATE:
        if (LOWORD(wp) == WA_INACTIVE) DestroyWindow(hwnd);  // click outside closes it
        return 0;

    case WM_DESTROY:
        g_remPopup = nullptr;
        g_remHover = 0;
        g_remTracking = false;
        g_remClosedAt = GetTickCount();
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static void OpenRemindPopup() {
    if (g_remPopup) { DestroyWindow(g_remPopup); return; }
    if (GetTickCount() - g_remClosedAt < 250) return;  // the click that just closed it

    g_remText = ReminderTextFromEdit();
    ULONGLONG t = FloorMin(NowFT()) + 30 * FT_MIN;  // default: in about 30 minutes, on a 5-minute mark
    SYSTEMTIME st = FtToSt(t);
    t += (ULONGLONG)((5 - (int)(st.wMinute % 5)) % 5) * FT_MIN;
    g_remTarget = t;
    g_remHover = 0;

    RECT rc = SelfRect();
    RECT b = BtnRect(B_BELL, rc);
    RECT wr;
    GetWindowRect(g_hwnd, &wr);
    int H = RemHeight();
    POINT p = {wr.left + b.left, wr.top + b.bottom + 8};

    MONITORINFO mi = {};
    mi.cbSize = sizeof(mi);
    GetMonitorInfoW(MonitorFromWindow(g_hwnd, MONITOR_DEFAULTTONEAREST), &mi);
    if (p.x + REM_W > mi.rcWork.right) p.x = mi.rcWork.right - REM_W;
    if (p.x < mi.rcWork.left) p.x = mi.rcWork.left;
    if (p.y + H > mi.rcWork.bottom) p.y = wr.top + b.top - H - 8;
    if (p.y < mi.rcWork.top) p.y = mi.rcWork.top;

    g_remPopup = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_TOPMOST, L"WhRemindPopup", L"",
                                 WS_POPUP, p.x, p.y, REM_W, H, g_hwnd, nullptr,
                                 GetModuleHandleW(nullptr), nullptr);
    if (!g_remPopup) return;
    RenderRemind();
    ShowWindow(g_remPopup, SW_SHOW);
    SetForegroundWindow(g_remPopup);
    SetFocus(g_remPopup);
}

// when a reminder is due: show the notification and drop it from the list
static void CheckReminders() {
    ULONGLONG now = NowFT();
    bool changed = false;
    while (!g_reminders.empty() && g_reminders[0].when <= now) {
        Reminder r = g_reminders[0];
        g_reminders.erase(g_reminders.begin());
        changed = true;
        ShowToast(r.text, r.when, r.color);
    }
    if (changed) {
        SaveReminders();
        Render();
        RemResizeAndRender();
    }
}

// ---------- edit control subclass ----------

// draws a line through the words of every ticked item (lines that start with the ticked box)
static void DrawStrikes(HWND h) {
    int len = GetWindowTextLengthW(h);
    if (len < 3) return;
    std::wstring t(len + 1, L'\0');
    GetWindowTextW(h, &t[0], len + 1);
    t.resize(len);
    if (t.find(CH_ON) == std::wstring::npos) return;  // nothing ticked

    HDC dc = GetDC(h);
    HGDIOBJ oldFont = SelectObject(dc, g_font);
    RECT cr;
    GetClientRect(h, &cr);
    int lineH = g_lineH > 0 ? g_lineH : 20;
    int total = (int)SendMessageW(h, EM_GETLINECOUNT, 0, 0);
    int first = (int)SendMessageW(h, EM_GETFIRSTVISIBLELINE, 0, 0);
    int vis = cr.bottom / lineH + 2;

    HPEN pen = CreatePen(PS_SOLID, STRIKE_W, Mix(g_textShown, g_bodyShown, 15));
    HGDIOBJ oldPen = SelectObject(dc, pen);
    for (int i = first; i < total && i < first + vis; i++) {
        int start = (int)SendMessageW(h, EM_LINEINDEX, i, 0);
        if (start < 0 || start >= len) continue;
        int n = (int)SendMessageW(h, EM_LINELENGTH, start, 0);
        if (n <= 0) continue;

        // does the paragraph this (possibly wrapped) line belongs to start with a ticked box?
        int p = start;
        while (p > 0 && t[p - 1] != L'\n') p--;
        if (t[p] != CH_ON) continue;

        int skip = (p == start) ? 2 : 0;  // leave the box and the space after it alone
        while (n > skip && t[start + n - 1] == L' ') n--;
        if (n <= skip) continue;

        LRESULT pos = SendMessageW(h, EM_POSFROMCHAR, start, 0);
        int px = (short)LOWORD(pos), py = (short)HIWORD(pos);
        SIZE s0 = {0, 0}, s1 = {0, 0};
        if (skip) GetTextExtentPoint32W(dc, t.c_str() + start, skip, &s0);
        GetTextExtentPoint32W(dc, t.c_str() + start, n, &s1);
        int y = py + lineH / 2 + 1;
        MoveToEx(dc, px + s0.cx, y, nullptr);
        LineTo(dc, px + s1.cx, y);
    }
    SelectObject(dc, oldPen);
    DeleteObject(pen);
    SelectObject(dc, oldFont);
    ReleaseDC(h, dc);
}

// ---- clicking a checkbox ----
// pe = a point in the text box (client coordinates). Returns the line number if the point is
// on the box of a checkbox line, otherwise -1.
static int CheckboxLineAt(POINT pe) {
    if (!EditAlive() || pe.x < 0 || pe.x >= 30 || pe.y < 0) return -1;
    LRESULT r = SendMessageW(g_edit, EM_CHARFROMPOS, 0, MAKELPARAM(pe.x, pe.y));
    int line = HIWORD(r);
    wchar_t c = LineFirstChar(line);
    if (c != CH_OFF && c != CH_ON) return -1;
    int st = (int)SendMessageW(g_edit, EM_LINEINDEX, line, 0);
    LRESULT p = SendMessageW(g_edit, EM_POSFROMCHAR, st, 0);
    int py = (short)HIWORD(p);
    if (pe.y >= py && pe.y < py + g_lineH) return line;
    return -1;
}

// ticks / unticks the checkbox on that line (the selection stays where it was)
static void ToggleCheckLine(int line) {
    wchar_t c = LineFirstChar(line);
    if (c != CH_OFF && c != CH_ON) return;
    int st = (int)SendMessageW(g_edit, EM_LINEINDEX, line, 0);
    DWORD s = 0, e = 0;
    SendMessageW(g_edit, EM_GETSEL, (WPARAM)&s, (LPARAM)&e);
    SendMessageW(g_edit, EM_SETSEL, st, st + 1);
    wchar_t n[2] = {c == CH_OFF ? CH_ON : CH_OFF, 0};
    SendMessageW(g_edit, EM_REPLACESEL, TRUE, (LPARAM)n);
    SendMessageW(g_edit, EM_SETSEL, s, e);
    InvalidateRect(g_edit, nullptr, TRUE);  // repaint so the line through the text appears / goes away
}

// same test for a point in the note window (the see-through text window lets clicks fall through)
static bool CheckboxAtMain(POINT pt) {
    RECT ta = TextAreaRect();
    if (!PtInRect(&ta, pt)) return false;
    POINT pe = {pt.x - ta.left, pt.y - ta.top};
    return CheckboxLineAt(pe) >= 0;
}

static LRESULT CALLBACK EditProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_SETCURSOR && LOWORD(l) == HTCLIENT) {  // hand pointer over a checkbox
        POINT cp;
        GetCursorPos(&cp);
        ScreenToClient(h, &cp);
        if (CheckboxLineAt(cp) >= 0) {
            SetCursor(LoadCursor(nullptr, IDC_HAND));
            return TRUE;
        }
    }
    if (m == WM_LBUTTONDOWN) {  // click on a checkbox: tick / untick it
        POINT cp = {(short)LOWORD(l), (short)HIWORD(l)};
        int cl = CheckboxLineAt(cp);
        if (cl >= 0) {
            ToggleCheckLine(cl);
            return 0;
        }
    }
    if (m == WM_PAINT) {  // normal painting first, then the lines over the ticked items
        LRESULT r = CallWindowProcW(g_editProc, h, m, w, l);
        DrawStrikes(h);
        return r;
    }
    if (m == WM_MOUSEWHEEL) {  // no native scrollbar, so scroll by hand
        int delta = (short)HIWORD(w);
        SendMessageW(h, EM_LINESCROLL, 0, -delta / 40);
        return 0;
    }
    if (m == WM_LBUTTONDOWN && (short)LOWORD(l) < 30) {
        LRESULT r = SendMessageW(h, EM_CHARFROMPOS, 0, l);
        int line = HIWORD(r);
        wchar_t c = LineFirstChar(line);
        if (c == CH_OFF || c == CH_ON) {
            int st = (int)SendMessageW(h, EM_LINEINDEX, line, 0);
            LRESULT p = SendMessageW(h, EM_POSFROMCHAR, st, 0);
            int py = (short)HIWORD(p), my = (short)HIWORD(l);
            if (my >= py && my < py + g_lineH) {
                DWORD s = 0, e = 0;
                SendMessageW(h, EM_GETSEL, (WPARAM)&s, (LPARAM)&e);
                SendMessageW(h, EM_SETSEL, st, st + 1);
                wchar_t n[2] = {c == CH_OFF ? CH_ON : CH_OFF, 0};
                SendMessageW(h, EM_REPLACESEL, TRUE, (LPARAM)n);
                SendMessageW(h, EM_SETSEL, s, e);
                InvalidateRect(h, nullptr, TRUE);  // repaint everything so the line appears / goes away
                return 0;
            }
        }
    }
    if (m == WM_CHAR && w == L'\r') {
        DWORD s = 0, e = 0;
        SendMessageW(h, EM_GETSEL, (WPARAM)&s, (LPARAM)&e);
        int line = (int)SendMessageW(h, EM_LINEFROMCHAR, s, 0);
        wchar_t c = LineFirstChar(line);
        if (c == CH_OFF || c == CH_ON) {
            int st = (int)SendMessageW(h, EM_LINEINDEX, line, 0);
            int len = (int)SendMessageW(h, EM_LINELENGTH, st, 0);
            if (len <= 2) {  // empty item: remove the box and end the list
                SendMessageW(h, EM_SETSEL, st, st + len);
                SendMessageW(h, EM_REPLACESEL, TRUE, (LPARAM)L"");
            } else {
                wchar_t nl[6] = {L'\r', L'\n', CH_OFF, L' ', 0};
                SendMessageW(h, EM_REPLACESEL, TRUE, (LPARAM)nl);
            }
            InvalidateRect(h, nullptr, TRUE);
            return 0;
        }
    }
    return CallWindowProcW(g_editProc, h, m, w, l);
}

// ---------- text box host window ----------
static LRESULT CALLBACK HostProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_SIZE:
        if (g_edit) MoveWindow(g_edit, 0, 0, LOWORD(lp), HIWORD(lp), TRUE);
        return 0;
    case WM_ERASEBKGND: {
        RECT rc;
        GetClientRect(hwnd, &rc);
        FillRect((HDC)wp, &rc, g_bgBrush);
        return 1;
    }
    case WM_CTLCOLOREDIT: {
        HDC dc = (HDC)wp;
        SetTextColor(dc, g_textShown);
        SetBkColor(dc, g_bodyShown);
        return (LRESULT)g_bgBrush;
    }
    case WM_COMMAND:
        if (HIWORD(wp) == EN_CHANGE && g_hwnd) SetTimer(g_hwnd, ID_SAVE_TIMER, 800, nullptr);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

// ---------- color popup ----------
static RECT PopItemRect(int idx) {
    int sec = idx / SW_N, k = idx % SW_N, row = k / POP_COLS, col = k % POP_COLS;
    int y0 = POP_PAD + sec * POP_SEC + POP_LABEL_H;
    int x = POP_PAD + col * (POP_SW + POP_GAP);
    int y = y0 + row * (POP_SW + POP_GAP);
    RECT r = {x, y, x + POP_SW, y + POP_SW};
    return r;
}

static int PopHit(POINT pt) {
    for (int idx = 0; idx < 3 * SW_N; idx++) {
        RECT r = PopItemRect(idx);
        InflateRect(&r, 3, 3);
        if (PtInRect(&r, pt)) return idx;
    }
    return -1;
}

// ---- glass sliders (0 = note opacity, 1 = tab opacity) ----
static int* SliderVal(int k) { return k == 0 ? &g_bodyAlpha : &g_tabAlpha; }

static int SliderX0() { return POP_PAD + 8; }          // left end of the track
static int SliderX1() { return POP_W - POP_PAD - 8; }  // right end of the track

static RECT PopSliderRect(int k) {
    int y = POP_SL_Y + k * POP_SL_H;
    RECT r = {POP_PAD, y + 16, POP_W - POP_PAD, y + 38};
    return r;
}

static int PopSliderHit(POINT pt) {
    for (int k = 0; k < 1; k++) {
        RECT r = PopSliderRect(k);
        if (PtInRect(&r, pt)) return k;
    }
    return -1;
}

// x position of the mouse -> opacity value
static void PopSliderSet(int k, int x) {
    int x0 = SliderX0(), x1 = SliderX1();
    x = ClampInt(x, x0, x1);
    int span = ALPHA_MIN > 100 ? 1 : (100 - ALPHA_MIN);
    int v = ALPHA_MIN + ((x - x0) * span + (x1 - x0) / 2) / (x1 - x0);
    (void)k;
    g_bodyAlpha = g_tabAlpha = ClampInt(v, ALPHA_MIN, 100);  // one slider controls both
}

static void PopupPaint(G::Graphics& g, int W, int H) {
    if (g_notes.empty()) return;
    Note& cur = g_notes[g_active];
    g.SetSmoothingMode(G::SmoothingModeAntiAlias);
    g.SetTextRenderingHint(G::TextRenderingHintAntiAlias);

    G::GraphicsPath bp;
    RoundRectPath(bp, 0.5f, 0.5f, W - 1.0f, H - 1.0f, 14.0f);
    G::SolidBrush bg(G::Color(255, 253, 251, 247));
    g.FillPath(&bg, &bp);
    G::Pen bpen(G::Color(255, 232, 224, 210), 1.0f);
    g.DrawPath(&bpen, &bp);

    G::FontFamily ff(L"Segoe UI");
    G::Font font(&ff, 12.0f, G::FontStyleBold, G::UnitPixel);
    G::SolidBrush labelBrush(G::Color(255, 160, 150, 138));
    G::StringFormat left;
    left.SetLineAlignment(G::StringAlignmentCenter);
    const wchar_t* names[3] = {L"Note", L"Text", L"Tab"};
    for (int s = 0; s < 3; s++) {
        G::RectF lr((float)POP_PAD, (float)(POP_PAD + s * POP_SEC), 100.0f, (float)POP_LABEL_H);
        g.DrawString(names[s], -1, &font, lr, &left, &labelBrush);
    }

    G::StringFormat center;
    center.SetAlignment(G::StringAlignmentCenter);
    center.SetLineAlignment(G::StringAlignmentCenter);
    G::SolidBrush autoBrush(G::Color(255, 100, 90, 80));

    for (int idx = 0; idx < 3 * SW_N; idx++) {
        RECT r = PopItemRect(idx);
        int k = idx % SW_N;
        COLORREF c;
        bool sel;
        bool isAuto = (idx == SW_N);        // text: automatic
        bool isMatch = (idx == 2 * SW_N);   // tab: same as the note
        if (idx < SW_N) { c = NOTE_COLORS[k]; sel = (cur.color == c); }
        else if (idx < 2 * SW_N) { c = TEXT_COLORS[k]; sel = (cur.textColor == c); }
        else { c = isMatch ? cur.color : TAB_COLORS[k]; sel = (cur.tabColor == TAB_COLORS[k]); }

        float grow = (idx == g_popHover) ? 1.5f : 0.0f;
        float x = r.left - grow, y = r.top - grow, s = POP_SW + grow * 2;
        G::SolidBrush fill(isAuto ? G::Color(255, 240, 236, 228) : GC(c));
        g.FillEllipse(&fill, x, y, s, s);
        G::Pen ring(isAuto ? G::Color(255, 205, 196, 182) : GC(Mix(c, RGB(0, 0, 0), 18)), 1.0f);
        g.DrawEllipse(&ring, x, y, s, s);
        if (sel) {
            G::Pen selPen(G::Color(255, 120, 108, 96), 2.0f);
            g.DrawEllipse(&selPen, x - 3.5f, y - 3.5f, s + 7.0f, s + 7.0f);
        }
        if (isAuto || isMatch) {
            G::RectF rf((float)r.left, (float)r.top, (float)POP_SW, (float)POP_SW);
            g.DrawString(isAuto ? L"A" : L"=", -1, &font, rf, &center, &autoBrush);
        }
    }

    // glass sliders: how see-through the note and the tabs are
    G::StringFormat rightFmt;
    rightFmt.SetAlignment(G::StringAlignmentFar);
    rightFmt.SetLineAlignment(G::StringAlignmentCenter);
    const wchar_t* sNames[1] = {L"Glass opacity"};
    float tx0 = (float)SliderX0(), tx1 = (float)SliderX1();
    for (int k = 0; k < 1; k++) {
        int y = POP_SL_Y + k * POP_SL_H;
        int v = *SliderVal(k);
        g.DrawString(sNames[k], -1, &font, G::RectF((float)POP_PAD, (float)y, 130.0f, 18.0f), &left, &labelBrush);
        std::wstring pct = std::to_wstring(v) + L"%";
        g.DrawString(pct.c_str(), -1, &font,
                     G::RectF((float)POP_PAD, (float)y, (float)(POP_W - 2 * POP_PAD), 18.0f), &rightFmt, &autoBrush);

        float cy = (float)(y + 27);
        float kx = tx0 + (tx1 - tx0) * (float)(v - ALPHA_MIN) / (float)(100 - ALPHA_MIN);

        G::GraphicsPath track;
        RoundRectPath(track, tx0, cy - 3.0f, tx1 - tx0, 6.0f, 3.0f);
        G::SolidBrush trackB(G::Color(255, 232, 226, 214));
        g.FillPath(&trackB, &track);

        float fw = kx - tx0;
        if (fw < 6.0f) fw = 6.0f;
        G::GraphicsPath filled;
        RoundRectPath(filled, tx0, cy - 3.0f, fw, 6.0f, 3.0f);
        G::SolidBrush fillB(G::Color(255, 90, 160, 225));
        g.FillPath(&fillB, &filled);

        bool hot = (g_popDrag == k);
        float kr = hot ? 9.0f : 8.0f;
        G::SolidBrush shadow(G::Color(40, 60, 40, 20));
        g.FillEllipse(&shadow, kx - kr, cy - kr + 1.5f, kr * 2, kr * 2);
        G::SolidBrush knob(G::Color(255, 255, 255, 255));
        g.FillEllipse(&knob, kx - kr, cy - kr, kr * 2, kr * 2);
        G::Pen knobPen(G::Color(255, 200, 190, 175), 1.0f);
        g.DrawEllipse(&knobPen, kx - kr, cy - kr, kr * 2, kr * 2);
    }
}

static void RenderPopup() {
    if (g_popup) RenderLayered(g_popup, POP_W, POP_H, PopupPaint);
}

// the glass sliders changed: show the new look straight away
static void AlphaChanged() {
    Render();
    RenderPopup();
}

static LRESULT CALLBACK PopupProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_ERASEBKGND:
        return 1;

    case WM_PAINT:
        ValidateRect(hwnd, nullptr);
        return 0;

    case WM_MOUSEMOVE: {
        POINT pt = {(short)LOWORD(lp), (short)HIWORD(lp)};
        if (g_popDrag >= 0) {  // dragging a glass slider
            PopSliderSet(g_popDrag, pt.x);
            AlphaChanged();
            return 0;
        }
        int h = PopHit(pt);
        if (h != g_popHover) {
            g_popHover = h;
            RenderPopup();
        }
        if (!g_popTracking) {
            TRACKMOUSEEVENT tme = {sizeof(tme), TME_LEAVE, hwnd, 0};
            TrackMouseEvent(&tme);
            g_popTracking = true;
        }
        return 0;
    }

    case WM_MOUSELEAVE:
        g_popTracking = false;
        if (g_popHover != -1) {
            g_popHover = -1;
            RenderPopup();
        }
        return 0;

    case WM_SETCURSOR:
        if (g_popDrag >= 0) {
            SetCursor(LoadCursor(nullptr, IDC_HAND));
            return TRUE;
        }
        if (g_popHover >= 0) {
            SetCursor(LoadCursor(nullptr, IDC_HAND));
            return TRUE;
        }
        {
            POINT cp;
            GetCursorPos(&cp);
            ScreenToClient(hwnd, &cp);
            if (PopSliderHit(cp) >= 0) {
                SetCursor(LoadCursor(nullptr, IDC_HAND));
                return TRUE;
            }
        }
        break;

    case WM_LBUTTONDOWN: {
        POINT pt = {(short)LOWORD(lp), (short)HIWORD(lp)};
        int sk = PopSliderHit(pt);
        if (sk >= 0) {  // start dragging a glass slider
            g_popDrag = sk;
            SetCapture(hwnd);
            PopSliderSet(sk, pt.x);
            AlphaChanged();
            return 0;
        }
        int idx = PopHit(pt);
        if (idx >= 0 && g_hwnd) {
            Note& n = g_notes[g_active];
            if (idx < SW_N) n.color = NOTE_COLORS[idx];
            else if (idx < 2 * SW_N) n.textColor = TEXT_COLORS[idx - SW_N];
            else n.tabColor = TAB_COLORS[idx - 2 * SW_N];  // first one = same as the note
            DestroyWindow(hwnd);
            ApplyTheme();
            SaveAll();
            if (g_edit) SetFocus(g_edit);
        }
        return 0;
    }

    case WM_LBUTTONUP:
        if (g_popDrag >= 0) {
            g_popDrag = -1;
            ReleaseCapture();
            RenderPopup();
            SaveAll();
        }
        return 0;

    case WM_CAPTURECHANGED:
        g_popDrag = -1;
        return 0;

    case WM_KEYDOWN:
        if (wp == VK_ESCAPE) DestroyWindow(hwnd);
        return 0;

    case WM_ACTIVATE:
        if (LOWORD(wp) == WA_INACTIVE) DestroyWindow(hwnd);  // click outside closes it
        return 0;

    case WM_DESTROY:
        g_popup = nullptr;
        g_popHover = -1;
        g_popDrag = -1;
        g_popTracking = false;
        g_popClosedAt = GetTickCount();
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static void OpenColorPopup() {
    if (g_popup) { DestroyWindow(g_popup); return; }
    if (GetTickCount() - g_popClosedAt < 250) return;  // the click that just closed it

    g_popDrag = -1;
    RECT rc = SelfRect();
    RECT b = BtnRect(B_COLOR, rc);
    RECT wr;
    GetWindowRect(g_hwnd, &wr);
    POINT p = {wr.left + b.right - POP_W, wr.top + b.bottom + 8};

    MONITORINFO mi = {};
    mi.cbSize = sizeof(mi);
    GetMonitorInfoW(MonitorFromWindow(g_hwnd, MONITOR_DEFAULTTONEAREST), &mi);
    if (p.x + POP_W > mi.rcWork.right) p.x = mi.rcWork.right - POP_W;
    if (p.x < mi.rcWork.left) p.x = mi.rcWork.left;
    if (p.y + POP_H > mi.rcWork.bottom) p.y = wr.top + b.top - POP_H - 8;
    if (p.y < mi.rcWork.top) p.y = mi.rcWork.top;

    g_popup = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_TOPMOST, L"WhColorPopup", L"",
                              WS_POPUP, p.x, p.y, POP_W, POP_H, g_hwnd, nullptr,
                              GetModuleHandleW(nullptr), nullptr);
    if (!g_popup) return;
    RenderPopup();
    ShowWindow(g_popup, SW_SHOW);
    SetForegroundWindow(g_popup);
    SetFocus(g_popup);
}

// ============================================================================
//  WHITEBOARD: a temporary drawing board in its own window.
//  Pens, shapes, colors, eraser. "Save image" writes a PNG to Pictures\Whiteboard
//  and copies the picture to the clipboard. Closing the board erases everything.
//  Move it by its title bar, resize it by dragging any edge or corner.
// ============================================================================
enum { BT_PEN = 0, BT_LINE, BT_ARROW, BT_RECT, BT_ELLIPSE, BT_TRI, BT_ERASER, BT_COUNT };
enum { BH_NONE = 0, BH_SAVE = 1, BH_CLEAR, BH_CLOSE, BH_CANVAS, BH_TOOL0 = 100, BH_COLOR0 = 200, BH_SIZE0 = 300 };

static const int BD_MIN_W = 610, BD_MIN_H = 400;       // smallest size of the board
static const int BD_TITLE_H = 38, BD_TOOL_H = 48, BD_PAD = 12;
static const int BD_NCOLORS = 8;
static const int BD_COLORS_X = BD_PAD + BT_COUNT * 34 + 14;
static const int BD_SIZES_X = BD_COLORS_X + BD_NCOLORS * 26 + 14;
static const COLORREF BD_COLORS[BD_NCOLORS] = {
    RGB(34, 34, 38),  RGB(229, 57, 53),  RGB(251, 140, 0),  RGB(253, 216, 53),
    RGB(67, 160, 71), RGB(30, 136, 229), RGB(142, 36, 170), RGB(121, 85, 72)};
static const float BD_SIZES[3] = {3.0f, 6.0f, 12.0f};  // pen widths (the eraser is 3x thicker)

static HWND g_board = nullptr;
static G::Bitmap* g_canvas = nullptr;   // the drawing itself; it only ever grows
static int g_canvasW = 0, g_canvasH = 0;
static int g_bdTool = BT_PEN, g_bdColor = 0, g_bdSize = 1;
static bool g_bdDrawing = false, g_bdTracking = false;
static G::PointF g_bdStart, g_bdLast, g_bdCur;  // in canvas coordinates
static int g_bdEdge = 0, g_bdHover = 0;
static RECT g_bdRect0;
static POINT g_bdPt0;
static std::wstring g_bdStatus;

static RECT BdSelf(HWND h) {
    RECT r = {0, 0, BD_MIN_W, BD_MIN_H};
    if (h) {
        GetWindowRect(h, &r);
        OffsetRect(&r, -r.left, -r.top);
    }
    return r;
}

static RECT BdCloseRect(int W) { RECT r = {W - BD_PAD - 26, 6, W - BD_PAD, 32}; return r; }
static RECT BdClearRect(int W) { RECT c = BdCloseRect(W); RECT r = {c.left - 8 - 62, 6, c.left - 8, 32}; return r; }
static RECT BdSaveRect(int W) { RECT c = BdClearRect(W); RECT r = {c.left - 8 - 104, 6, c.left - 8, 32}; return r; }
static RECT BdToolRect(int i) { RECT r = {BD_PAD + i * 34, BD_TITLE_H + 9, BD_PAD + i * 34 + 30, BD_TITLE_H + 39}; return r; }
static RECT BdColorRect(int i) { RECT r = {BD_COLORS_X + i * 26, BD_TITLE_H + 14, BD_COLORS_X + i * 26 + 20, BD_TITLE_H + 34}; return r; }
static RECT BdSizeRect(int i) { RECT r = {BD_SIZES_X + i * 34, BD_TITLE_H + 9, BD_SIZES_X + i * 34 + 30, BD_TITLE_H + 39}; return r; }
static RECT BdCanvasRect(int W, int H) { RECT r = {BD_PAD, BD_TITLE_H + BD_TOOL_H, W - BD_PAD, H - BD_PAD}; return r; }

static int BdHit(POINT pt, int W, int H) {
    RECT r;
    r = BdSaveRect(W);  if (PtInRect(&r, pt)) return BH_SAVE;
    r = BdClearRect(W); if (PtInRect(&r, pt)) return BH_CLEAR;
    r = BdCloseRect(W); if (PtInRect(&r, pt)) return BH_CLOSE;
    for (int i = 0; i < BT_COUNT; i++) {
        r = BdToolRect(i);
        if (PtInRect(&r, pt)) return BH_TOOL0 + i;
    }
    for (int i = 0; i < BD_NCOLORS; i++) {
        r = BdColorRect(i);
        InflateRect(&r, 3, 3);
        if (PtInRect(&r, pt)) return BH_COLOR0 + i;
    }
    for (int i = 0; i < 3; i++) {
        r = BdSizeRect(i);
        if (PtInRect(&r, pt)) return BH_SIZE0 + i;
    }
    r = BdCanvasRect(W, H);
    if (PtInRect(&r, pt)) return BH_CANVAS;
    return BH_NONE;
}

// which edge / corner of the board the point is on: 1 = left, 2 = right, 4 = top, 8 = bottom
static int BdEdgeAt(POINT pt, int W, int H) {
    const int E = 7, C = 16;
    bool cl = pt.x < C, cr = pt.x >= W - C, ct = pt.y < C, cb = pt.y >= H - C;
    if ((cl || cr) && (ct || cb)) return (cl ? 1 : 2) | (ct ? 4 : 8);
    int e = 0;
    if (pt.x < E) e |= 1;
    if (pt.x >= W - E) e |= 2;
    if (pt.y < E) e |= 4;
    if (pt.y >= H - E) e |= 8;
    return e;
}

// make sure the drawing is big enough for the current window (it never shrinks)
static void BdEnsureCanvas(int w, int h) {
    if (w < 1) w = 1;
    if (h < 1) h = 1;
    if (g_canvas && w <= g_canvasW && h <= g_canvasH) return;
    int nw = w > g_canvasW ? w : g_canvasW;
    int nh = h > g_canvasH ? h : g_canvasH;
    nw = (nw + 63) / 64 * 64;
    nh = (nh + 63) / 64 * 64;
    G::Bitmap* nb = new G::Bitmap(nw, nh, PixelFormat32bppPARGB);
    {
        G::Graphics ng(nb);
        ng.Clear(G::Color(255, 255, 255, 255));
        if (g_canvas)
            ng.DrawImage(g_canvas, G::Rect(0, 0, g_canvasW, g_canvasH), 0, 0, g_canvasW, g_canvasH, G::UnitPixel);
    }
    delete g_canvas;
    g_canvas = nb;
    g_canvasW = nw;
    g_canvasH = nh;
}

static COLORREF BdPenColor() { return g_bdTool == BT_ERASER ? RGB(255, 255, 255) : BD_COLORS[g_bdColor]; }
static float BdPenWidth() { return g_bdTool == BT_ERASER ? BD_SIZES[g_bdSize] * 3.0f : BD_SIZES[g_bdSize]; }

static void BdStyle(G::Pen& p) {
    p.SetStartCap(G::LineCapRound);
    p.SetEndCap(G::LineCapRound);
    p.SetLineJoin(G::LineJoinRound);
}

// draws one shape from corner a to corner b (also used for the live preview)
static void BdDrawShape(G::Graphics& g, int tool, G::PointF a, G::PointF b, COLORREF c, float w) {
    G::Pen pen(GC(c), w);
    BdStyle(pen);
    float x = a.X < b.X ? a.X : b.X, y = a.Y < b.Y ? a.Y : b.Y;
    float rw = fabsf(b.X - a.X), rh = fabsf(b.Y - a.Y);
    switch (tool) {
    case BT_LINE:
        g.DrawLine(&pen, a, b);
        break;
    case BT_ARROW: {
        g.DrawLine(&pen, a, b);
        float dx = b.X - a.X, dy = b.Y - a.Y, len = sqrtf(dx * dx + dy * dy);
        if (len > 2.0f) {
            float ux = dx / len, uy = dy / len;
            float hl = 12.0f + w * 1.6f, ang = 0.5f;  // arrow head, about 28 degrees
            float ca = cosf(ang), sa = sinf(ang);
            G::PointF p1(b.X - hl * (ux * ca - uy * sa), b.Y - hl * (uy * ca + ux * sa));
            G::PointF p2(b.X - hl * (ux * ca + uy * sa), b.Y - hl * (uy * ca - ux * sa));
            g.DrawLine(&pen, b, p1);
            g.DrawLine(&pen, b, p2);
        }
        break;
    }
    case BT_RECT:
        g.DrawRectangle(&pen, x, y, rw, rh);
        break;
    case BT_ELLIPSE:
        g.DrawEllipse(&pen, x, y, rw, rh);
        break;
    case BT_TRI: {
        G::PointF t[3] = {G::PointF(x + rw / 2.0f, y), G::PointF(x, y + rh), G::PointF(x + rw, y + rh)};
        g.DrawPolygon(&pen, t, 3);
        break;
    }
    }
}

// pen / eraser: one piece of the line, drawn straight into the drawing
static void BdStrokeSegment(G::PointF a, G::PointF b) {
    if (!g_canvas) return;
    G::Graphics cg(g_canvas);
    cg.SetSmoothingMode(G::SmoothingModeAntiAlias);
    G::Pen pen(GC(BdPenColor()), BdPenWidth());
    BdStyle(pen);
    cg.DrawLine(&pen, a, b);
}

static void BdDot(G::PointF p) {
    if (!g_canvas) return;
    G::Graphics cg(g_canvas);
    cg.SetSmoothingMode(G::SmoothingModeAntiAlias);
    float w = BdPenWidth();
    G::SolidBrush br(GC(BdPenColor()));
    cg.FillEllipse(&br, p.X - w / 2.0f, p.Y - w / 2.0f, w, w);
}

// small icons for the tool buttons (28x28 box, origin already translated)
static void BdToolIcon(G::Graphics& g, int tool) {
    G::Pen p(G::Color(255, 90, 80, 72), 2.0f);
    BdStyle(p);
    switch (tool) {
    case BT_PEN: {
        G::PointF body[4] = {G::PointF(8, 20), G::PointF(18, 10), G::PointF(21, 13), G::PointF(11, 23)};
        G::SolidBrush yellow(G::Color(255, 250, 190, 60));
        g.FillPolygon(&yellow, body, 4);
        G::PointF nib[3] = {G::PointF(8, 20), G::PointF(11, 23), G::PointF(6, 24)};
        G::SolidBrush dark(G::Color(255, 90, 80, 72));
        g.FillPolygon(&dark, nib, 3);
        G::PointF cap[4] = {G::PointF(18, 10), G::PointF(20, 8), G::PointF(23, 11), G::PointF(21, 13)};
        G::SolidBrush pink(G::Color(255, 235, 120, 120));
        g.FillPolygon(&pink, cap, 4);
        break;
    }
    case BT_LINE:
        g.DrawLine(&p, 7.0f, 21.0f, 21.0f, 7.0f);
        break;
    case BT_ARROW:
        g.DrawLine(&p, 6.0f, 21.0f, 21.0f, 8.0f);
        g.DrawLine(&p, 21.0f, 8.0f, 14.5f, 8.8f);
        g.DrawLine(&p, 21.0f, 8.0f, 20.0f, 14.5f);
        break;
    case BT_RECT:
        g.DrawRectangle(&p, 6.0f, 8.0f, 16.0f, 12.0f);
        break;
    case BT_ELLIPSE:
        g.DrawEllipse(&p, 6.0f, 7.0f, 16.0f, 14.0f);
        break;
    case BT_TRI: {
        G::PointF t[3] = {G::PointF(14, 7), G::PointF(6, 21), G::PointF(22, 21)};
        g.DrawPolygon(&p, t, 3);
        break;
    }
    default: {  // eraser
        g.TranslateTransform(14.0f, 14.0f);
        g.RotateTransform(-40.0f);
        G::GraphicsPath ep;
        RoundRectPath(ep, -9.0f, -5.0f, 18.0f, 10.0f, 3.0f);
        G::SolidBrush pink(G::Color(255, 245, 170, 180));
        g.FillPath(&pink, &ep);
        G::SolidBrush band(G::Color(255, 120, 150, 200));
        g.FillRectangle(&band, -9.0f, -5.0f, 6.0f, 10.0f);
        break;
    }
    }
}

static void BoardPaint(G::Graphics& g, int W, int H) {
    g.SetSmoothingMode(G::SmoothingModeAntiAlias);
    g.SetTextRenderingHint(G::TextRenderingHintAntiAlias);

    // window
    G::GraphicsPath win;
    RoundRectPath(win, 0.5f, 0.5f, W - 1.0f, H - 1.0f, 16.0f);
    G::SolidBrush bg(G::Color(255, 253, 251, 247));
    g.FillPath(&bg, &win);
    G::Pen winPen(G::Color(255, 226, 218, 204), 1.0f);
    g.DrawPath(&winPen, &win);

    G::FontFamily ff(L"Segoe UI");
    G::Font titleF(&ff, 13.0f, G::FontStyleBold, G::UnitPixel);
    G::Font smallF(&ff, 11.0f, G::FontStyleBold, G::UnitPixel);
    G::Font hintF(&ff, 11.0f, G::FontStyleRegular, G::UnitPixel);
    G::SolidBrush dark(G::Color(255, 72, 64, 56));
    G::SolidBrush gray(G::Color(255, 160, 150, 138));
    G::SolidBrush green(G::Color(255, 70, 140, 90));
    G::SolidBrush white(G::Color(255, 255, 255, 255));
    G::StringFormat left;
    left.SetLineAlignment(G::StringAlignmentCenter);
    left.SetFormatFlags(G::StringFormatFlagsNoWrap);
    left.SetTrimming(G::StringTrimmingEllipsisCharacter);
    G::StringFormat center;
    center.SetAlignment(G::StringAlignmentCenter);
    center.SetLineAlignment(G::StringAlignmentCenter);

    // title bar: icon, name and a hint (or the "saved" message)
    g.TranslateTransform(12.0f, 5.0f);
    g.ScaleTransform(0.9f, 0.9f);
    IconBoard(g);
    g.ResetTransform();
    g.DrawString(L"Whiteboard", -1, &titleF, G::RectF(42.0f, 8.0f, 90.0f, 22.0f), &left, &dark);
    RECT saveR = BdSaveRect(W);
    float subW = (float)(saveR.left - 140 - 8);
    if (subW > 20.0f) {
        const wchar_t* sub = g_bdStatus.empty() ? L"temporary - closing it erases everything" : g_bdStatus.c_str();
        g.DrawString(sub, -1, &hintF, G::RectF(136.0f, 8.0f, subW, 22.0f), &left, g_bdStatus.empty() ? &gray : &green);
    }

    // title buttons: Save image, Clear, close
    FillPill(g, saveR, g_bdHover == BH_SAVE ? RGB(70, 140, 210) : RGB(90, 160, 225), 13.0f);
    g.DrawString(L"Save image", -1, &smallF,
                 G::RectF((float)saveR.left, (float)saveR.top, (float)(saveR.right - saveR.left),
                          (float)(saveR.bottom - saveR.top)), &center, &white);
    RECT clearR = BdClearRect(W);
    FillPill(g, clearR, g_bdHover == BH_CLEAR ? RGB(232, 226, 214) : RGB(243, 239, 230), 13.0f);
    g.DrawString(L"Clear", -1, &smallF,
                 G::RectF((float)clearR.left, (float)clearR.top, (float)(clearR.right - clearR.left),
                          (float)(clearR.bottom - clearR.top)), &center, &dark);
    RECT closeR = BdCloseRect(W);
    FillPill(g, closeR, g_bdHover == BH_CLOSE ? RGB(244, 200, 196) : RGB(243, 239, 230), 13.0f);
    {
        float cx = (closeR.left + closeR.right) / 2.0f, cy = (closeR.top + closeR.bottom) / 2.0f;
        G::Pen xp(g_bdHover == BH_CLOSE ? G::Color(255, 200, 70, 70) : G::Color(255, 140, 130, 118), 1.8f);
        xp.SetStartCap(G::LineCapRound);
        xp.SetEndCap(G::LineCapRound);
        g.DrawLine(&xp, cx - 4.5f, cy - 4.5f, cx + 4.5f, cy + 4.5f);
        g.DrawLine(&xp, cx - 4.5f, cy + 4.5f, cx + 4.5f, cy - 4.5f);
    }

    // tool bar strip
    G::GraphicsPath strip;
    RoundRectPath(strip, (float)(BD_PAD - 2), (float)(BD_TITLE_H + 4), (float)(W - 2 * BD_PAD + 4),
                  (float)(BD_TOOL_H - 8), 12.0f);
    G::SolidBrush stripB(G::Color(255, 244, 240, 232));
    g.FillPath(&stripB, &strip);

    // tools
    for (int i = 0; i < BT_COUNT; i++) {
        RECT r = BdToolRect(i);
        if (i == g_bdTool) {
            FillPill(g, r, RGB(206, 224, 250), 9.0f);
        } else if (g_bdHover == BH_TOOL0 + i) {
            FillPill(g, r, RGB(232, 226, 214), 9.0f);
        }
        g.TranslateTransform((float)(r.left + 1), (float)(r.top + 1));
        BdToolIcon(g, i);
        g.ResetTransform();
    }

    // separators
    G::Pen sepPen(G::Color(255, 225, 218, 204), 1.0f);
    g.DrawLine(&sepPen, (float)(BD_COLORS_X - 8), (float)(BD_TITLE_H + 12), (float)(BD_COLORS_X - 8),
               (float)(BD_TITLE_H + BD_TOOL_H - 12));
    g.DrawLine(&sepPen, (float)(BD_SIZES_X - 8), (float)(BD_TITLE_H + 12), (float)(BD_SIZES_X - 8),
               (float)(BD_TITLE_H + BD_TOOL_H - 12));

    // colors
    for (int i = 0; i < BD_NCOLORS; i++) {
        RECT r = BdColorRect(i);
        float grow = (g_bdHover == BH_COLOR0 + i) ? 1.5f : 0.0f;
        G::SolidBrush cb(GC(BD_COLORS[i]));
        g.FillEllipse(&cb, r.left - grow, r.top - grow, 20.0f + grow * 2, 20.0f + grow * 2);
        if (i == g_bdColor && g_bdTool != BT_ERASER) {
            G::Pen ring(G::Color(255, 110, 100, 90), 2.0f);
            g.DrawEllipse(&ring, (float)(r.left - 3), (float)(r.top - 3), 26.0f, 26.0f);
        }
    }

    // sizes
    for (int i = 0; i < 3; i++) {
        RECT r = BdSizeRect(i);
        if (i == g_bdSize) {
            FillPill(g, r, RGB(206, 224, 250), 9.0f);
        } else if (g_bdHover == BH_SIZE0 + i) {
            FillPill(g, r, RGB(232, 226, 214), 9.0f);
        }
        float d = 5.0f + i * 5.0f;
        G::SolidBrush sb(g_bdTool == BT_ERASER ? G::Color(255, 180, 170, 160) : GC(BD_COLORS[g_bdColor]));
        g.FillEllipse(&sb, (r.left + r.right) / 2.0f - d / 2.0f, (r.top + r.bottom) / 2.0f - d / 2.0f, d, d);
    }

    // drawing area
    RECT cr = BdCanvasRect(W, H);
    int cw = cr.right - cr.left, ch = cr.bottom - cr.top;
    if (cw > 0 && ch > 0) {
        BdEnsureCanvas(cw, ch);
        G::GraphicsPath cp;
        RoundRectPath(cp, (float)cr.left, (float)cr.top, (float)cw, (float)ch, 10.0f);
        g.SetClip(&cp);
        G::SolidBrush paper(G::Color(255, 255, 255, 255));
        g.FillRectangle(&paper, cr.left, cr.top, cw, ch);
        if (g_canvas)
            g.DrawImage(g_canvas, G::Rect(cr.left, cr.top, cw, ch), 0, 0, cw, ch, G::UnitPixel);
        if (g_bdDrawing && g_bdTool != BT_PEN && g_bdTool != BT_ERASER) {  // live preview of the shape
            g.TranslateTransform((float)cr.left, (float)cr.top);
            BdDrawShape(g, g_bdTool, g_bdStart, g_bdCur, BD_COLORS[g_bdColor], BD_SIZES[g_bdSize]);
            g.ResetTransform();
        }
        g.ResetClip();
        G::Pen cb(G::Color(255, 222, 214, 200), 1.0f);
        g.DrawPath(&cb, &cp);
    }

    // little grip in the corner: drag any edge or corner to resize
    G::Pen grip(G::Color(255, 190, 180, 165), 1.4f);
    grip.SetStartCap(G::LineCapRound);
    grip.SetEndCap(G::LineCapRound);
    g.DrawLine(&grip, (float)(W - 13), (float)(H - 5), (float)(W - 5), (float)(H - 13));
    g.DrawLine(&grip, (float)(W - 9), (float)(H - 5), (float)(W - 5), (float)(H - 9));
}

static void BoardRenderWnd(HWND h) {
    if (!h) return;
    RECT wr;
    GetWindowRect(h, &wr);
    RenderLayered(h, wr.right - wr.left, wr.bottom - wr.top, BoardPaint);
}

static void BoardRender() { BoardRenderWnd(g_board); }

static void BdClear() {
    if (!g_canvas) return;
    G::Graphics cg(g_canvas);
    cg.Clear(G::Color(255, 255, 255, 255));
    BoardRender();
}

static bool BdPngClsid(CLSID* clsid) {
    UINT num = 0, size = 0;
    G::GetImageEncodersSize(&num, &size);
    if (size == 0) return false;
    std::vector<BYTE> buf(size);
    G::ImageCodecInfo* info = (G::ImageCodecInfo*)buf.data();
    G::GetImageEncoders(num, size, info);
    for (UINT i = 0; i < num; i++) {
        if (wcscmp(info[i].MimeType, L"image/png") == 0) {
            *clsid = info[i].Clsid;
            return true;
        }
    }
    return false;
}

// "screenshot": saves what you see on the board as a PNG and also puts it on the clipboard
static void BdSaveImage() {
    if (!g_board || !g_canvas) return;
    RECT s = BdSelf(g_board);
    RECT cr = BdCanvasRect(s.right, s.bottom);
    int cw = cr.right - cr.left, ch = cr.bottom - cr.top;
    if (cw < 1 || ch < 1) return;

    G::Bitmap out(cw, ch, PixelFormat32bppARGB);
    {
        G::Graphics og(&out);
        og.Clear(G::Color(255, 255, 255, 255));
        og.DrawImage(g_canvas, G::Rect(0, 0, cw, ch), 0, 0, cw, ch, G::UnitPixel);
    }

    wchar_t prof[MAX_PATH] = {};
    GetEnvironmentVariableW(L"USERPROFILE", prof, MAX_PATH);
    std::wstring dir = std::wstring(prof) + L"\\Pictures";
    CreateDirectoryW(dir.c_str(), nullptr);
    dir += L"\\Whiteboard";
    CreateDirectoryW(dir.c_str(), nullptr);
    SYSTEMTIME st;
    GetLocalTime(&st);
    wchar_t name[80];
    wsprintfW(name, L"\\Whiteboard_%04d-%02d-%02d_%02d-%02d-%02d.png", (int)st.wYear, (int)st.wMonth,
              (int)st.wDay, (int)st.wHour, (int)st.wMinute, (int)st.wSecond);
    std::wstring path = dir + name;

    bool ok = false;
    CLSID png;
    if (BdPngClsid(&png)) ok = (out.Save(path.c_str(), &png, nullptr) == G::Ok);

    HBITMAP hb = nullptr;
    if (out.GetHBITMAP(G::Color(255, 255, 255, 255), &hb) == G::Ok && hb) {
        if (OpenClipboard(g_board)) {
            EmptyClipboard();
            if (!SetClipboardData(CF_BITMAP, hb)) DeleteObject(hb);
            CloseClipboard();
        } else {
            DeleteObject(hb);
        }
    }

    g_bdStatus = ok ? L"Saved to Pictures\\Whiteboard (also copied)" : L"Could not save the image";
    SetTimer(g_board, 1, 3500, nullptr);
    BoardRender();
}

static LRESULT CALLBACK BoardProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_ERASEBKGND:
        return 1;

    case WM_PAINT:
        ValidateRect(hwnd, nullptr);
        return 0;

    case WM_SIZE: {
        int W = LOWORD(lp), H = HIWORD(lp);
        if (W > 0 && H > 0) {
            RECT cr = BdCanvasRect(W, H);
            BdEnsureCanvas(cr.right - cr.left, cr.bottom - cr.top);
            BoardRenderWnd(hwnd);
        }
        return 0;
    }

    case WM_NCHITTEST: {
        POINT pt = {(short)LOWORD(lp), (short)HIWORD(lp)};
        ScreenToClient(hwnd, &pt);
        RECT s = BdSelf(hwnd);
        if (g_bdEdge || g_bdDrawing) return HTCLIENT;
        if (BdEdgeAt(pt, s.right, s.bottom)) return HTCLIENT;  // handled below: resizing
        if (pt.y < BD_TITLE_H && BdHit(pt, s.right, s.bottom) == BH_NONE) return HTCAPTION;  // drag to move
        return HTCLIENT;
    }

    case WM_SETCURSOR:
        if (LOWORD(lp) == HTCLIENT) {
            POINT pt;
            GetCursorPos(&pt);
            ScreenToClient(hwnd, &pt);
            RECT s = BdSelf(hwnd);
            int e = g_bdEdge ? g_bdEdge : BdEdgeAt(pt, s.right, s.bottom);
            if (e) {
                if (e == 1 || e == 2) SetCursor(LoadCursor(nullptr, IDC_SIZEWE));
                else if (e == 4 || e == 8) SetCursor(LoadCursor(nullptr, IDC_SIZENS));
                else if (e == (1 | 4) || e == (2 | 8)) SetCursor(LoadCursor(nullptr, IDC_SIZENWSE));
                else SetCursor(LoadCursor(nullptr, IDC_SIZENESW));
                return TRUE;
            }
            int id = BdHit(pt, s.right, s.bottom);
            if (g_bdDrawing || id == BH_CANVAS) {
                SetCursor(LoadCursor(nullptr, IDC_CROSS));
                return TRUE;
            }
            if (id != BH_NONE) {
                SetCursor(LoadCursor(nullptr, IDC_HAND));
                return TRUE;
            }
        }
        break;

    case WM_MOUSEMOVE: {
        POINT pt = {(short)LOWORD(lp), (short)HIWORD(lp)};
        RECT s = BdSelf(hwnd);

        if (g_bdEdge) {  // resizing by dragging an edge or a corner
            POINT c;
            GetCursorPos(&c);
            int dx = c.x - g_bdPt0.x, dy = c.y - g_bdPt0.y;
            RECT r = g_bdRect0;
            if (g_bdEdge & 1) r.left += dx;
            if (g_bdEdge & 2) r.right += dx;
            if (g_bdEdge & 4) r.top += dy;
            if (g_bdEdge & 8) r.bottom += dy;
            if (r.right - r.left < BD_MIN_W) {
                if (g_bdEdge & 1) r.left = r.right - BD_MIN_W;
                else r.right = r.left + BD_MIN_W;
            }
            if (r.bottom - r.top < BD_MIN_H) {
                if (g_bdEdge & 4) r.top = r.bottom - BD_MIN_H;
                else r.bottom = r.top + BD_MIN_H;
            }
            SetWindowPos(hwnd, nullptr, r.left, r.top, r.right - r.left, r.bottom - r.top,
                         SWP_NOZORDER | SWP_NOACTIVATE);
            return 0;
        }

        if (g_bdDrawing) {  // drawing: pens go straight into the drawing, shapes show a preview
            RECT cr = BdCanvasRect(s.right, s.bottom);
            G::PointF p((float)(pt.x - cr.left), (float)(pt.y - cr.top));
            g_bdCur = p;
            if (g_bdTool == BT_PEN || g_bdTool == BT_ERASER) {
                BdStrokeSegment(g_bdLast, p);
                g_bdLast = p;
            }
            BoardRenderWnd(hwnd);
            return 0;
        }

        int id = BdHit(pt, s.right, s.bottom);
        if (id == BH_CANVAS) id = 0;
        if (id != g_bdHover) {
            g_bdHover = id;
            BoardRenderWnd(hwnd);
        }
        if (!g_bdTracking) {
            TRACKMOUSEEVENT tme = {sizeof(tme), TME_LEAVE, hwnd, 0};
            TrackMouseEvent(&tme);
            g_bdTracking = true;
        }
        return 0;
    }

    case WM_MOUSELEAVE:
        g_bdTracking = false;
        if (g_bdHover != 0) {
            g_bdHover = 0;
            BoardRenderWnd(hwnd);
        }
        return 0;

    case WM_LBUTTONDOWN: {
        POINT pt = {(short)LOWORD(lp), (short)HIWORD(lp)};
        RECT s = BdSelf(hwnd);

        int e = BdEdgeAt(pt, s.right, s.bottom);
        if (e) {  // start resizing
            g_bdEdge = e;
            GetWindowRect(hwnd, &g_bdRect0);
            GetCursorPos(&g_bdPt0);
            SetCapture(hwnd);
            return 0;
        }

        int id = BdHit(pt, s.right, s.bottom);
        if (id == BH_CLOSE) {  // closing erases everything
            DestroyWindow(hwnd);
            return 0;
        }
        if (id == BH_SAVE) { BdSaveImage(); return 0; }
        if (id == BH_CLEAR) { BdClear(); return 0; }
        if (id >= BH_SIZE0 && id < BH_SIZE0 + 3) {
            g_bdSize = id - BH_SIZE0;
            BoardRenderWnd(hwnd);
            return 0;
        }
        if (id >= BH_COLOR0 && id < BH_COLOR0 + BD_NCOLORS) {
            g_bdColor = id - BH_COLOR0;
            if (g_bdTool == BT_ERASER) g_bdTool = BT_PEN;  // picking a color goes back to the pen
            BoardRenderWnd(hwnd);
            return 0;
        }
        if (id >= BH_TOOL0 && id < BH_TOOL0 + BT_COUNT) {
            g_bdTool = id - BH_TOOL0;
            BoardRenderWnd(hwnd);
            return 0;
        }
        if (id == BH_CANVAS && g_canvas) {  // start drawing
            RECT cr = BdCanvasRect(s.right, s.bottom);
            G::PointF p((float)(pt.x - cr.left), (float)(pt.y - cr.top));
            g_bdDrawing = true;
            g_bdStart = g_bdLast = g_bdCur = p;
            SetCapture(hwnd);
            if (g_bdTool == BT_PEN || g_bdTool == BT_ERASER) BdDot(p);
            BoardRenderWnd(hwnd);
        }
        return 0;
    }

    case WM_LBUTTONUP:
        if (g_bdEdge) {
            g_bdEdge = 0;
            ReleaseCapture();
            return 0;
        }
        if (g_bdDrawing) {
            if (g_bdTool != BT_PEN && g_bdTool != BT_ERASER && g_canvas) {  // place the shape
                G::Graphics cg(g_canvas);
                cg.SetSmoothingMode(G::SmoothingModeAntiAlias);
                BdDrawShape(cg, g_bdTool, g_bdStart, g_bdCur, BD_COLORS[g_bdColor], BD_SIZES[g_bdSize]);
            }
            g_bdDrawing = false;
            ReleaseCapture();
            BoardRenderWnd(hwnd);
        }
        return 0;

    case WM_CAPTURECHANGED:
        g_bdEdge = 0;
        if (g_bdDrawing) {
            g_bdDrawing = false;
            BoardRenderWnd(hwnd);
        }
        return 0;

    case WM_TIMER:
        if (wp == 1) {  // the "saved" message goes away
            KillTimer(hwnd, 1);
            g_bdStatus.clear();
            BoardRenderWnd(hwnd);
        }
        return 0;

    case WM_DESTROY:
        // closing the board throws the drawing away
        g_board = nullptr;
        g_bdDrawing = false;
        g_bdEdge = 0;
        g_bdTracking = false;
        g_bdHover = 0;
        delete g_canvas;
        g_canvas = nullptr;
        g_canvasW = g_canvasH = 0;
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static void OpenBoard() {
    if (g_board) {  // already open: just bring it to the front
        ShowWindow(g_board, SW_SHOW);
        SetForegroundWindow(g_board);
        return;
    }
    RECT wa;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    int w = 860, h = 560;
    if (w > wa.right - wa.left - 40) w = wa.right - wa.left - 40;
    if (h > wa.bottom - wa.top - 40) h = wa.bottom - wa.top - 40;
    if (w < BD_MIN_W) w = BD_MIN_W;
    if (h < BD_MIN_H) h = BD_MIN_H;
    int x = wa.left + (wa.right - wa.left - w) / 2;
    int y = wa.top + (wa.bottom - wa.top - h) / 2;

    g_bdTool = BT_PEN;
    g_bdColor = 0;
    g_bdSize = 1;
    g_bdDrawing = false;
    g_bdEdge = 0;
    g_bdHover = 0;
    g_bdStatus.clear();

    g_board = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOOLWINDOW, L"WhBoard", L"Whiteboard", WS_POPUP,
                              x, y, w, h, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (!g_board) return;
    BoardRenderWnd(g_board);
    ShowWindow(g_board, SW_SHOW);
    SetForegroundWindow(g_board);
}

static void DestroyBoard() {
    if (g_board) DestroyWindow(g_board);
}

// ---------- main window ----------
static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_MOVE:
        LayoutHost();
        return 0;

    case WM_SIZE:
        LayoutHost();
        Render();
        return 0;

    case WM_SHOWWINDOW:
        if (g_host) ShowWindow(g_host, wp ? SW_SHOWNOACTIVATE : SW_HIDE);
        break;

    case WM_NCHITTEST: {
        POINT pt = {(short)LOWORD(lp), (short)HIWORD(lp)};
        ScreenToClient(hwnd, &pt);
        if (g_pinned || g_dragMode) return HTCLIENT;  // locked in place
        RECT s = SelfRect();
        if (pt.y < TOP_H && pt.x >= BodyL() && pt.x < BodyR(s.right) && HitButton(pt) == 0) return HTCAPTION;
        return HTCLIENT;
    }

    case WM_SETCURSOR:
        if (LOWORD(lp) == HTCLIENT) {
            POINT pt;
            GetCursorPos(&pt);
            ScreenToClient(hwnd, &pt);
            if (!g_pinned) {
                int e = g_dragMode ? g_dragMode : EdgeAt(pt);
                if (e) {
                    SetCursor(LoadCursor(nullptr, e == 3 ? IDC_SIZENWSE : (e == 1 ? IDC_SIZEWE : IDC_SIZENS)));
                    return TRUE;
                }
            }
            if (HitButton(pt) || HitTab(pt) >= 0 || CheckboxAtMain(pt)) {
                SetCursor(LoadCursor(nullptr, IDC_HAND));
                return TRUE;
            }
        }
        break;

    case WM_MOUSEMOVE:
        if (g_dragMode) {  // resizing by hand
            POINT c;
            GetCursorPos(&c);
            int nw = g_dragSize.cx + ((g_dragMode & 1) ? c.x - g_dragStart.x : 0);
            int nh = g_dragSize.cy + ((g_dragMode & 2) ? c.y - g_dragStart.y : 0);
            if (nw < MIN_W) nw = MIN_W;
            if (nh < MinH()) nh = MinH();
            SetWindowPos(hwnd, nullptr, 0, 0, nw, nh, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
        }
        return 0;

    case WM_MOUSEWHEEL:  // the text window is see-through, so the wheel can land here: scroll the text
        if (EditAlive()) SendMessageW(g_edit, EM_LINESCROLL, 0, -(short)HIWORD(wp) / 40);
        return 0;

    case WM_ERASEBKGND:
        return 1;

    case WM_PAINT:
        ValidateRect(hwnd, nullptr);
        return 0;

    case WM_LBUTTONDOWN: {
        POINT pt = {(short)LOWORD(lp), (short)HIWORD(lp)};
        if (!g_pinned) {
            int e = EdgeAt(pt);
            if (e) {  // start resizing
                RECT s = SelfRect();
                g_dragSize.cx = s.right;
                g_dragSize.cy = s.bottom;
                GetCursorPos(&g_dragStart);
                g_dragMode = e;
                SetCapture(hwnd);
                return 0;
            }
        }
        int b = HitButton(pt);
        if (b == B_CHECK) AddCheckbox();
        else if (b == B_BELL) OpenRemindPopup();
        else if (b == B_BOARD) OpenBoard();
        else if (b == B_BIN) DeleteNote(g_active);
        else if (b == B_ADD) AddNote();
        else if (b == B_PIN) TogglePin();
        else if (b == B_COLOR) OpenColorPopup();
        else {
            int t = HitTab(pt);
            if (t >= 0 && t != g_active) {
                SwitchTab(t);
                SetFocus(g_edit);
            } else if (t < 0 && EditAlive()) {
                // the see-through parts of the text window let clicks fall through to here:
                // put the cursor where the click was
                RECT ta = TextAreaRect();
                POINT pe = {pt.x - ta.left, pt.y - ta.top};
                int cl = PtInRect(&ta, pt) ? CheckboxLineAt(pe) : -1;
                if (cl >= 0) {  // click on a checkbox: tick / untick it
                    ToggleCheckLine(cl);
                    SetFocus(g_edit);
                } else if (PtInRect(&ta, pt)) {
                    LRESULT cp = SendMessageW(g_edit, EM_CHARFROMPOS, 0,
                                              MAKELPARAM(pt.x - ta.left, pt.y - ta.top));
                    int idx = (int)LOWORD(cp);
                    SetFocus(g_edit);
                    SendMessageW(g_edit, EM_SETSEL, idx, idx);
                }
            }
        }
        return 0;
    }

    case WM_LBUTTONUP:
        if (g_dragMode) {
            g_dragMode = 0;
            ReleaseCapture();
            SaveAll();
        }
        return 0;

    case WM_CAPTURECHANGED:
        g_dragMode = 0;
        return 0;

    case WM_TIMER:
        if (wp == ID_SAVE_TIMER) {
            KillTimer(hwnd, ID_SAVE_TIMER);
            SaveAll();
        } else if (wp == ID_REMIND_TIMER) {
            CheckReminders();
        } else if (wp == ID_SCROLL_TIMER && EditAlive()) {
            int f = (int)SendMessageW(g_edit, EM_GETFIRSTVISIBLELINE, 0, 0);
            int n = (int)SendMessageW(g_edit, EM_GETLINECOUNT, 0, 0);
            if (f != g_lastFirst || n != g_lastCount) {
                g_lastFirst = f;
                g_lastCount = n;
                Render();
            }
        } else if (wp == ID_COLOR_TIMER) {
            bool moving = StepColors();
            UpdateBrush();
            Render();
            if (!moving) {
                KillTimer(hwnd, ID_COLOR_TIMER);
                g_colorAnimRunning = false;
            }
        }
        return 0;

    case WM_EXITSIZEMOVE:
        SaveAll();
        return 0;

    case WM_WIDGET_SETTINGS:
        ApplySettingsChange();
        return 0;

    case WM_HOTKEY: {
        HWND fg = GetForegroundWindow();
        if (IsWindowVisible(hwnd) && (fg == hwnd || fg == g_host)) {
            ShowWindow(hwnd, SW_HIDE);
        } else {
            ShowWindow(hwnd, SW_SHOW);
            SetForegroundWindow(g_host);
            SetFocus(g_edit);
        }
        return 0;
    }

    case WM_CLOSE:
        ShowWindow(hwnd, SW_HIDE);
        return 0;

    case WM_WIDGET_QUIT:
        SaveAll();
        g_closing = true;  // from here the text box may already be gone
        StopAlarmTune();
        DestroyBoard();
        if (g_popup) DestroyWindow(g_popup);
        if (g_remPopup) DestroyWindow(g_remPopup);
        DestroyAllToasts();
        DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        g_closing = true;
        SaveAll();
        UnregisterHotKey(hwnd, HOTKEY_ID);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static DWORD WINAPI WidgetThread(LPVOID) {
    HINSTANCE inst = GetModuleHandleW(nullptr);

    G::GdiplusStartupInput gsi;
    G::GdiplusStartup(&g_gdipToken, &gsi, nullptr);

    // grayscale anti-aliasing (not ClearType): the text window is color-keyed for the glass
    // effect, and colored ClearType edges would show up against a see-through background
    g_font = CreateFontW(-17, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, L"Segoe UI Symbol");

    g_closing = false;
    g_colorAnimRunning = false;
    g_dragMode = 0;
    g_popup = nullptr;
    g_popDrag = -1;
    g_remPopup = nullptr;
    g_board = nullptr;
    for (int i = 0; i < MAX_NOTES; i++) g_tabShown[i] = RGB(255, 233, 168);
    g_lastFirst = g_lastCount = -1;
    ReadLayoutSettings();  // tab side / size, notepad size and time format from the Settings tab
    g_alarmSig = AlarmSignature();
    LoadAll();
    LoadReminders();
    SnapColors();  // start with the real colors, no fade
    g_bgBrush = CreateSolidBrush(g_bodyShown);

    WNDCLASSW wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = L"WhStickyNotesWidget";
    RegisterClassW(&wc);

    WNDCLASSW pc = {};
    pc.lpfnWndProc = PopupProc;
    pc.hInstance = inst;
    pc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    pc.lpszClassName = L"WhColorPopup";
    RegisterClassW(&pc);

    WNDCLASSW rcl = {};
    rcl.lpfnWndProc = RemindProc;
    rcl.hInstance = inst;
    rcl.hCursor = LoadCursor(nullptr, IDC_ARROW);
    rcl.lpszClassName = L"WhRemindPopup";
    RegisterClassW(&rcl);

    WNDCLASSW tc = {};
    tc.lpfnWndProc = ToastProc;
    tc.hInstance = inst;
    tc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    tc.lpszClassName = L"WhToast";
    RegisterClassW(&tc);

    WNDCLASSW bcl = {};
    bcl.lpfnWndProc = BoardProc;
    bcl.hInstance = inst;
    bcl.hCursor = LoadCursor(nullptr, IDC_ARROW);
    bcl.lpszClassName = L"WhBoard";
    RegisterClassW(&bcl);

    WNDCLASSW hc = {};
    hc.lpfnWndProc = HostProc;
    hc.hInstance = inst;
    hc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    hc.lpszClassName = L"WhEditHost";
    RegisterClassW(&hc);

    std::wstring ini = DataDir() + L"\\state.ini";
    int x = GetPrivateProfileIntW(L"pos", L"x", 100, ini.c_str());
    int y = GetPrivateProfileIntW(L"pos", L"y", 100, ini.c_str());
    int w = GetPrivateProfileIntW(L"pos", L"w", g_cfgW, ini.c_str());
    int h = GetPrivateProfileIntW(L"pos", L"h", g_cfgH, ini.c_str());

    // repair a bad saved size or a position that is off-screen
    if (w < MIN_W) w = g_cfgW;
    if (h < MinH()) h = g_cfgH;
    if (w > 2000) w = g_cfgW;
    if (h > 2000) h = g_cfgH;
    int vx = GetSystemMetrics(SM_XVIRTUALSCREEN), vy = GetSystemMetrics(SM_YVIRTUALSCREEN);
    int vw = GetSystemMetrics(SM_CXVIRTUALSCREEN), vh = GetSystemMetrics(SM_CYVIRTUALSCREEN);
    if (x < vx - w + 60 || x > vx + vw - 60 || y < vy - 20 || y > vy + vh - 60) {
        x = 100;
        y = 100;
    }

    // plain borderless window (no resize frame): its size can never drift
    g_hwnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOOLWINDOW, wc.lpszClassName, L"Sticky Notes",
                             WS_POPUP, x, y, w, h, nullptr, nullptr, inst, nullptr);

    // the text box lives in its own small window on top of the note, so the note itself
    // can have smooth per-pixel edges. This window is layered and color-keyed with the body
    // color (see UpdateBrush): the background of the text is see-through, only the letters are
    // solid, which is what makes the glass effect possible.
    g_host = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_LAYERED, hc.lpszClassName, L"",
                             WS_POPUP | WS_CLIPCHILDREN, 0, 0, 10, 10, g_hwnd, nullptr, inst, nullptr);
    SetLayeredWindowAttributes(g_host, g_bodyShown, 0, LWA_COLORKEY);
    g_edit = CreateWindowExW(0, L"EDIT", L"",
                             WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN,
                             0, 0, 10, 10, g_host, nullptr, inst, nullptr);
    SendMessageW(g_edit, WM_SETFONT, (WPARAM)g_font, TRUE);
    SendMessageW(g_edit, EM_LIMITTEXT, 0, 0);
    g_editProc = (WNDPROC)SetWindowLongPtrW(g_edit, GWLP_WNDPROC, (LONG_PTR)EditProc);

    HDC d = GetDC(g_hwnd);
    HGDIOBJ of = SelectObject(d, g_font);
    TEXTMETRICW tm;
    GetTextMetricsW(d, &tm);
    g_lineH = tm.tmHeight;
    SelectObject(d, of);
    ReleaseDC(g_hwnd, d);

    SetWindowTextW(g_edit, g_notes[g_active].text.c_str());

    LayoutHost();
    Render();

    if (g_pinned)
        SetWindowPos(g_hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);

    ApplyHotkey();
    SetTimer(g_hwnd, ID_REMIND_TIMER, 5000, nullptr);
    SetTimer(g_hwnd, ID_SCROLL_TIMER, 120, nullptr);
    ShowWindow(g_hwnd, SW_SHOWNOACTIVATE);
    CheckReminders();  // anything that came due while the widget was not running

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    StopAlarmTune();  // the tune must not outlive the mod
    g_edit = nullptr;
    g_host = nullptr;
    g_hwnd = nullptr;
    DeleteObject(g_font);
    DeleteObject(g_bgBrush);
    g_bgBrush = nullptr;
    g_notes.clear();
    UnregisterClassW(hc.lpszClassName, inst);
    UnregisterClassW(bcl.lpszClassName, inst);
    UnregisterClassW(tc.lpszClassName, inst);
    UnregisterClassW(rcl.lpszClassName, inst);
    UnregisterClassW(pc.lpszClassName, inst);
    UnregisterClassW(wc.lpszClassName, inst);
    G::GdiplusShutdown(g_gdipToken);
    return 0;
}

BOOL Wh_ModInit() {
    // explorer.exe can run in several processes; only the first one hosts the widget.
    g_mutex = CreateMutexW(nullptr, TRUE, L"Local\\WhStickyNotesMutex");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        CloseHandle(g_mutex);
        g_mutex = nullptr;
        return TRUE;
    }
    g_thread = CreateThread(nullptr, 0, WidgetThread, nullptr, 0, nullptr);
    return TRUE;
}

// the settings changed: the widget thread re-reads them
void Wh_ModSettingsChanged() {
    if (g_hwnd) PostMessageW(g_hwnd, WM_WIDGET_SETTINGS, 0, 0);
}

void Wh_ModUninit() {
    if (g_thread) {
        if (g_hwnd) PostMessageW(g_hwnd, WM_WIDGET_QUIT, 0, 0);
        WaitForSingleObject(g_thread, 3000);
        CloseHandle(g_thread);
        g_thread = nullptr;
    }
    if (g_mutex) {
        ReleaseMutex(g_mutex);
        CloseHandle(g_mutex);
        g_mutex = nullptr;
    }
}
