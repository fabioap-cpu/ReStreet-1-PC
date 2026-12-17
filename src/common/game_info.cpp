#include "app/app.h"
#include "common/graphics.h"
#include "common/keyboard.h"
#include "common/performance.h"

// what the runtime asks of the game; strings must be set, hooks may stay null
const app::GameInfo app::kGame = {
    .title = L"FIFA Street",               // window and splash
    .short_title = L"FIFAStreet",               // message boxes
    .name = L"FIFAStreet",                      // window classes, crash dumps, handover event
    .log = "fifastreet",                        // log file prefix
    .settings = "settings.toml",          // settings file beside the exe
    .splash = L"splash",                  // optional splash.png or splash.bmp beside the exe
    .missing = L"Put the game in the assets folder: its disc image (.iso), or default.xbe with its folders beside it.",
    .release = L"USA, NTSC-U",
    .images = {{"default.xbe", "FIFAStreet"}},  // each recompiled xbe and its exe, for title launches
    .options = {{"performance_overlay", &fs1::showPerformance, nullptr},
                {"fs1_projective_shadows", &fs1::projective, nullptr},
                {"fs1_overhead_shadows", &fs1::overhead, nullptr},
                {"fs1_ball_trail", &fs1::ballTrail, nullptr}},                        // game settings kept in the settings file
    .load = fs1::PerformanceLoad,                      // reads more from the settings file's toml::table
    .save = nullptr,                      // writes more into it
    .init = fs1::PerformanceInit,                      // after the settings load, before the window and boot
    .loaded = nullptr,                    // image in memory, before its entry point runs
    .window = fs1::KeyboardWindow,                    // the game window is up
    .message = fs1::HostMessage,                   // window messages first; true takes one
    .ui = fs1::PerformanceUi,                        // ImGui drawing each frame
    .pad = fs1::KeyboardPad,                       // changes a polled pad
    .rumble = nullptr,                    // changes a rumble before it is set
};
