#include "interfaces.hpp"
#include "../console.hpp"
#ifdef CORE_DEBUG
#include "../tests/sdk/selftest.hpp"
#endif
#include "interfaces/icvar_resolver.hpp"
#include "interfaces/cvar_api.hpp"
#include "interfaces/prediction_resolver.hpp"
#include <core/interfaces/netvars.hpp>
#include "netvars/client_class_resolver.hpp"
#include "globals_resolver.hpp"
#include "verify.hpp"
namespace SDK {
    Interfaces g_Interfaces;
    CGlobalVarsBase* GlobalVars = nullptr;
    bool g_InitDone = false;
    static CoreContext* ctx = nullptr;
    static GlobalsResolver::RetryState g_globalsRetry;
    void InvalidateRuntime() {
        Log(LogLevel::Info, "[sdk] InvalidateRuntime");
        GlobalVars = nullptr;
        if (ctx) ctx->runtime.globals = nullptr;
    }
    static bool ResolveOnce(bool announce) {
        if (!ctx) return false;
        CGlobalVarsBase* gv = GlobalsResolver::Resolve(ctx->memory.modules, g_globalsRetry);
        if (gv) {
            if (announce) Log(LogLevel::Info, "[globals] resolved (in-game)");
            GlobalVars = gv;
            ctx->runtime.globals = gv;
            ctx->status.ok[static_cast<int>(Capability::GlobalVars)] = true;
            g_globalsRetry = GlobalsResolver::RetryState{};
            return true;
        }
        GlobalVars = nullptr;
        ctx->runtime.globals = nullptr;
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
        g_Interfaces.Client     = (IBaseClientDLL*)FindInterfaceRetry("client.dll", "VClient");
        g_Interfaces.Engine     = (IVEngineClient*)FindInterfaceRetry("engine.dll", "VEngineClient");
        g_Interfaces.EntityList = (IClientEntityList*)FindInterfaceRetry("client.dll", "VClientEntityList");
        g_Interfaces.Surface    = (ISurface*)FindInterfaceRetry("vguimatsurface.dll", "VGUI_Surface");
        g_Interfaces.Cvar       = (ICvar*)FindInterfaceRetry("vstdlib.dll", "VEngineCvar007");
        g_Interfaces.EngineTrace = (IEngineTrace*)FindInterfaceRetry("engine.dll", "EngineTraceClient");
        g_Interfaces.ModelInfo   = (IVModelInfo*)FindInterfaceRetry("engine.dll", "VModelInfoClient");
        g_Interfaces.Prediction  = (IPrediction*)FindInterfaceRetry("client.dll", "VClientPrediction");
        ctx->sdk.engine       = g_Interfaces.Engine;
        ctx->sdk.client       = g_Interfaces.Client;
        ctx->sdk.entity_list  = g_Interfaces.EntityList;
        ctx->sdk.surface      = g_Interfaces.Surface;
        ctx->sdk.engine_trace = g_Interfaces.EngineTrace;
        ctx->sdk.model_info   = g_Interfaces.ModelInfo;
        ctx->sdk.prediction   = g_Interfaces.Prediction;
        ctx->sdk.entities.Init(g_Interfaces.EntityList, &ctx->runtime.local_player);
        CvarAPI cvar_api = GetCvarAPI();
        cvar_api.instance = g_Interfaces.Cvar;
        ctx->sdk.cvar = cvar_api;
        Memory::InitModules(ctx->memory.modules);
        ctx->memory.FindPattern = static_cast<uintptr_t(*)(const Memory::Module&, const generated::Signature&)>(&Memory::FindPattern);
        ctx->runtime.IsInGame     = []() -> bool { return g_Interfaces.Engine && g_Interfaces.Engine->IsInGame(); };
        ctx->runtime.IsConnected  = []() -> bool { return g_Interfaces.Engine && g_Interfaces.Engine->IsConnected(); };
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
            ctx->sdk.netvars = nv;
        } else {
            ctx->sdk.netvars = nullptr;
        }
#ifdef CORE_DEBUG
        RunSelfTest(ctx->memory.modules, classes, ctx);
#endif
        Log(LogLevel::Info, "[sdk] verifying generated data...");
        VerifyGenerated(ctx);
        g_InitDone = true;
    }
}
