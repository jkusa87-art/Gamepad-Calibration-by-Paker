// Pad w Windowsie – mały program w tle „Kalibracji pada by Paker”: pad jako mysz, skróty, bateria, budzenie komputera. GPL-3.0.
// Bez argumentów albo --agent: działa przy zegarze, jeśli włączono go w programie. Pozostałe argumenty robią jedną rzecz i kończą.
#ifndef UNICODE
#define UNICODE
#define _UNICODE
#endif
#define _WIN32_WINNT 0x0601
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <setupapi.h>
#include <cfgmgr32.h>
#include <mmsystem.h>
#include <stdio.h>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include "logic.h"
typedef std::wstring S;

static const wchar_t* CLS = L"PakerPadDesk";
static const wchar_t* RUNKEY = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
static HINSTANCE inst; static HWND win, panel; static Engine eng; static S iniPath;

// ───── drobiazgi ─────
static S exePath() { wchar_t b[2048] = L""; GetModuleFileNameW(NULL, b, 2047); return b; }
static S upper(S s) { if (!s.empty()) CharUpperBuffW(&s[0], (DWORD)s.size()); return s; }
static FARPROC sysProc(const wchar_t* dll, const char* name) {  // tylko z folderu systemowego
    wchar_t p[MAX_PATH]; UINT n = GetSystemDirectoryW(p, MAX_PATH); if (!n || n > 200) return NULL;
    HMODULE m = LoadLibraryW((S(p) + L"\\" + dll).c_str()); return m ? GetProcAddress(m, name) : NULL;
}
template <class F> static F fn(FARPROC p) { F f; memcpy(&f, &p, sizeof f); return f; }
static std::string utf8(const S& s) { int n = WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(), 0, 0, 0, 0); std::string r(n, 0); if (n) WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(), &r[0], n, 0, 0); return r; }
static std::string js(const S& s) { std::string r = "\""; for (char c : utf8(s)) { if (c == '"' || c == '\\') { r += '\\'; r += c; } else if ((unsigned char)c >= 32) r += c; } return r + "\""; }
static void print(const std::string& s) { DWORD w; HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE); if (h && h != INVALID_HANDLE_VALUE) WriteFile(h, s.data(), (DWORD)s.size(), &w, 0); }
static S ini(const wchar_t* sec, const wchar_t* key, const wchar_t* def = L"") { wchar_t b[1024]; GetPrivateProfileStringW(sec, key, def, b, 1024, iniPath.c_str()); return b; }
static int iniInt(const wchar_t* key, int def, int lo, int hi) { int v = (int)GetPrivateProfileIntW(L"pad", key, def, iniPath.c_str()); return std::max(lo, std::min(hi, v)); }

// ───── XInput ─────
struct XGamepad { WORD buttons; BYTE lt, rt; SHORT lx, ly, rx, ry; };
struct XState { DWORD packet; XGamepad g; DWORD spare; };
struct XBattery { BYTE type, level; };
typedef DWORD(WINAPI* XGet)(DWORD, XState*); typedef DWORD(WINAPI* XBat)(DWORD, BYTE, XBattery*);
static XGet xGet; static XBat xBat;
static void loadXInput() {
    for (const wchar_t* d : { L"xinput1_4.dll", L"xinput1_3.dll", L"xinput9_1_0.dll" }) {
        FARPROC p = sysProc(d, "XInputGetState"); if (!p) continue;
        xGet = fn<XGet>(p); xBat = fn<XBat>(sysProc(d, "XInputGetBatteryInformation")); return;
    }
}

// ───── urządzenia HID widoczne jako pady ─────
struct HidPad { HANDLE h; int vid, pid; S path; };
static std::vector<HidPad> hidPads() {
    std::vector<HidPad> r; UINT n = 0; GetRawInputDeviceList(NULL, &n, sizeof(RAWINPUTDEVICELIST)); if (!n) return r;
    std::vector<RAWINPUTDEVICELIST> l(n + 8); n = (UINT)l.size(); UINT got = GetRawInputDeviceList(l.data(), &n, sizeof(RAWINPUTDEVICELIST)); if (got == (UINT)-1) return r;
    for (UINT i = 0; i < got; i++) {
        if (l[i].dwType != RIM_TYPEHID) continue;
        RID_DEVICE_INFO inf; inf.cbSize = sizeof inf; UINT z = sizeof inf; if (GetRawInputDeviceInfoW(l[i].hDevice, RIDI_DEVICEINFO, &inf, &z) == (UINT)-1) continue;
        if (inf.hid.usUsagePage != 1 || (inf.hid.usUsage != 4 && inf.hid.usUsage != 5)) continue;
        wchar_t name[1024] = L""; z = 1023; GetRawInputDeviceInfoW(l[i].hDevice, RIDI_DEVICENAME, name, &z);
        r.push_back({ l[i].hDevice, (int)inf.hid.dwVendorId, (int)inf.hid.dwProductId, name });
    }
    return r;
}

