#pragma once
#include <cstdint>
namespace fs1 {
extern bool showPerformance;
void PerformanceLoad(const void* table);
void PerformanceInit();
void PerformanceUi(double fps);
bool HostMessage(void* hwnd, uint32_t msg, uintptr_t wp, intptr_t lp, intptr_t* result);
}