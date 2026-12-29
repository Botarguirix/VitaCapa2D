#include "../log.h"
#include "Window.hpp"
#include <psp2/ctrl.h>
#include <psp2/touch.h>
#include <cstring>
#include <cstdio>
#include <vector>
#include <psp2/kernel/processmgr.h>

namespace sf {
namespace {
SceCtrlData g_pad;
SceTouchData g_touch;
bool g_init = false, g_front = true, g_rear = false, g_down = false, g_tap = false;
Vector2f g_tapAt;
struct Tap { float at, x, y; bool done; };
std::vector<Tap> g_taps;   // toques grabados

void init() {
    if (g_init) return;
    sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG_WIDE);
    sceTouchSetSamplingState(SCE_TOUCH_PORT_FRONT, SCE_TOUCH_SAMPLING_STATE_START);
    g_init = true;
}
bool btn(uint32_t m) { return (g_pad.buttons & m) != 0; }
float stick(uint8_t v) { float f = (v - 128) / 127.f * 100.f; return f > 100 ? 100 : f < -100 ? -100 : f; }
// Orden de botones de un mando de Xbox en SFML/Windows: A B X Y LB RB Back Start LS RS
const uint32_t kButtons[] = {SCE_CTRL_CROSS, SCE_CTRL_CIRCLE, SCE_CTRL_SQUARE, SCE_CTRL_TRIANGLE,
                             SCE_CTRL_LTRIGGER | SCE_CTRL_L1, SCE_CTRL_RTRIGGER | SCE_CTRL_R1, SCE_CTRL_SELECT, SCE_CTRL_START, 0, 0};  // L/R: gatillo de la Vita o L1/R1 (mando de PS TV)
// Mando grabado : pulsa botones a su hora, para probar lo que hace una persona
struct Press { float at, len; uint32_t m; };
std::vector<Press> g_script;
uint64_t g_script0 = 0; float g_scriptT = 0;
}  // namespace

// «segundo:botones:duración» separados por espacios; X O Q T, U D L R (cruceta), S (START), E (SELECT), I y J (L y R de arriba)
// scriptMark: llámala al terminar una carga y el reloj del guion pasa a 100 s: lo que sigue no depende de lo que tarde en cargar
void vitainput::scriptMark() { if (g_scriptT < 100) g_scriptT = 100; }
void vitainput::script(const char* s) {
    g_script.clear(); g_taps.clear(); g_scriptT = 0; g_script0 = sceKernelGetProcessTimeWide();
    float at, len; char k[16]; int n;
    for (;;) {
        float x, y;
        if (sscanf(s, " %f@%f,%f%n", &at, &x, &y, &n) == 3) { g_taps.push_back({at, x, y, false}); s += n; continue; }   // «segundo@x,y»: un toque
        if (sscanf(s, " %f:%15[A-Z]:%f%n", &at, k, &len, &n) != 3) break;
        uint32_t m = 0;
        for (char* c = k; *c; c++)
            m |= *c == 'X' ? SCE_CTRL_CROSS : *c == 'O' ? SCE_CTRL_CIRCLE : *c == 'Q' ? SCE_CTRL_SQUARE : *c == 'T' ? SCE_CTRL_TRIANGLE : *c == 'U' ? SCE_CTRL_UP
               : *c == 'D' ? SCE_CTRL_DOWN : *c == 'L' ? SCE_CTRL_LEFT : *c == 'R' ? SCE_CTRL_RIGHT : *c == 'S' ? SCE_CTRL_START : *c == 'E' ? SCE_CTRL_SELECT : *c == 'I' ? SCE_CTRL_LTRIGGER : *c == 'J' ? SCE_CTRL_RTRIGGER : 0;
        g_script.push_back({at, len, m}); s += n;
    }
}