// ───── bateria: Windows trzyma procent przy węźle Bluetooth, nad urządzeniem HID ─────
struct DevKey { GUID f; ULONG pid; };
typedef CONFIGRET(WINAPI* NodeProp)(DEVINST, const DevKey*, ULONG*, PBYTE, PULONG, ULONG);
struct BtBattery { S name; int vid, pid, pct; };
static std::vector<BtBattery> btBatteries() {
    std::vector<BtBattery> r; NodeProp get = fn<NodeProp>(sysProc(L"cfgmgr32.dll", "CM_Get_DevNode_PropertyW")); if (!get) return r;
    static const DevKey level = { { 0x104EA319, 0x6EE2, 0x4701, { 0xBD, 0x47, 0x8D, 0xDB, 0xF4, 0x25, 0xBB, 0xE5 } }, 2 };
    static const DevKey nameKey = { { 0xB725F130, 0x47EF, 0x101A, { 0xA5, 0xF1, 0x02, 0x60, 0x8C, 0x9E, 0xEB, 0xAC } }, 10 };
    std::vector<DEVINST> seen;
    for (auto& p : hidPads()) {
        S id = p.path; size_t e = id.rfind(L'#'); if (id.size() < 5 || e == S::npos || e < 5) continue;
        id = id.substr(4, e - 4); std::replace(id.begin(), id.end(), L'#', L'\\');
        DEVINST d; if (CM_Locate_DevNodeW(&d, &id[0], CM_LOCATE_DEVNODE_NORMAL) != CR_SUCCESS) continue;
        for (int up = 0; up < 6; up++) {
            BYTE v = 0; ULONG t = 0, z = 1;
            if (get(d, &level, &t, &v, &z, 0) == CR_SUCCESS && t == 3 && v <= 100) {
                if (std::find(seen.begin(), seen.end(), d) == seen.end()) {
                    seen.push_back(d); wchar_t n[256] = L""; z = 510; if (get(d, &nameKey, &t, (PBYTE)n, &z, 0) != CR_SUCCESS) n[0] = 0;
                    r.push_back({ n, p.vid, p.pid, v });
                }
                break;
            }
            DEVINST u; if (CM_Get_Parent(&u, d, 0) != CR_SUCCESS) break; d = u;
        }
    }
    return r;
}

// ───── start razem z Windows ─────
static S runCommand() { return L"\"" + exePath() + L"\" --agent"; }
static bool autostart() { wchar_t b[2048] = L""; DWORD z = sizeof b - 2; return RegGetValueW(HKEY_CURRENT_USER, RUNKEY, L"PakerPad", RRF_RT_REG_SZ, 0, b, &z) == ERROR_SUCCESS && runCommand() == b; }
static int setAutostart(bool on) {
    HKEY k; if (RegCreateKeyExW(HKEY_CURRENT_USER, RUNKEY, 0, 0, 0, KEY_SET_VALUE, 0, &k, 0)) return 1; S c = runCommand();
    LONG r = on ? RegSetValueExW(k, L"PakerPad", 0, REG_SZ, (const BYTE*)c.c_str(), (DWORD)(c.size() + 1) * 2) : RegDeleteValueW(k, L"PakerPad");
    RegCloseKey(k); return r == ERROR_SUCCESS || (!on && r == ERROR_FILE_NOT_FOUND) ? 0 : 1;
}

