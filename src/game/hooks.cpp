#include "xdk/hle.h"
#include "common/graphics.h"
#include <cstring>

// USA XBE. The APT screen router sends these two strings in order.
X86_EXTERN_FUNC(__imp__sub_0022B850);
X86_FUNC(sub_0022B850) {
    static thread_local int section = 0;
    const auto caller = X86_MEM32(ctx.esp);
    if (caller == 0xA3A48 || caller == 0xA3A65 || caller == 0x8CEE3) {
        const auto addr = X86_MEM32(ctx.esp + 8);
        const char* text = addr ? X86_PTR(char, addr) : "";
        if (caller == 0xA3A65) {
            fs1::OptionsScreen((section == 1 && !std::strcmp(text, "0300")) ||
                               (section == 2 && !std::strcmp(text, "0500")) ? section : 0);
        } else {
            section = !std::strcmp(text, "MAIN") ? 1 : !std::strcmp(text, "INGAME") ? 2 : 0;
            fs1::OptionsScreen(false);
        }
    }
    __imp__sub_0022B850(ctx, base);
}

// Keep the engine's own per-scene state, including the animated shadow intensity.
X86_EXTERN_FUNC(__imp__sub_00134AA0);
X86_FUNC(sub_00134AA0) {
    unsigned mask = fs1::effects.load();
    uint8_t proj = X86_MEM8(0x2C5640), overhead = X86_MEM8(0x2C5641);
    if (!(mask & 1)) X86_MEM8(0x2C5640) = 0;
    if (!(mask & 2)) X86_MEM8(0x2C5641) = 0;
    __imp__sub_00134AA0(ctx, base);
    if (!(mask & 1)) X86_MEM8(0x2C5640) = proj;
    if (!(mask & 2)) X86_MEM8(0x2C5641) = overhead;
}
X86_EXTERN_FUNC(__imp__sub_00031240);
X86_FUNC(sub_00031240) {
    const bool suppress = !(fs1::effects.load() & 4);
    uint8_t trail = X86_MEM8(0x2BE778);
    if (suppress) X86_MEM8(0x2BE778) = 0;
    __imp__sub_00031240(ctx, base);
    if (suppress) X86_MEM8(0x2BE778) = trail;
}
// The player silhouette uses a separate projection path with no enable flag.
// A null model takes the original early return, including guest stack cleanup.
X86_EXTERN_FUNC(__imp__sub_001348C0);
X86_FUNC(sub_001348C0) {
    auto arg = ctx.esp + 4;
    auto model = X86_MEM32(arg);
    bool hide = !(fs1::effects.load() & 1);
    if (hide) X86_MEM32(arg) = 0;
    __imp__sub_001348C0(ctx, base);
    if (hide) X86_MEM32(arg) = model;
}
