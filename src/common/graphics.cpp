#include "common/graphics.h"
#include "common/performance.h"
#include "app/app.h"
#include "core/input.h"

#include <algorithm>
#include <chrono>
#include <string>
#include <mutex>

namespace fs1 {
bool projective = true, overhead = true, ballTrail = true;
std::atomic<unsigned> effects{7};
void SyncEffects() {
    effects.store(unsigned(projective) | (unsigned(overhead) << 1) | (unsigned(ballTrail) << 2));
}

namespace {
enum Row {
    Display,
    Resolution,
    Preset,
    Scale,
    AA,
    Quality,
    Sharpness,
    AF,
    Sync,
    Projected,
    Trail,
    Counter,
    Count
};
std::mutex gate;
std::atomic<bool> available{false};
bool opened = false, drain = false, focused = false;
int selected = 0, pending = 0;
std::string shown[Count];

template <class T, size_t N> int cycle(const T (&values)[N], const T &current, int step) {
    auto i = std::find(values, values + N, current) - values;
    return (int(i == N ? 0 : i) + step + int(N)) % int(N);
}

// All settings changes belong to the presentation thread.
void ApplyGraphics(int row, int delta) {
    auto &s = app::Get();
    constexpr unsigned widths[]{0, 1280, 1600, 1920, 2560, 3840};
    constexpr unsigned scales[]{50, 67, 75, 100, 125, 150, 175, 200};
    constexpr unsigned filters[]{0, 2, 4, 8, 16};
    static const std::string providers[]{"off", "fsr", "xess", "dlss"};
    static const std::string modes[]{"native", "quality", "balanced", "performance"};
    constexpr const char *names[]{"OFF", "AMD FSR", "INTEL XeSS", "NVIDIA DLSS"};
    constexpr const char *qualities[]{"NATIVE", "QUALITY", "BALANCED", "PERFORMANCE"};
    constexpr const char *displays[]{"FULLSCREEN", "BORDERLESS", "WINDOWED"};
    constexpr const char *presets[]{"CUSTOM", "PERFORMANCE", "BALANCED", "QUALITY"};
    constexpr unsigned presetScale[]{0, 75, 100, 150}, presetAF[]{0, 2, 8, 16};
    auto enabled = [&](int i) {
        if (i == Scale)
            return s.upscaler == "off";
        if (i == Quality)
            return s.upscaler != "off";
        if (i == Sharpness)
            return s.upscaler == "fsr";
        return true;
    };
    int preset = 0;
    for (int i = 1; i <= 3; ++i)
        if (s.upscaler == "off" && s.render_percent == presetScale[i] && s.aniso == presetAF[i] && s.vsync &&
            !s.vrr && projective && overhead && ballTrail)
            preset = i;
    if (delta && enabled(row)) {
        switch (row) {
        case Display:
            s.display_mode = app::DisplayMode((int(s.display_mode) + 3 + delta) % 3);
            break;
        case Resolution:
            s.width = widths[cycle(widths, s.width, delta)];
            s.height = s.width * 9 / 16;
            break;
        case Preset:
            preset = preset ? 1 + (preset - 1 + delta + 3) % 3 : (delta > 0 ? 1 : 3);
            s.render_percent = presetScale[preset];
            s.aniso = presetAF[preset];
            s.vsync = true;
            s.vrr = false;
            s.upscaler = "off";
            projective = overhead = ballTrail = true;
            break;
        case Scale:
            s.render_percent = scales[cycle(scales, s.render_percent, delta)];
            break;
        case AA:
            s.upscaler = providers[cycle(providers, s.upscaler, delta)];
            break;
        case Quality:
            s.upscaler_mode = modes[cycle(modes, s.upscaler_mode, delta)];
            break;
        case Sharpness:
            s.upscaler_sharpness = std::clamp(int(s.upscaler_sharpness) + delta * 10, 0, 100);
            break;
        case AF:
            s.aniso = filters[cycle(filters, s.aniso, delta)];
            break;
        case Sync: {
            int sync = ((s.vrr ? 2 : int(s.vsync)) + 3 + delta) % 3;
            s.vrr = sync == 2;
            s.vsync = sync == 1;
            break;
        }
        case Projected:
            overhead = projective = !projective;
            break;

        case Trail:
            ballTrail = !ballTrail;
            break;
        case Counter:
            showPerformance = !showPerformance;
            break;
        }
        SyncEffects();
        app::Save();
        if (row == Resolution || row == Display)
            app::ApplyDisplay();
    }

    auto on = [](bool b) { return b ? "ON" : "OFF"; };
    std::string values[Count]{displays[unsigned(s.display_mode) % 3],
                              s.width && s.height ? std::to_string(s.width) + "x" + std::to_string(s.height)
                                                  : "DESKTOP",
                              presets[preset],
                              enabled(Scale) ? std::to_string(s.render_percent) + "%" : "AA MODE",
                              names[cycle(providers, s.upscaler, 0)],
                              qualities[cycle(modes, s.upscaler_mode, 0)],
                              std::to_string(s.upscaler_sharpness) + "%",
                              s.aniso ? std::to_string(s.aniso) + "x" : "ORIGINAL",
                              s.vrr     ? "VRR"
                              : s.vsync ? "V-SYNC"
                                        : "OFF",
                              on(projective),
                              on(ballTrail),
                              on(showPerformance)};
    for (int i = 0; i < Count; i++)
        shown[i] = enabled(i) || i == Scale ? values[i] : "-";
}
} // namespace

const char *GraphicsLabel(int i) {
    constexpr const char *names[]{"DISPLAY", "RESOLUTION",     "PRESET",        "SCALE",
                                  "AA",      "AA MODE",        "FSR SHARPNESS", "ANISOTROPIC",
                                  "SYNC",    "PLAYER SHADOWS", "BALL TRAIL",    "FPS COUNTER"};
    return names[i];
}

void NativeFocus(bool active) {
    std::lock_guard lock(gate);
    focused = active;
}
int GraphicsState(std::string *strings) {
    std::lock_guard lock(gate);
    if (!opened)
        return -1;
    for (int i = 0; i < 6; i++)
        strings[i] = shown[(selected / 6) * 6 + i];
    return selected;
}
void OptionsScreen(int screen) {
    std::lock_guard lock(gate);
    drain |= opened;
    available = screen != 0;
    opened = focused = false;
    pending = 0;
}
void GraphicsInput(input::Pad &p) {
    using namespace std::chrono;
    std::lock_guard lock(gate);
    static int held = 0;
    static steady_clock::time_point repeat;
    int keys = (p.buttons & 31) | (p.analog[0] > 64 ? 32 : 0) | (p.analog[1] > 64 ? 64 : 0) |
               (p.analog[2] > 64 ? 128 : 0) |
               (p.ly > 17000    ? 1
                : p.ly < -17000 ? 2
                                : 0) |
               (p.lx < -17000  ? 4
                : p.lx > 17000 ? 8
                               : 0);
    int hit = keys & ~held;
    held = keys;
    auto now = steady_clock::now();
    if (hit & 15)
        repeat = now + milliseconds(390);
    else if ((keys & 15) && now >= repeat) {
        hit |= keys & 15;
        repeat = now + milliseconds(150);
    }
    if (drain)
        drain = keys != 0;
    else if (!available)
        return;
    else if (!opened) {
        if (!focused || !(hit & (16 | 32 | 4 | 8)))
            return;
        opened = true;
        selected = 0;
        pending = 0;
    } else if (hit & (16 | 64)) {
        opened = false;
        drain = true;
        pending = 0;
    } else {
        if (hit & 3) {
            selected = (selected + Count + ((hit & 1) ? -1 : 1)) % Count;
            pending = 0;
        } else if (hit & (4 | 8 | 32))
            pending = (hit & 4) ? -1 : 1;
    }
    p = {};
    p.connected = true;
}
void GraphicsUi() {
    if (!available)
        return;
    std::lock_guard lock(gate);
    ApplyGraphics(selected, pending);
    pending = 0;
}
} // namespace fs1
