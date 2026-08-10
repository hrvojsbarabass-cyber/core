#pragma once
#include <core/context.hpp>
#include <sdk/services.hpp>
#include <sdk/game/netvars.hpp>
#include "console.hpp"
namespace Test {
    inline void RunHealthReport(CoreContext* ctx) {
        if (!ctx) return;
        SdkServices* svc = sdk::Services();
        auto section = [](const char* name) { Log(LogLevel::Info, "%s:", name); };
        auto ok      = [](const char* label) { Log(LogLevel::Info, " [OK] %s", label); };
        auto bad     = [](const char* label) { Log(LogLevel::Error, " [!!] %s", label); };
        auto skip    = [](const char* label) { Log(LogLevel::Warn, " [--] %s", label); };
        auto checkptr = [&](const void* p, const char* label) {
            if (p) ok(label);
            else bad(label);
        };
        Log(LogLevel::Info, "========== CORE SDK STATUS ==========");
        section("Interfaces");
        if (svc) {
            checkptr(svc->engine,      "VEngineClient");
            checkptr(svc->client,      "VClient");
            checkptr(svc->entity_list, "EntityList");
            checkptr(svc->surface,     "Surface");
            checkptr(svc->cvar.instance, "Cvar");
            checkptr(svc->model_info,  "ModelInfo");
            checkptr(svc->engine_trace, "EngineTrace");
        }
        section("Runtime");
        if (svc && svc->IsConnected) { svc->IsConnected(); ok("IsConnected"); }
        else bad("IsConnected");
        if (svc && svc->IsInGame) { svc->IsInGame(); ok("IsInGame"); }
        else bad("IsInGame");
        if (svc && svc->globals) ok("Globals");
        else skip("Globals (deferred)");
        section("Netvars");
        if (svc && svc->netvars) {
            ok("ClientClasses");
            ok("RecvTables");
            int probe = svc->netvars->GetOffset("DT_BaseEntity", "m_vecOrigin");
            if (probe >= 0) ok("Offset resolver");
            else bad("Offset resolver");
        } else {
            bad("ClientClasses");
            bad("RecvTables");
            bad("Offset resolver");
        }
        section("Renderer");
        checkptr(ctx->render.device, "D3D9");
        checkptr(ctx->render.imgui,  "ImGui");
        section("User code");
        if (ctx->plugin.OnPresent || ctx->plugin.OnFrame || ctx->plugin.OnCreateMoveEvent ||
            ctx->plugin.OnShutdown)
            ok("user code linked (unified build)");
        else
            skip("user code callbacks not wired");
        Log(LogLevel::Info, "=====================================");
    }
}
