#pragma once
#include <string>
#include <cstdint>
#include <atomic>
namespace input {
struct Pad;
}
namespace fs1 {
extern bool projective, overhead, ballTrail;
extern std::atomic<unsigned> effects;
void OptionsScreen(int screen);
void GraphicsInput(input::Pad &pad);
void NativeFocus(bool active);
int GraphicsState(std::string *strings);
const char *GraphicsLabel(int i);
void GraphicsUi();
void SyncEffects();
} // namespace fs1