// ───── budzenie: te same funkcje, których używa powercfg ─────
struct Wake { S name, kind; bool on; };
typedef BOOLEAN(WINAPI* PowEnum)(ULONG, ULONG, ULONG, PBYTE, PULONG); typedef DWORD(WINAPI* PowSet)(LPCWSTR, ULONG, PVOID);
static std::vector<std::pair<S, S>> powerDevices(ULONG filter, ULONG caps = 0x00700000 | 0xF0) {  // nazwa, identyfikator sprzętu
    std::vector<std::pair<S, S>> r; PowEnum en = fn<PowEnum>(sysProc(L"powrprof.dll", "DevicePowerEnumDevices")); if (!en) return r;
    const ULONG present = 0x20000000, hw = 0x10000000, asId = 0x80000000;  // caps: PDCAP_WAKE_FROM_S1-S3, D0-D3
    for (ULONG i = 0; i < 2000; i++) {
        wchar_t a[1024] = L"", b[1024] = L""; ULONG z = sizeof a - 4; if (!en(i, present | hw | filter, caps, (PBYTE)a, &z)) break;
        z = sizeof b - 4; en(i, present | hw | filter | asId, caps, (PBYTE)b, &z); r.push_back({ a, upper(b) });
    }
    return r;
}
static std::map<S, S> hardwareClasses() {  // identyfikator sprzętu → klasa; tylko klasy, w których bywają pady i ich odbiorniki
    std::map<S, S> r; HDEVINFO h = SetupDiGetClassDevsW(NULL, NULL, NULL, DIGCF_ALLCLASSES | DIGCF_PRESENT); if (h == INVALID_HANDLE_VALUE) return r;
    SP_DEVINFO_DATA d; d.cbSize = sizeof d;
    for (DWORD i = 0; SetupDiEnumDeviceInfo(h, i, &d); i++) {
        wchar_t c[128] = L"", id[4096] = L"", inst_[512] = L"";
        if (!SetupDiGetDeviceRegistryPropertyW(h, &d, SPDRP_CLASS, 0, (PBYTE)c, sizeof c - 2, 0) || !SetupDiGetDeviceRegistryPropertyW(h, &d, SPDRP_HARDWAREID, 0, (PBYTE)id, sizeof id - 4, 0)) continue;
        SetupDiGetDeviceInstanceIdW(h, &d, inst_, 511, 0); S cls = upper(c), in = upper(inst_);
        if (cls == L"BLUETOOTH" && in.compare(0, 4, L"USB\\") && in.compare(0, 4, L"PCI\\")) continue;  // sam nadajnik, nie to, co z nim sparowano
        for (const wchar_t* p = id; *p; p += wcslen(p) + 1) r[upper(p)] = cls;
    }
    SetupDiDestroyDeviceInfoList(h); return r;
}
static S wakeKind(const S& id, const std::map<S, S>& cls) {
    for (const wchar_t* p : { L"PID_02E6", L"PID_02FE", L"PID_02F9", L"PID_091E" }) if (id.find(L"VID_045E") != S::npos && id.find(p) != S::npos) return L"xbox";
    auto c = cls.find(id); S k = c == cls.end() ? S() : c->second;
    if (k == L"BLUETOOTH") return L"bluetooth";
    if (k.find(L"XNACOMPOSITE") == 0 || k.find(L"XBOXCOMPOSITE") == 0 || id.find(L"IG_") != S::npos) return L"pad";
    for (const wchar_t* v : { L"VID_054C&PID_05C4", L"VID_054C&PID_09CC", L"VID_054C&PID_0CE6", L"VID_054C&PID_0DF2", L"VID_057E&PID_2009" }) if (id.find(v) != S::npos) return L"pad";
    return S();
}
static std::vector<Wake> wakeList() {
    std::vector<Wake> r; auto cls = hardwareClasses(); auto on = powerDevices(0x08000000);
    for (auto& d : powerDevices(0x04000000)) {
        S k = wakeKind(d.second, cls); if (k.empty()) continue; bool same = false; for (auto& x : r) same = same || x.name == d.first; if (same) continue;
        bool armed = false; for (auto& o : on) armed = armed || o.first == d.first; r.push_back({ d.first, k, armed });
    }
    return r;
}
static int wakeSet(bool on, const S& name) {  // wymaga administratora; rusza tylko urządzenia z własnej listy
    bool known = false; for (auto& w : wakeList()) known = known || w.name == name; if (!known) return 2;
    PowSet set = fn<PowSet>(sysProc(L"powrprof.dll", "DevicePowerSetDeviceState")); return set && set(name.c_str(), on ? 1 : 2, NULL) == 0 ? 0 : 3;
}
static int wakeAsk(bool on, const S& name) {  // pyta Windows o zgodę administratora
    if (name.find(L'"') != S::npos || name.empty() || name.back() == L'\\') return 2;
    S self = exePath(), args = S(L"--wake-apply ") + (on ? L"1" : L"0") + L" \"" + name + L"\""; SHELLEXECUTEINFOW x; memset(&x, 0, sizeof x); x.cbSize = sizeof x;
    x.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC; x.lpVerb = L"runas"; x.lpFile = self.c_str(); x.lpParameters = args.c_str();
    if (!ShellExecuteExW(&x) || !x.hProcess) return GetLastError() == ERROR_CANCELLED ? 4 : 3;
    WaitForSingleObject(x.hProcess, 60000); DWORD c = 3; GetExitCodeProcess(x.hProcess, &c); CloseHandle(x.hProcess); return (int)c;
}

static int status() {
    loadXInput(); HWND w = FindWindowW(CLS, NULL); std::string o = "{\"agent\":"; o += w ? "true" : "false"; o += ",\"mouse\":"; DWORD_PTR m = 0;
    if (w) SendMessageTimeoutW(w, WM_APP + 2, 0, 0, SMTO_ABORTIFHUNG, 500, &m);
    o += m ? "true" : "false"; o += ",\"autostart\":"; o += autostart() ? "true" : "false"; o += ",\"xi\":["; bool f = true; char b[128];
    for (DWORD i = 0; i < 4 && xGet; i++) {
        XState s; if (xGet(i, &s)) continue; XBattery v = { 255, 0 }; if (!xBat || xBat(i, 0, &v)) v.type = 255;
        snprintf(b, sizeof b, "%s{\"slot\":%d,\"type\":%d,\"level\":%d}", f ? "" : ",", (int)i, v.type, v.level); o += b; f = false;
    }
    o += "],\"bt\":["; f = true;
    for (auto& p : btBatteries()) { o += f ? "{\"name\":" : ",{\"name\":"; o += js(p.name); snprintf(b, sizeof b, ",\"vid\":%d,\"pid\":%d,\"pct\":%d}", p.vid, p.pid, p.pct); o += b; f = false; }
    print(o + "]}\n"); return 0;
}

