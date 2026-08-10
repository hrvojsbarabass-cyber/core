#pragma once
#include "version.hpp"
#include "interfaces/cvar.hpp"
#include "interfaces/entity.hpp"
#include "interfaces/status.hpp"
#include "memory.hpp"
#include <cstdint>
struct CUserCmd;
struct ConVar;
class ICvar;
class IVEngineClient;
class IBaseClientDLL;
class IClientEntityList;
class ISurface;
class IEngineTrace;
class IVModelInfo;
class IPrediction;
class NetvarManager;
struct CGlobalVarsBase;
struct IDirect3DDevice9;
struct ImGuiContext;
struct CoreContext;
struct SdkServices {
    CoreContext*      self;
    IVEngineClient*    engine;
    IBaseClientDLL*    client;
    IClientEntityList* entity_list;
    ISurface*          surface;
    CvarAPI            cvar;
    IEngineTrace*      engine_trace;
    IVModelInfo*       model_info;
    IPrediction*       prediction;
    NetvarManager*     netvars;
    EntityRuntime      entities;
    bool             HasCapability(Capability c) const;
    CGlobalVarsBase* Globals() const;
    void*            LocalPlayer() const;
    void*            EntityAt(int index) const;
    int              EntityCount() const;
};
struct CoreContext {
    uint32_t version;
    SdkServices sdk;
    struct {
        CGlobalVarsBase* globals;
        int              local_player;
        bool (*IsInGame)();
        bool (*IsConnected)();
    } runtime;
    SdkStatus status;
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
        Memory::Modules modules;
        uintptr_t (*FindPattern)(const Memory::Module& module, const generated::Signature& signature);
    } memory;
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
inline bool SdkServices::HasCapability(Capability c) const {
    return self && self->status.Has(c);
}
inline CGlobalVarsBase* SdkServices::Globals() const {
    return HasCapability(Capability::GlobalVars) ? self->runtime.globals : nullptr;
}
inline void* SdkServices::LocalPlayer() const {
    return HasCapability(Capability::Entities) ? self->sdk.entities.LocalPlayer() : nullptr;
}
inline void* SdkServices::EntityAt(int index) const {
    return HasCapability(Capability::Entities) ? self->sdk.entities.Get(index) : nullptr;
}
inline int SdkServices::EntityCount() const {
    return HasCapability(Capability::Entities) ? self->sdk.entities.HighestIndex() : 0;
}
CoreContext* GetCoreContext();
void InitCoreContext();
