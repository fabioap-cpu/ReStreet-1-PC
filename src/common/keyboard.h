#pragma once
#include <cstdint>
namespace input { struct Pad; }
namespace fs1 {
void KeyboardWindow(void* hwnd);
bool KeyboardMessage(void* hwnd, uint32_t msg, uintptr_t wp, intptr_t lp, intptr_t* result);
void KeyboardPad(int port, input::Pad& pad);
}