// ───── wysyłanie do Windows ─────
static void key(int vk, bool down) { INPUT i; memset(&i, 0, sizeof i); i.type = INPUT_KEYBOARD; i.ki.wVk = (WORD)vk; i.ki.dwFlags = (down ? 0 : KEYEVENTF_KEYUP) | ((vk >= 0x21 && vk <= 0x2E) || vk >= 0xA6 || vk == VK_LWIN ? KEYEVENTF_EXTENDEDKEY : 0); SendInput(1, &i, sizeof i); }
static void tap(int vk) { key(vk, true); key(vk, false); }
static void mouseEv(DWORD f, int x, int y, int data) { INPUT i; memset(&i, 0, sizeof i); i.type = INPUT_MOUSE; i.mi.dx = x; i.mi.dy = y; i.mi.mouseData = (DWORD)data; i.mi.dwFlags = f; SendInput(1, &i, sizeof i); }
static void moveBy(int dx, int dy) {  // SetCursorPos omija systemowe przyspieszenie, a pusty ruch budzi okno pod kursorem
    POINT p; if (!GetCursorPos(&p)) return; SetCursorPos(p.x + dx, p.y + dy); mouseEv(MOUSEEVENTF_MOVE, 0, 0, 0);
}
static void keyboard() {
    wchar_t w[MAX_PATH] = L""; GetWindowsDirectoryW(w, MAX_PATH); S native = S(w) + L"\\sysnative\\osk.exe";
    ShellExecuteW(0, L"open", GetFileAttributesW(native.c_str()) != INVALID_FILE_ATTRIBUTES ? native.c_str() : L"osk.exe", 0, 0, SW_SHOW);
}

