// Pad w Windowsie: logika bez wywołań systemu (testy: tests/pad-logic.cpp).
// Numery przycisków jak w Gamepad API: 0 A, 1 B, 2 X, 3 Y, 4 LB, 5 RB, 6 LT, 7 RT, 8 Back, 9 Start, 10 L3, 11 R3, 12-15 góra dół lewo prawo, 16 Home.
#pragma once
#include <math.h>
#include <string.h>
#include <vector>

struct Pad { float lx = 0, ly = 0, rx = 0, ry = 0, lt = 0, rt = 0; unsigned btn = 0; };  // Y w dół dodatnie
inline unsigned B(int i) { return 1u << i; }
inline float axis8(unsigned char v) { float f = (v - 128) / 127.0f; return f < -1 ? -1 : f; }

inline void sonyButtons(const unsigned char* b, Pad& p) {
    static const unsigned hat[9] = { B(12), B(12) | B(15), B(15), B(15) | B(13), B(13), B(13) | B(14), B(14), B(14) | B(12), 0 };
    int h = b[0] & 15; p.btn = hat[h > 8 ? 8 : h];
    if (b[0] & 0x10) p.btn |= B(2);
    if (b[0] & 0x20) p.btn |= B(0);
    if (b[0] & 0x40) p.btn |= B(1);
    if (b[0] & 0x80) p.btn |= B(3);
    static const int m[8] = { 4, 5, 6, 7, 8, 9, 10, 11 };
    for (int i = 0; i < 8; i++) if (b[1] & (1 << i)) p.btn |= B(m[i]);
    if (b[2] & 1) p.btn |= B(16);
}
// Raport wejściowy pada Sony razem z numerem raportu. Windows dopełnia raporty Bluetooth do pełnej długości, dlatego USB poznajemy po 64 bajtach.
inline bool parseSony(int pid, const unsigned char* d, size_t n, Pad& out) {
    bool ds5 = pid == 0x0ce6 || pid == 0x0df2, ds4 = pid == 0x05c4 || pid == 0x09cc;
    if ((!ds5 && !ds4) || n < 10) return false;
    const unsigned char* s; bool wide = false;
    if (d[0] == 0x01) { s = d + 1; wide = ds5 && n == 64; }
    else if (ds5 && d[0] == 0x31 && n >= 14) { s = d + 2; wide = true; }
    else if (ds4 && d[0] == 0x11 && n >= 14) s = d + 3;
    else return false;
    Pad p; p.lx = axis8(s[0]); p.ly = axis8(s[1]); p.rx = axis8(s[2]); p.ry = axis8(s[3]);
    if (wide) { p.lt = s[4] / 255.0f; p.rt = s[5] / 255.0f; sonyButtons(s + 7, p); }
    else { sonyButtons(s + 4, p); p.lt = s[7] / 255.0f; p.rt = s[8] / 255.0f; }
    out = p; return true;
}
// Wartości XINPUT_GAMEPAD
inline Pad fromXInput(unsigned short w, unsigned char lt, unsigned char rt, short lx, short ly, short rx, short ry) {
    static const int m[16] = { 12, 13, 14, 15, 9, 8, 10, 11, 4, 5, 16, -1, 0, 1, 2, 3 };
    Pad p; for (int i = 0; i < 16; i++) if ((w & (1 << i)) && m[i] >= 0) p.btn |= B(m[i]);
    p.lt = lt / 255.0f; p.rt = rt / 255.0f; if (p.lt > .5f) p.btn |= B(6); if (p.rt > .5f) p.btn |= B(7);
    p.lx = lx / 32767.0f; p.ly = -ly / 32767.0f; p.rx = rx / 32767.0f; p.ry = -ry / 32767.0f; return p;
}

struct Stick { float cx = 0, cy = 0, minx = -1, maxx = 1, miny = -1, maxy = 1, dz = .18f; };
inline float scaled(float v, float c, float mn, float mx) { float d = v >= c ? mx - c : c - mn, r = d > .05f ? (v - c) / d : v - c; return r > 1 ? 1 : r < -1 ? -1 : r; }
inline void apply(const Stick& s, float& x, float& y) {  // to samo, co applyStick w calibration.js
    float a = scaled(x, s.cx, s.minx, s.maxx), b = scaled(y, s.cy, s.miny, s.maxy), r = hypotf(a, b);
    if (r <= s.dz || r == 0) { x = y = 0; return; }
    float k = (r - s.dz) / (1 - s.dz); if (k > 1) k = 1; x = a * k / r; y = b * k / r;
}

enum Act { ACT_NONE, ACT_MOUSE, ACT_MENU, ACT_UP, ACT_DOWN, ACT_MUTE, ACT_TASKS, ACT_DESKTOP, ACT_KEYBOARD };
enum Ev { EV_MOVE, EV_WHEEL, EV_BUTTON, EV_KEY, EV_ACT, EV_NAV };  // NAV: ruch po menu, a = -1/1, 2 = wybierz, 3 = zamknij
struct Event { Ev t; int a, b; };
enum Key { K_UP = 0x26, K_DOWN = 0x28, K_LEFT = 0x25, K_RIGHT = 0x27, K_ENTER = 0x0D, K_ESC = 0x1B, K_BACK = 0xA6, K_FORWARD = 0xA7 };

