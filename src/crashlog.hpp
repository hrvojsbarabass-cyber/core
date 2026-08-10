#pragma once
#include <Windows.h>
#include <cstdio>
#include <vector>
#include <string>
enum class Stage : int {
    None,
    WaitModules,
    MH_Init,
    SDK_Init,
    Detours,
    Menu,
    D3D9,
    CreateMove,
    Shutdown
};
extern bool SuppressCrashLog;
void Init();
void Shutdown();
void SetStage(Stage s);
const char* StageStr(Stage s);
void SetHook(const char* name);
void SetFunc(const char* name);
#define DBG_TRACE() SetFunc(__FUNCTION__)