// ───── menu na ekranie ─────
static const Act MENU[] = { ACT_UP, ACT_DOWN, ACT_MUTE, ACT_MOUSE, ACT_TASKS, ACT_DESKTOP, ACT_KEYBOARD };
static const int MENUN = 7; static int sel; static S texts[MENUN], textOn, textOff, textExit, textOpen, note;
static int unit(int v) { static int d = 0; if (!d) { HDC h = GetDC(0); d = GetDeviceCaps(h, LOGPIXELSY); ReleaseDC(0, h); } return MulDiv(v, d, 96); }
static void place(int w, int h) {
    HMONITOR m = MonitorFromWindow(GetForegroundWindow(), MONITOR_DEFAULTTOPRIMARY); MONITORINFO i; i.cbSize = sizeof i; GetMonitorInfoW(m, &i);
    int x = (i.rcMonitor.left + i.rcMonitor.right - w) / 2, y = note.empty() ? (i.rcMonitor.top + i.rcMonitor.bottom - h) / 2 : i.rcMonitor.bottom - h - unit(120);
    SetWindowRgn(panel, CreateRoundRectRgn(0, 0, w + 1, h + 1, unit(24), unit(24)), FALSE);
    SetWindowPos(panel, HWND_TOPMOST, x, y, w, h, SWP_NOACTIVATE | SWP_SHOWWINDOW); InvalidateRect(panel, 0, FALSE); UpdateWindow(panel);
}
static void hidePanel() { eng.menu = false; note.clear(); KillTimer(win, 2); ShowWindow(panel, SW_HIDE); }
static void toast(const S& s) { note = s; place(unit(360), unit(64)); SetTimer(win, 2, 1400, 0); }
static void openMenu() { note.clear(); KillTimer(win, 2); eng.menu = true; sel = 0; place(unit(400), unit(24 + MENUN * 52)); }
static void setMouse(bool on) { eng.mouse = on; toast(texts[3] + L": " + (on ? textOn : textOff)); }
static LRESULT CALLBACK panelProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
    if (m == WM_ERASEBKGND) return 1;
    if (m != WM_PAINT) return DefWindowProcW(h, m, w, l);
    PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps); RECT r; GetClientRect(h, &r); HDC mem = CreateCompatibleDC(dc); HBITMAP bmp = CreateCompatibleBitmap(dc, r.right, r.bottom); HGDIOBJ ob = SelectObject(mem, bmp);
    HBRUSH bg = CreateSolidBrush(RGB(20, 27, 42)), hot = CreateSolidBrush(RGB(249, 115, 22)); FillRect(mem, &r, bg); SetBkMode(mem, TRANSPARENT);
    HFONT f = CreateFontW(-unit(20), 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI"); HGDIOBJ of = SelectObject(mem, f);
    if (!note.empty()) { SetTextColor(mem, RGB(255, 255, 255)); DrawTextW(mem, note.c_str(), -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS); }
    else for (int i = 0; i < MENUN; i++) {
        RECT q = { unit(12), unit(12 + i * 52), r.right - unit(12), unit(12 + i * 52 + 48) }; if (i == sel) FillRect(mem, &q, hot);
        SetTextColor(mem, i == sel ? RGB(20, 16, 12) : RGB(240, 236, 230)); q.left += unit(16); q.right -= unit(16);
        S t = texts[i]; if (i == 3) t += L": " + (eng.mouse ? textOn : textOff); DrawTextW(mem, t.c_str(), -1, &q, DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    }
    BitBlt(dc, 0, 0, r.right, r.bottom, mem, 0, 0, SRCCOPY); SelectObject(mem, of); SelectObject(mem, ob); DeleteObject(f); DeleteObject(bg); DeleteObject(hot); DeleteObject(bmp); DeleteDC(mem); EndPaint(h, &ps); return 0;
}
static void act(Act a) {
    switch (a) {
    case ACT_MOUSE: setMouse(!eng.mouse); break;
    case ACT_MENU: if (eng.menu) hidePanel(); else openMenu(); break;
    case ACT_UP: tap(VK_VOLUME_UP); break;
    case ACT_DOWN: tap(VK_VOLUME_DOWN); break;
    case ACT_MUTE: tap(VK_VOLUME_MUTE); break;
    case ACT_TASKS: eng.mouse = true; key(VK_LWIN, true); tap(VK_TAB); key(VK_LWIN, false); break;  // okno wybiera się potem padem
    case ACT_DESKTOP: key(VK_LWIN, true); tap('D'); key(VK_LWIN, false); break;
    case ACT_KEYBOARD: eng.mouse = true; keyboard(); break;
    default: break;
    }
}
static void run(const std::vector<Event>& ev) {
    for (auto& e : ev) switch (e.t) {
    case EV_MOVE: moveBy(e.a, e.b); break;
    case EV_WHEEL: mouseEv(e.b ? 0x1000 : MOUSEEVENTF_WHEEL, 0, 0, e.a); break;
    case EV_BUTTON: {
        bool right = (e.a == 1) != (GetSystemMetrics(SM_SWAPBUTTON) != 0);
        mouseEv(right ? (e.b ? MOUSEEVENTF_RIGHTDOWN : MOUSEEVENTF_RIGHTUP) : (e.b ? MOUSEEVENTF_LEFTDOWN : MOUSEEVENTF_LEFTUP), 0, 0, 0); break;
    }
    case EV_KEY: key(e.a, e.b != 0); break;
    case EV_ACT: act((Act)e.a); break;
    case EV_NAV:
        if (!eng.menu) break;
        if (e.a == 3) hidePanel();
        else if (e.a == 2) { Act a = MENU[sel]; if (a != ACT_UP && a != ACT_DOWN && a != ACT_MUTE) hidePanel(); act(a); }
        else { sel = (sel + e.a + MENUN) % MENUN; InvalidateRect(panel, 0, FALSE); }
        break;
    }
}

// ───── ustawienia (zapisuje je program w pliku pad.ini) ─────
static FILETIME iniTime() { WIN32_FILE_ATTRIBUTE_DATA d; memset(&d, 0, sizeof d); GetFileAttributesExW(iniPath.c_str(), GetFileExInfoStandard, &d); return d.ftLastWriteTime; }
static bool loadCfg() {
    Config c; c.speed = (float)iniInt(L"speed", 5, 1, 10); c.scroll = (float)iniInt(L"scroll", 5, 1, 10); c.pauseInGames = iniInt(L"pause", 1, 0, 1) != 0;
    const wchar_t* k[4] = { L"cMouse", L"cMenu", L"cUp", L"cDown" }; for (int i = 0; i < 4; i++) { unsigned v = (unsigned)iniInt(k[i], 0, 0, 0x1FFFF); c.combo[i] = v & (v - 1) ? v : 0; }
    const wchar_t* kinds[3] = { L"XI", L"DS4", L"DS5" };
    for (int i = 0; i < 3; i++) for (int j = 0; j < 2; j++) {
        int v[7]; if (swscanf(ini((S(L"cal.") + kinds[i]).c_str(), j ? L"R" : L"L").c_str(), L"%d,%d,%d,%d,%d,%d,%d", v, v + 1, v + 2, v + 3, v + 4, v + 5, v + 6) != 7) continue;
        Stick s; float* t[7] = { &s.cx, &s.cy, &s.minx, &s.maxx, &s.miny, &s.maxy, &s.dz }; bool ok = true;
        for (int n = 0; n < 7; n++) { *t[n] = v[n] / 10000.0f; ok = ok && v[n] >= -15000 && v[n] <= 15000; }
        if (ok && s.minx < s.cx && s.cx < s.maxx && s.miny < s.cy && s.cy < s.maxy && s.dz >= 0 && s.dz < .9f) { s.dz = std::max(s.dz, .06f); c.cal[i][j] = s; }
    }
    const wchar_t* tk[MENUN] = { L"up", L"down", L"mute", L"mouse", L"tasks", L"desktop", L"keyboard" }; const wchar_t* td[MENUN] = { L"Volume up", L"Volume down", L"Mute", L"Pad as mouse", L"Switch window", L"Show desktop", L"On-screen keyboard" };
    for (int i = 0; i < MENUN; i++) texts[i] = ini(L"txt", tk[i], td[i]);
    textOn = ini(L"txt", L"on", L"on"); textOff = ini(L"txt", L"off", L"off"); textExit = ini(L"txt", L"exit", L"Exit"); textOpen = ini(L"txt", L"open", L"Open Gamepad Calibration");
    eng.cfg = c; return iniInt(L"enabled", 0, 0, 1) != 0;
}

// ───── czy na wierzchu jest gra ─────
static bool ownWindow() {  // w oknie kalibracji pad ma być badany, a nie ruszać kursorem; wyjątkiem jest zakładka z tymi ustawieniami
    HWND w = GetForegroundWindow(); wchar_t t[64] = L""; if (!w) return false; GetWindowTextW(w, t, 63); if (S(t) == L"Pad by Paker") return false;
    DWORD pid = 0; GetWindowThreadProcessId(w, &pid); HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid); if (!h) return false;
    wchar_t p[1024] = L""; DWORD n = 1023; QueryFullProcessImageNameW(h, 0, p, &n); CloseHandle(h); S f = upper(p); return f.substr(f.rfind(L'\\') + 1) == L"GAMEPAD CALIBRATION BY PAKER.EXE";
}
static bool gameInFront() {
    static HRESULT(WINAPI * q)(int*) = fn<HRESULT(WINAPI*)(int*)>(sysProc(L"shell32.dll", "SHQueryUserNotificationState")); int s = 0; if (!q || q(&s) != S_OK) return false;
    if (s == 3) return true;  // Direct3D na wyłączność
    if (s != 2) return false; // 2: jakiś program zajmuje cały ekran
    DWORD pid = 0; GetWindowThreadProcessId(GetForegroundWindow(), &pid); HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid); if (!h) return true;
    wchar_t p[1024] = L""; DWORD n = 1023; QueryFullProcessImageNameW(h, 0, p, &n); CloseHandle(h); S f = upper(p); f = f.substr(f.rfind(L'\\') + 1);
    for (const wchar_t* x : { L"CHROME.EXE", L"MSEDGE.EXE", L"FIREFOX.EXE", L"OPERA.EXE", L"BRAVE.EXE", L"VIVALDI.EXE", L"VLC.EXE", L"MPC-HC64.EXE", L"MPC-BE64.EXE", L"POTPLAYERMINI64.EXE", L"KODI.EXE", L"POWERPNT.EXE", L"EXPLORER.EXE", L"APPLICATIONFRAMEHOST.EXE" }) if (f == x) return false;
    return f.find(L"BY PAKER") == S::npos;
}