void vitainput::poll() {
    init();
    sceCtrlPeekBufferPositive(0, &g_pad, 1);
    sceTouchPeek(SCE_TOUCH_PORT_FRONT, &g_touch, 1);
    if (!g_front) g_touch.reportNum = 0;
    g_tap = g_touch.reportNum > 0 && !g_down; g_down = g_touch.reportNum > 0;
    if (g_tap) g_tapAt = Vector2f(g_touch.report[0].x / 2.f, g_touch.report[0].y / 2.f);
    static int logs = 30;   // los primeros toques van al registro, para comprobarlos en la consola
    if (g_tap && logs > 0) { logs--; LOGI("táctil delantero: %.0f, %.0f", g_tapAt.x, g_tapAt.y); }
    if (g_rear) {   // el panel trasero hace de L y R: mitad izquierda y derecha de su parte alta, con hueco en el centro para los dedos
        SceTouchData r; static uint32_t was = 0; uint32_t m = 0;
        if (sceTouchPeek(SCE_TOUCH_PORT_BACK, &r, 1) >= 0) for (unsigned i = 0; i < r.reportNum; i++) {
            const int x = r.report[i].x, y = r.report[i].y;
            if (y < 620 && x < 800) m |= SCE_CTRL_LTRIGGER; else if (y < 620 && x > 1120) m |= SCE_CTRL_RTRIGGER;
        }
        if (m & ~was && logs > 0) { logs--; LOGI("táctil trasero: %s (%d, %d)", m & SCE_CTRL_LTRIGGER ? "L" : "R", r.report[0].x, r.report[0].y); }
        was = m; g_pad.buttons |= m;
    }
    if (!g_script.empty() || !g_taps.empty()) {
        // con el mismo tope de 50 ms por frame: un tirón no se come botones
        const uint64_t now = sceKernelGetProcessTimeWide();
        g_scriptT += std::min(0.05f, (now - g_script0) / 1e6f); g_script0 = now; const float t = g_scriptT;
        for (auto& p : g_script) if (t >= p.at && t < p.at + p.len) g_pad.buttons |= p.m;
        if (g_front) for (auto& p : g_taps) if (!p.done && t >= p.at) { p.done = true; g_tap = true; g_tapAt = Vector2f(p.x, p.y); break; }
    }
}
void vitainput::setTouch(bool front, bool rear) {
    init();
    if (rear != g_rear) sceTouchSetSamplingState(SCE_TOUCH_PORT_BACK, rear ? SCE_TOUCH_SAMPLING_STATE_START : SCE_TOUCH_SAMPLING_STATE_STOP);
    g_front = front; g_rear = rear;
}
bool vitainput::tap(float& x, float& y) { if (!g_tap) return false; x = g_tapAt.x; y = g_tapAt.y; return true; }

bool Keyboard::isKeyPressed(Key k) {
    switch (k) {
    case Up: return btn(SCE_CTRL_UP) || g_pad.ly < 40;
    case Down: return btn(SCE_CTRL_DOWN) || g_pad.ly > 216;
    case Left: return btn(SCE_CTRL_LEFT) || g_pad.lx < 40;
    case Right: return btn(SCE_CTRL_RIGHT) || g_pad.lx > 216;
    case Enter: case Z: return btn(SCE_CTRL_CROSS);
    case Escape: case X: return btn(SCE_CTRL_CIRCLE);
    case C: case A: return btn(SCE_CTRL_SQUARE);
    case S: return btn(SCE_CTRL_TRIANGLE);
    case LShift: case Q: return btn(SCE_CTRL_LTRIGGER);
    case LControl: case W: return btn(SCE_CTRL_RTRIGGER);
    case Tab: case I: return btn(SCE_CTRL_SELECT);
    default: return false;
    }
}

bool Joystick::isConnected(unsigned j) { return j == 0; }
unsigned Joystick::getButtonCount(unsigned j) { return j == 0 ? 10 : 0; }
bool Joystick::hasAxis(unsigned j, Axis) { return j == 0; }
bool Joystick::isButtonPressed(unsigned j, unsigned b) { return j == 0 && b < 10 && kButtons[b] && btn(kButtons[b]); }
float Joystick::getAxisPosition(unsigned j, Axis a) {
    if (j != 0) return 0;
    switch (a) {
    case X: return stick(g_pad.lx);
    case Y: return stick(g_pad.ly);
    case U: return stick(g_pad.rx);
    case V: return stick(g_pad.ry);
    case PovX: return btn(SCE_CTRL_LEFT) ? -100.f : btn(SCE_CTRL_RIGHT) ? 100.f : 0.f;
    case PovY: return btn(SCE_CTRL_UP) ? 100.f : btn(SCE_CTRL_DOWN) ? -100.f : 0.f;  // como XInput en SFML
    default: return 0;
    }
}
Joystick::Identification Joystick::getIdentification(unsigned) { return Identification(); }

bool Mouse::isButtonPressed(Button b) { return b == Left && g_touch.reportNum > 0; }
Vector2i Mouse::getPosition() {
    if (!g_touch.reportNum) return {0, 0};
    return {g_touch.report[0].x / 2, g_touch.report[0].y / 2};  // táctil 1920x1088 → 960x544
}

}  // namespace sf
