#include "common/performance.h"
#include "common/keyboard.h"
#include "app/app.h"
#include <imgui.h>
#include <windows.h>
#include <shellapi.h>
#include <atomic>
namespace fs1 {
bool showPerformance = true;
namespace { std::atomic<bool> overlayEnabled{true}; }
void PerformanceLoad(const void*) {
    overlayEnabled.store(showPerformance);
    // Preserve the controls already validated for this title; do not merge a second keyboard layout.
    app::Get().keyboard = false;
    app::Get().mouse = false;
    // Keep the game and presentation at the original 60 Hz, regardless of old configuration values.
    app::Get().fps_cap = 60;
    app::Get().interp = false;
}
void PerformanceInit() { PerformanceLoad(nullptr); }
bool HostMessage(void* hwnd, uint32_t msg, uintptr_t wp, intptr_t lp, intptr_t* result) {
    if(wp==VK_F10 && (msg==WM_KEYDOWN || msg==WM_SYSKEYDOWN || msg==WM_KEYUP || msg==WM_SYSKEYUP)) {
        if((msg==WM_KEYDOWN || msg==WM_SYSKEYDOWN) && !(lp & (1ll<<30))) overlayEnabled.store(!overlayEnabled.load());
        *result=0; return true;
    }
    if ((msg==WM_KEYDOWN || msg==WM_SYSKEYDOWN) && !(lp & (1ll<<30))) {

        if(wp==VK_F1) {
            auto exe=app::ExeDir()/L"FIFAStreetConfig.exe";
            ShellExecuteW(static_cast<HWND>(hwnd),L"open",exe.c_str(),nullptr,app::ExeDir().c_str(),SW_SHOWNORMAL);
            *result=0; return true;
        }
    }
    return KeyboardMessage(hwnd,msg,wp,lp,result);
}
void PerformanceUi(double fps) {
    if(!overlayEnabled.load()) return;
    ImGui::SetNextWindowPos(ImVec2(12,12),ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.7f);
    constexpr auto flags=ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_AlwaysAutoResize|ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoInputs|ImGuiWindowFlags_NoFocusOnAppearing;
    if(ImGui::Begin("FS1 performance",nullptr,flags)) {
        ImGui::Text("%.1f FPS  |  %.2f ms  |  %s",fps,fps>0?1000.0/fps:0.0,"60 FPS originais");
        ImGui::Text("D3D12  |  %s  |  F1: graficos  F10: FPS",app::Get().upscaler.c_str());
    }
    ImGui::End();
}
}