// ───── praca w tle ─────
struct Source { Pad p; int kind; DWORD seen, active; bool on; };
static Source src[5]; static std::map<HANDLE, int> pids;  // 0-3 XInput, 4 Sony
static bool idle(const Pad& p) { return !p.btn && fabsf(p.lx) < .35f && fabsf(p.ly) < .35f && fabsf(p.rx) < .35f && fabsf(p.ry) < .35f; }
static void feed(int i, const Pad& p, int kind) { Source& s = src[i]; s.p = p; s.kind = kind; s.on = true; s.seen = GetTickCount(); if (!idle(p)) s.active = s.seen; }
static void rawInput(LPARAM l) {
    static std::vector<BYTE> b; UINT z = 0; GetRawInputData((HRAWINPUT)l, RID_INPUT, NULL, &z, sizeof(RAWINPUTHEADER)); if (!z || z > 65536) return; b.resize(z);
    if (GetRawInputData((HRAWINPUT)l, RID_INPUT, b.data(), &z, sizeof(RAWINPUTHEADER)) == (UINT)-1) return;
    RAWINPUT* r = (RAWINPUT*)b.data(); if (r->header.dwType != RIM_TYPEHID || !r->data.hid.dwSizeHid || !r->data.hid.dwCount) return;
    auto f = pids.find(r->header.hDevice);
    if (f == pids.end()) { int pid = 0; for (auto& p : hidPads()) if (p.h == r->header.hDevice && p.vid == 0x054C) pid = p.pid; f = pids.insert({ r->header.hDevice, pid }).first; }
    if (!f->second) return;
    Pad p; const BYTE* last = r->data.hid.bRawData + (size_t)(r->data.hid.dwCount - 1) * r->data.hid.dwSizeHid;
    if (parseSony(f->second, last, r->data.hid.dwSizeHid, p)) feed(4, p, f->second == 0x05C4 || f->second == 0x09CC ? 1 : 2);
}
static NOTIFYICONDATAW tray; static UINT taskbarMsg;
static void addTray() { Shell_NotifyIconW(NIM_ADD, &tray); }
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (taskbarMsg && m == taskbarMsg) { addTray(); return 0; }
    switch (m) {
    case WM_INPUT: rawInput(l); break;
    case WM_INPUT_DEVICE_CHANGE: pids.clear(); return 0;
    case WM_TIMER: if (w == 2) { if (!eng.menu) hidePanel(); else KillTimer(h, 2); } return 0;
    case WM_APP + 2: return eng.mouse ? 1 : 0;
    case WM_APP + 1:
        if (LOWORD(l) == WM_LBUTTONUP) setMouse(!eng.mouse);
        else if (LOWORD(l) == WM_RBUTTONUP) {
            HMENU k = CreatePopupMenu(); AppendMenuW(k, MF_STRING | (eng.mouse ? MF_CHECKED : 0), 1, texts[3].c_str()); AppendMenuW(k, MF_STRING, 2, textOpen.c_str()); AppendMenuW(k, MF_SEPARATOR, 0, 0); AppendMenuW(k, MF_STRING, 3, textExit.c_str());
            POINT p; GetCursorPos(&p); SetForegroundWindow(h); int c = TrackPopupMenu(k, TPM_RETURNCMD | TPM_NONOTIFY, p.x, p.y, 0, h, 0); DestroyMenu(k);
            if (c == 1) setMouse(!eng.mouse);
            if (c == 2) { S d = exePath(); d = d.substr(0, d.rfind(L'\\') + 1); ShellExecuteW(0, L"open", (d + L"Gamepad Calibration by Paker.exe").c_str(), 0, d.c_str(), SW_SHOW); }
            if (c == 3) DestroyWindow(h);
        }
        return 0;
    case WM_CLOSE: DestroyWindow(h); return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(h, m, w, l);
}
static bool windows() {
    WNDCLASSW c; memset(&c, 0, sizeof c); c.hInstance = inst; c.lpfnWndProc = proc; c.lpszClassName = CLS; RegisterClassW(&c);
    c.lpfnWndProc = panelProc; c.lpszClassName = L"PakerPadPanel"; RegisterClassW(&c);
    win = CreateWindowExW(WS_EX_TOOLWINDOW, CLS, L"Pad by Paker", WS_POPUP, 0, 0, 0, 0, 0, 0, inst, 0);
    panel = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_LAYERED, L"PakerPadPanel", L"Pad by Paker", WS_POPUP, 0, 0, 10, 10, 0, 0, inst, 0);
    if (panel) SetLayeredWindowAttributes(panel, 0, 244, LWA_ALPHA);
    return win && panel;
}
static int agent() {
    HANDLE one = CreateMutexW(0, TRUE, L"Local\\PakerPadDesk"); if (!one || GetLastError() == ERROR_ALREADY_EXISTS) return 0;
    if (!loadCfg()) return 0;
    loadXInput(); taskbarMsg = RegisterWindowMessageW(L"TaskbarCreated"); if (!windows()) return 1;
    RAWINPUTDEVICE r[2] = { { 1, 4, RIDEV_INPUTSINK | RIDEV_DEVNOTIFY, win }, { 1, 5, RIDEV_INPUTSINK | RIDEV_DEVNOTIFY, win } }; RegisterRawInputDevices(r, 2, sizeof r[0]);
    memset(&tray, 0, sizeof tray); tray.cbSize = sizeof tray; tray.hWnd = win; tray.uID = 1; tray.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP; tray.uCallbackMessage = WM_APP + 1; tray.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1)); lstrcpynW(tray.szTip, L"Pad by Paker", 64); addTray();
    eng.mouse = iniInt(L"mouse", 0, 0, 1) != 0;
    LARGE_INTEGER fq, t0, t1; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0); FILETIME cfgT = iniTime(); DWORD probe = 0, check = 0; int use = -1; bool paused = false, fine = false, quit = false; std::vector<Event> ev;
    while (!quit) {
        bool any = use >= 0, fast = any && (eng.mouse || eng.menu) && !paused; if (fast != fine) { if (fast) timeBeginPeriod(1); else timeEndPeriod(1); fine = fast; }
        QueryPerformanceCounter(&t1); float gone = (t1.QuadPart - t0.QuadPart) * 1000.0f / fq.QuadPart, every = fast ? 7.0f : any ? 33.0f : 250.0f;
        if (gone < every) MsgWaitForMultipleObjects(0, 0, FALSE, (DWORD)(every - gone) + 1, QS_ALLINPUT);
        MSG m; while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) { if (m.message == WM_QUIT) { quit = true; break; } TranslateMessage(&m); DispatchMessageW(&m); }
        if (quit) break;
        QueryPerformanceCounter(&t1); float ms = (t1.QuadPart - t0.QuadPart) * 1000.0f / fq.QuadPart; if (ms < every - 1) continue; t0 = t1; ms = std::min(ms, 100.0f);
        DWORD now = GetTickCount();
        if (now - check > 500) {
            check = now; paused = ownWindow() || (eng.cfg.pauseInGames && gameInFront()); FILETIME t = iniTime(); if (CompareFileTime(&t, &cfgT)) { cfgT = t; if (!loadCfg()) break; }
        }
        bool look = now - probe > 2500; if (look) probe = now;  // puste gniazda XInput odpytujemy rzadko, bo to kosztuje
        for (int i = 0; i < 4 && xGet; i++) { if (!src[i].on && !look) continue; XState s; if (xGet(i, &s)) { src[i].on = false; continue; } feed(i, fromXInput(s.g.buttons, s.g.lt, s.g.rt, s.g.lx, s.g.ly, s.g.rx, s.g.ry), 0); }
        if (src[4].on && now - src[4].seen > 1500) src[4].on = false;  // pad Sony nadaje ciągle; cisza to rozłączenie
        // jeden pad naraz: Steam i DS4Windows pokazują ten sam pad dwa razy
        if (use >= 0 && !src[use].on) use = -1;
        for (int i = 0; i < 5; i++) if (src[i].on && (use < 0 || (i != use && idle(src[use].p) && now - src[use].active > 500 && src[i].active > src[use].active))) use = i;
        ev.clear(); eng.step(use < 0 ? Pad() : src[use].p, use < 0 ? 0 : src[use].kind, ms, paused, ev); run(ev);
    }
    ev.clear(); eng.release(ev); run(ev); if (fine) timeEndPeriod(1); Shell_NotifyIconW(NIM_DELETE, &tray); return 0;
}