struct Config {
    float speed = 5, scroll = 5; bool pauseInGames = true;
    unsigned combo[4] = { 0, 0, 0, 0 };  // mysz, menu, głośniej, ciszej
    Stick cal[3][2];                     // XInput, DS4, DS5 × lewy, prawy
};

class Engine {
public:
    Config cfg; bool mouse = false, menu = false;
    // kind: 0 XInput, 1 DS4, 2 DS5; paused: gra na pełnym ekranie, wtedy mysz milczy, a skróty działają dalej
    void step(Pad p, int kind, float ms, bool paused, std::vector<Event>& out) {
        apply(cfg.cal[kind][0], p.lx, p.ly); apply(cfg.cal[kind][1], p.rx, p.ry);
        static const Act acts[4] = { ACT_MOUSE, ACT_MENU, ACT_UP, ACT_DOWN };
        bool combo = false;
        for (int i = 0; i < 4; i++) {
            unsigned c = cfg.combo[i];
            if (!c || (p.btn & c) != c) { held[i] = 0; fired[i] = false; continue; }
            combo = true; held[i] += ms;
            if (!fired[i] && held[i] >= 400) { fired[i] = true; held[i] = 0; out.push_back({ EV_ACT, acts[i], 0 }); }
            else if (fired[i] && i >= 2 && held[i] >= 150) { held[i] = 0; out.push_back({ EV_ACT, acts[i], 0 }); }
        }
        unsigned down = p.btn & ~prev; prev = p.btn;
        if (menu) {
            release(out);
            int dir = (p.btn & B(12)) || p.ly < -.6f ? -1 : (p.btn & B(13)) || p.ly > .6f ? 1 : 0;
            if (dir && !combo) { navT -= ms; if (dir != navDir) { navDir = dir; navT = 350; out.push_back({ EV_NAV, dir, 0 }); } else if (navT <= 0) { navT = 120; out.push_back({ EV_NAV, dir, 0 }); } }
            else navDir = 0;
            if (!combo && (down & B(0))) out.push_back({ EV_NAV, 2, 0 });
            else if (!combo && (down & B(1))) out.push_back({ EV_NAV, 3, 0 });
            return;
        }
        if (!mouse || paused) { release(out); return; }
        float slow = p.lt > .3f ? .3f : 1, r = hypotf(p.lx, p.ly);
        if (r > 0) {
            float v = powf(r, 1.8f) * cfg.speed * 260 * ms / 1000 * slow / r;  // px; 5 = ok. 1300 px/s przy pełnym wychyleniu
            fx += p.lx * v; fy += p.ly * v; int x = (int)fx, y = (int)fy; fx -= x; fy -= y;
            if (x || y) out.push_back({ EV_MOVE, x, y });
        }
        wheel(p.ry, fw, 0, ms, out); wheel(p.rx, fh, 1, ms, out);
        if (combo) { release(out); return; }
        button(0, 0, down, p.btn, out); button(1, 1, down, p.btn, out);
        static const int keys[8][2] = { { 12, K_UP }, { 13, K_DOWN }, { 14, K_LEFT }, { 15, K_RIGHT }, { 2, K_ENTER }, { 3, K_ESC }, { 4, K_BACK }, { 5, K_FORWARD } };
        for (int i = 0; i < 8; i++) {
            if (down & B(keys[i][0])) { tap(keys[i][1], out); rep[i] = 400; }
            else if (i < 4 && (p.btn & B(keys[i][0])) && rep[i] > 0) { rep[i] -= ms; if (rep[i] <= 0) { tap(keys[i][1], out); rep[i] = 60; } }
            else if (!(p.btn & B(keys[i][0]))) rep[i] = 0;
        }
        if (down & B(11)) out.push_back({ EV_ACT, ACT_KEYBOARD, 0 });
    }
    void release(std::vector<Event>& out) {  // nigdy nie zostawia wciśniętego przycisku myszy
        for (int i = 0; i < 2; i++) if (hold[i]) { hold[i] = false; out.push_back({ EV_BUTTON, i, 0 }); }
        for (float& r : rep) r = 0;
        fx = fy = fw = fh = 0;
    }
private:
    unsigned prev = 0; float held[4] = { 0, 0, 0, 0 }; bool fired[4] = { false, false, false, false }, hold[2] = { false, false };
    float fx = 0, fy = 0, fw = 0, fh = 0, navT = 0, rep[8] = { 0, 0, 0, 0, 0, 0, 0, 0 }; int navDir = 0;
    static void tap(int k, std::vector<Event>& o) { o.push_back({ EV_KEY, k, 1 }); o.push_back({ EV_KEY, k, 0 }); }
    void button(int i, int bit, unsigned down, unsigned btn, std::vector<Event>& o) {
        if (down & B(bit)) { if (!hold[i]) { hold[i] = true; o.push_back({ EV_BUTTON, i, 1 }); } }
        else if (hold[i] && !(btn & B(bit))) { hold[i] = false; o.push_back({ EV_BUTTON, i, 0 }); }
    }
    void wheel(float v, float& acc, int horizontal, float ms, std::vector<Event>& o) {
        if (v == 0) { acc = 0; return; }
        acc += v * fabsf(v) * cfg.scroll * 480 * ms / 1000; int w = (int)(acc / 30) * 30; if (!w) return;
        acc -= w; o.push_back({ EV_WHEEL, horizontal ? w : -w, horizontal });
    }
};
