#include "interfaces.hpp"
#include "../console.hpp"
#include <sdk/services.hpp>
#ifdef CORE_DEBUG
#include "../tests/sdk/selftest.hpp"
#endif
#include "interfaces/icvar_resolver.hpp"
#include "interfaces/cvar_api.hpp"
#include "interfaces/prediction_resolver.hpp"
#include <sdk/game/netvars.hpp>
#include "netvars/client_class_resolver.hpp"
#include "globals_resolver.hpp"
#include "verify.hpp"
namespace SDK {
    Interfaces g_Interfaces;
    CGlobalVarsBase* GlobalVars = nullptr;
    bool g_InitDone = false;
    static CoreContext* ctx = nullptr;
    static SdkServices g_Services = {};
    static Memory::Modules g_Modules = {};
    static GlobalsResolver::RetryState g_globalsRetry;
    template<typename T>
    static T ResolveSlotFn(void* iface, int slot) {
        void* fn = Memory::GetVFunc(iface, slot);
        if (!fn || !Memory::IsExecutable(fn)) return nullptr;
        return reinterpret_cast<T>(fn);
    }
    void InvalidateRuntime() {
        Log(LogLevel::Info, "[sdk] InvalidateRuntime");
        GlobalVars = nullptr;
        g_Services.globals = nullptr;
    }
    static bool ResolveOnce(bool announce) {
        if (!ctx) return false;
        CGlobalVarsBase* gv = GlobalsResolver::Resolve(g_Modules, g_globalsRetry);
        if (gv) {
            if (announce) Log(LogLevel::Info, "[globals] resolved (in-game)");
            GlobalVars = gv;
            g_Services.globals = gv;
            ctx->status.ok[static_cast<int>(Capability::GlobalVars)] = true;
            g_globalsRetry = GlobalsResolver::RetryState{};
            return true;
        }
        GlobalVars = nullptr;
        g_Services.globals = nullptr;
        return false;
    }
    void ResolveRuntime() {
        Log(LogLevel::Info, "[sdk] ResolveRuntime");
        ResolveOnce(true);
    }
    bool RetryResolveRuntime() {
        return ResolveOnce(false);
    }
    void Initialize(CoreContext* ctx_) {
        if (g_InitDone) return;
        ctx = ctx_;
        g_Services.self = ctx_;
        ctx->sdk = &g_Services;
        g_Interfaces.Client     = (IBaseClientDLL*)FindInterfaceRetry("client.dll", "VClient");
        g_Interfaces.Engine     = (IVEngineClient*)FindInterfaceRetry("engine.dll", "VEngineClient");
        g_Interfaces.EntityList = (IClientEntityList*)FindInterfaceRetry("client.dll", "VClientEntityList");
        g_Interfaces.Surface    = (ISurface*)FindInterfaceRetry("vguimatsurface.dll", "VGUI_Surface");
        g_Interfaces.Cvar       = (ICvar*)FindInterfaceRetry("vstdlib.dll", "VEngineCvar007");
        g_Interfaces.EngineTrace = (IEngineTrace*)FindInterfaceRetry("engine.dll", "EngineTraceClient");
        g_Interfaces.ModelInfo   = (IVModelInfo*)FindInterfaceRetry("engine.dll", "VModelInfoClient");
        g_Interfaces.Prediction  = (IPrediction*)FindInterfaceRetry("client.dll", "VClientPrediction");
        g_Services.engine       = g_Interfaces.Engine;
        g_Services.client       = g_Interfaces.Client;
        g_Services.entity_list  = g_Interfaces.EntityList;
        g_Services.surface      = g_Interfaces.Surface;
        g_Services.engine_trace = g_Interfaces.EngineTrace;
        g_Services.model_info   = g_Interfaces.ModelInfo;
        g_Services.prediction   = g_Interfaces.Prediction;
        g_Services.entities.Init(g_Interfaces.EntityList, &g_Services.local_player);
        sdk::vt::GetClientEntity          = ResolveSlotFn<void* (*)(void*, int)>(g_Interfaces.EntityList, 3);
        sdk::vt::GetClientEntityFromHandle = ResolveSlotFn<void* (*)(void*, void*)>(g_Interfaces.EntityList, 2);
        sdk::vt::HighestEntityIndex       = ResolveSlotFn<int (*)(void*)>(g_Interfaces.EntityList, 6);
        sdk::vt::GetLocalPlayer           = ResolveSlotFn<int (*)(void*)>(g_Interfaces.Engine, 12);
        sdk::vt::IsInGame                 = ResolveSlotFn<bool (*)(void*)>(g_Interfaces.Engine, 26);
        sdk::vt::IsConnected              = ResolveSlotFn<bool (*)(void*)>(g_Interfaces.Engine, 27);
        CvarAPI cvar_api = GetCvarAPI();
        cvar_api.instance = g_Interfaces.Cvar;
        g_Services.cvar = cvar_api;
        Memory::InitModules(g_Modules);
        g_Services.IsInGame     = []() -> bool { return g_Interfaces.Engine && g_Interfaces.Engine->IsInGame(); };
        g_Services.IsConnected  = []() -> bool { return g_Interfaces.Engine && g_Interfaces.Engine->IsConnected(); };
        Log(LogLevel::Info,"interfaces initialized:");
        Log(LogLevel::Info,"  Client:     %p", g_Interfaces.Client);
        Log(LogLevel::Info,"  Engine:     %p", g_Interfaces.Engine);
        Log(LogLevel::Info,"  EntityList: %p", g_Interfaces.EntityList);
        Log(LogLevel::Info,"  Surface:    %p", g_Interfaces.Surface);
        Log(LogLevel::Info,"  Cvar:       %p", g_Interfaces.Cvar);
        Log(LogLevel::Info,"  EngineTrace:%p", g_Interfaces.EngineTrace);
        Log(LogLevel::Info,"  ModelInfo:  %p", g_Interfaces.ModelInfo);
        Log(LogLevel::Info,"  Prediction: %p", g_Interfaces.Prediction);
        Log(LogLevel::Info,"resolving IPrediction...");
        if (PredictionResolver::Resolve(g_Interfaces.Prediction)) {
            Log(LogLevel::Info, "  Prediction: interface validated");
        } else {
            Log(LogLevel::Warn, "  Prediction: validation failed — capability disabled");
        }
        Log(LogLevel::Info,"resolving ICvar::FindVar...");
        if (ICvarResolver::Resolve(g_Interfaces.Cvar)) {
            Log(LogLevel::Info,
                "  FindVar = vtable[%d] (ground truth, validated)",
                ICvarResolver::FindVarSlot());
        } else {
            Log(LogLevel::Error, "  FindVar slot validation failed — cvar reads disabled");
        }
        Log(LogLevel::Info, "resolving GetAllClasses...");
        ClientClass* classes = ClientClassResolver::Resolve(g_Interfaces.Client);
        if (classes) {
            NetvarManager* nv = GetNetvarManager();
            nv->Initialize(classes);
            g_Services.netvars = nv;
        } else {
            g_Services.netvars = nullptr;
        }
#ifdef CORE_DEBUG
        RunSelfTest(g_Modules, classes, ctx);
#endif
        Log(LogLevel::Info, "[sdk] verifying generated data...");
        VerifyGenerated(ctx, &g_Services, g_Modules);
        g_InitDone = true;
    }
}