// Próba na prawdziwym Windows bez pada: udawany ruch ma przesunąć kursor, a menu ma się pokazać i narysować.
static int simtest() {
    loadCfg(); if (!windows()) return 10; SetCursorPos(200, 200); POINT a, b; GetCursorPos(&a); eng.mouse = true; std::vector<Event> ev; Pad p; p.lx = 1; p.ly = .8f;
    for (int i = 0; i < 20; i++) { ev.clear(); eng.step(p, 0, 10, false, ev); run(ev); Sleep(5); }
    GetCursorPos(&b); char t[200]; snprintf(t, sizeof t, "cursor %ld,%ld -> %ld,%ld\n", a.x, a.y, b.x, b.y); print(t); if (b.x < a.x + 100 || b.y < a.y + 60) return 11;
    openMenu(); if (!IsWindowVisible(panel)) return 12; p = Pad(); p.btn = B(13); ev.clear(); eng.step(p, 0, 10, false, ev); run(ev); if (sel != 1) return 13; UpdateWindow(panel);
    HDC d = GetDC(panel); COLORREF hot = GetPixel(d, unit(20), unit(12 + 52 + 6)), bg = GetPixel(d, unit(200), unit(5)); ReleaseDC(panel, d); snprintf(t, sizeof t, "panel %06lx %06lx\n", hot, bg); print(t);
    p.btn = B(1); ev.clear(); eng.step(p, 0, 10, false, ev); run(ev); if (IsWindowVisible(panel) || eng.menu) return 14;
    print("simtest OK\n"); return 0;
}

