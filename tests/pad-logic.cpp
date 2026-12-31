// g++ -std=c++17 -Wall -Wextra -Werror tests/pad-logic.cpp -o pad-logic && ./pad-logic
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include "../pad/logic.h"
typedef std::vector<Event> Ev_;
static int count(const Ev_& e, Ev t, int a, int b = -9) { int n = 0; for (auto& x : e) if (x.t == t && x.a == a && (b == -9 || x.b == b)) n++; return n; }
int main() {
    unsigned char r[78] = { 1, 255, 0, 128, 128, 0, 255, 0, 0x28, 0x30, 1 }; Pad p;
    assert(parseSony(0x0ce6, r, 64, p) && p.lx == 1 && p.ly == -1 && p.rt == 1 && p.btn == (B(0) | B(8) | B(9) | B(16)));   // DualSense USB
    unsigned char s[78] = { 1, 128, 128, 128, 255, 0x40, 0x02, 0, 255, 0 };
    assert(parseSony(0x0ce6, s, 78, p) && p.ry == 1 && p.lt == 1 && p.btn == (B(1) | B(12) | B(5)));                       // DualSense Bluetooth, raport skrócony
    assert(parseSony(0x09cc, s, 64, p) && p.btn == (B(1) | B(12) | B(5)));                                                 // DualShock 4
    unsigned char x[78] = { 0x31, 0, 0, 128, 128, 128, 0, 0, 0, 0x83, 0, 0 };
    assert(parseSony(0x0ce6, x, 78, p) && p.lx == -1 && p.btn == (B(3) | B(15) | B(13)));
    unsigned char y[78] = { 0x11, 0, 0, 128, 255, 128, 128, 8, 0, 0, 0, 0 };
    assert(parseSony(0x05c4, y, 78, p) && p.ly == 1 && p.btn == 0);
    assert(!parseSony(0x1234, r, 64, p) && !parseSony(0x0ce6, r, 5, p) && !parseSony(0x0ce6, y, 78, p));
    p = fromXInput(0x1021, 255, 0, 32767, 32767, 0, -32768); assert(p.lx == 1 && p.ly == -1 && p.ry > .99f && p.btn == (B(0) | B(8) | B(12) | B(6)));

    Engine e; Ev_ o; Pad n;
    n.lx = 1; e.step(n, 0, 100, false, o); assert(o.empty());                         // mysz wyłączona: nic
    e.mouse = true; e.step(n, 0, 100, false, o); assert(o.size() == 1 && o[0].t == EV_MOVE && o[0].a >= 125 && o[0].a <= 135 && o[0].b == 0);
    o.clear(); e.step(n, 0, 100, true, o); assert(o.empty());                          // gra na pełnym ekranie
    Pad drift; drift.lx = .12f; e.step(drift, 0, 1000, false, o); assert(o.empty());   // drift w martwej strefie
    e.cfg.cal[0][0].cx = .3f; e.cfg.cal[0][0].dz = .05f; Pad off; off.lx = .3f; e.step(off, 0, 1000, false, o); assert(o.empty()); e.cfg.cal[0][0] = Stick();
    Pad a; a.btn = B(0); e.step(a, 0, 8, false, o); e.step(a, 0, 8, false, o); assert(o.size() == 1 && count(o, EV_BUTTON, 0, 1) == 1);
    o.clear(); e.step(a, 0, 8, true, o); assert(count(o, EV_BUTTON, 0, 0) == 1);       // pauza puszcza przycisk
    o.clear(); e.step(a, 0, 8, false, o); assert(o.empty()); e.step(Pad(), 0, 8, false, o); assert(o.empty());
    Pad w; w.ry = -1; e.step(w, 0, 100, false, o); assert(o.size() == 1 && o[0].t == EV_WHEEL && o[0].a > 0);
    o.clear(); Pad d; d.btn = B(13); for (int i = 0; i < 60; i++) e.step(d, 0, 10, false, o); assert(count(o, EV_KEY, K_DOWN, 1) >= 3 && count(o, EV_KEY, K_DOWN, 1) == count(o, EV_KEY, K_DOWN, 0));

    o.clear(); e.step(Pad(), 0, 8, false, o); e.cfg.combo[1] = B(8) | B(3); e.cfg.combo[2] = B(8) | B(12);
    Pad c; c.btn = B(8) | B(3); for (int i = 0; i < 100; i++) e.step(c, 0, 10, false, o);
    assert(count(o, EV_ACT, ACT_MENU) == 1 && count(o, EV_KEY, K_ESC) == 0);           // raz na przytrzymanie, bez Esc
    o.clear(); e.step(Pad(), 0, 8, false, o); c.btn = B(8) | B(12); for (int i = 0; i < 100; i++) e.step(c, 0, 10, true, o);
    assert(count(o, EV_ACT, ACT_UP) >= 4 && o.size() == (size_t)count(o, EV_ACT, ACT_UP));
    o.clear(); e.step(Pad(), 0, 8, false, o); c.btn = B(8) | B(3); for (int i = 0; i < 20; i++) e.step(c, 0, 10, false, o); assert(o.empty());  // za krótko
    e.step(Pad(), 0, 8, false, o); e.menu = true; e.step(d, 0, 10, false, o); assert(count(o, EV_NAV, 1) == 1);
    o.clear(); e.step(a, 0, 10, false, o); assert(o.size() == 1 && o[0].t == EV_NAV && o[0].a == 2);
    e.menu = false; o.clear(); e.step(a, 0, 10, false, o); assert(o.empty());          // wybór w menu nie klika pod spodem
    puts("Pad logic tests passed"); return 0;
}
