#include "common/keyboard.h"
#include "common/graphics.h"
#include <atomic>
#include <algorithm>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include "core/input.h"
#include "core/log.h"

namespace fs1 {
namespace {
std::atomic<bool> keys[256]{};
bool Down(unsigned key) { return keys[key].load(std::memory_order_relaxed); }
bool Mapped(unsigned key) {
    switch (key) {
        case VK_UP: case VK_DOWN: case VK_LEFT: case VK_RIGHT:
        case VK_RETURN: case VK_ESCAPE: case VK_BACK: case VK_SPACE:
        case 'W': case 'A': case 'S': case 'D':
        case 'I': case 'J': case 'K': case 'L': case 'Q': case 'E':
        case VK_SHIFT: case VK_CONTROL: return true;
        default: return false;
    }
}
void Release() { for (auto& key : keys) key.store(false, std::memory_order_relaxed); }
}
void KeyboardWindow(void*) {
    LOGR("FS1 keyboard: Enter/Esc=Start, Space/K=A, Backspace/L=B, J=X, I=Y, arrows=D-pad, WASD=left stick, Shift=RT, Ctrl=LT, Q=White, E=Black");
}
bool KeyboardMessage(void*, uint32_t msg, uintptr_t wp, intptr_t, intptr_t* result) {
    if (msg == WM_KILLFOCUS || (msg == WM_ACTIVATE && LOWORD(wp) == WA_INACTIVE)) Release();
    if ((msg == WM_KEYDOWN || msg == WM_KEYUP) && wp < 256 && Mapped(unsigned(wp))) {
        bool held = msg == WM_KEYDOWN;
        bool old = keys[wp].exchange(held, std::memory_order_relaxed);
        if (held && !old) LOGR("FS1 keyboard: press VK %02X", unsigned(wp));
        *result = 0;
        return true;
    }
    return false;
}
void KeyboardPad(int port, input::Pad& pad) {
    if (port != 0) return;
    pad.connected = true;
    if (Down(VK_UP)) pad.buttons |= 1;
    if (Down(VK_DOWN)) pad.buttons |= 2;
    if (Down(VK_LEFT)) pad.buttons |= 4;
    if (Down(VK_RIGHT)) pad.buttons |= 8;
    if (Down(VK_RETURN) || Down(VK_ESCAPE)) pad.buttons |= 16;
    const bool analog[] = {Down(VK_SPACE)||Down('K'), Down(VK_BACK)||Down('L'), Down('J'), Down('I'), Down('E'), Down('Q'), Down(VK_CONTROL), Down(VK_SHIFT)};
    for (unsigned i=0; i<8; ++i) if (analog[i]) pad.analog[i]=255;
    int x=int(Down('D'))-int(Down('A'));
    int y=int(Down('W'))-int(Down('S'));
    if (Down('D') || Down('A')) pad.lx=int16_t(x*32767);
    if (Down('W') || Down('S')) pad.ly=int16_t(y*32767);
    GraphicsInput(pad);
}
}