int WINAPI wWinMain(HINSTANCE h, HINSTANCE, LPWSTR, int) {
    inst = h; SetProcessDPIAware(); wchar_t d[MAX_PATH] = L""; SHGetFolderPathW(0, CSIDL_APPDATA, 0, 0, d); iniPath = S(d) + L"\\Gamepad Calibration by Paker\\pad.ini";
    int n = 0; wchar_t** v = CommandLineToArgvW(GetCommandLineW(), &n); S a = n > 1 ? v[1] : L"";
    if (a == L"--status") return status();
    if (a == L"--wake-list") { std::string o = "["; for (auto& w : wakeList()) o += (o.size() > 1 ? ",{\"name\":" : "{\"name\":") + js(w.name) + ",\"kind\":" + js(w.kind) + ",\"on\":" + (w.on ? "true}" : "false}"); print(o + "]\n"); return 0; }
    if (a == L"--wake-set" && n == 4) return wakeAsk(S(v[2]) == L"1", v[3]);
    if (a == L"--wake-apply" && n == 4) return wakeSet(S(v[2]) == L"1", v[3]);
    if (a == L"--wake-count") { auto all = powerDevices(0, 0); size_t ids = 0; for (auto& x : all) ids += x.second.find(L'\\') != S::npos;
        print(std::to_string(powerDevices(0x04000000).size()) + " " + std::to_string(powerDevices(0).size()) + " " + std::to_string(all.size()) + " " + std::to_string(ids) + "\n"); for (size_t i = 0; i < all.size() && i < 3; i++) print(utf8(all[i].first + L" | " + all[i].second) + "\n"); return 0; }
    if (a == L"--autostart" && n == 3) return setAutostart(S(v[2]) == L"1");
    if (a == L"--quit") { HWND w = FindWindowW(CLS, 0); if (w) PostMessageW(w, WM_CLOSE, 0, 0); for (int i = 0; i < 30 && FindWindowW(CLS, 0); i++) Sleep(100); return FindWindowW(CLS, 0) ? 1 : 0; }
    if (a == L"--simtest") return simtest();
    if (a.empty() || a == L"--agent") return agent();
    return 2;
}
