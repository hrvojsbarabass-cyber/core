#pragma once
#include "version.hpp"
#include "status.hpp"
#include <cstdint>
#include <excpt.h>
struct IDirect3DDevice9;
struct ImGuiContext;
struct SdkServices;
struct CoreContext {
    uint32_t version;
    SdkStatus status;
    SdkServices* sdk;
    struct {
        IDirect3DDevice9* device;
        ImGuiContext*     imgui;
    } render;
    struct {
        void (*OnPresent)();
        void (*OnCreateMoveEvent)(int sequence, float frametime, bool active);
        void (*OnFrame)(CoreContext*);
        void (*OnShutdown)();
    } plugin;
    struct {
        void (*Log)(const char* fmt, ...);
    } utils;
    void InvokePresent() {
        __try { if (plugin.OnPresent) plugin.OnPresent(); }
        __except (EXCEPTION_EXECUTE_HANDLER) { }
    }
    void InvokeCreateMoveEvent(int sequence, float frametime, bool active) {
        __try { if (plugin.OnCreateMoveEvent) plugin.OnCreateMoveEvent(sequence, frametime, active); }
        __except (EXCEPTION_EXECUTE_HANDLER) { }
    }
    void InvokeOnFrame() {
        __try { if (plugin.OnFrame) plugin.OnFrame(this); }
        __except (EXCEPTION_EXECUTE_HANDLER) { }
    }
    void InvokeShutdown() {
        __try { if (plugin.OnShutdown) plugin.OnShutdown(); }
        __except (EXCEPTION_EXECUTE_HANDLER) { }
    }
};
CoreContext* GetCoreContext();
void InitCoreContext();
