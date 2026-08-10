#pragma once
#include <core/context.hpp>
#include <core/interfaces/netvars.hpp>
#include "console.hpp"
namespace Test {
    inline void RunHealthReport(CoreContext* ctx) {
        if (!ctx) return;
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
        checkptr(ctx->sdk.engine,      "VEngineClient");
        checkptr(ctx->sdk.client,      "VClient");
        checkptr(ctx->sdk.entity_list, "EntityList");
        checkptr(ctx->sdk.surface,     "Surface");
        checkptr(ctx->sdk.cvar.instance, "Cvar");
        checkptr(ctx->sdk.model_info,  "ModelInfo");
        checkptr(ctx->sdk.engine_trace, "EngineTrace");
        section("Runtime");
        if (ctx->runtime.IsConnected) { ctx->runtime.IsConnected(); ok("IsConnected"); }
        else bad("IsConnected");
        if (ctx->runtime.IsInGame) { ctx->runtime.IsInGame(); ok("IsInGame"); }
        else bad("IsInGame");
        if (ctx->runtime.globals) ok("Globals");
        else skip("Globals (deferred)");
        section("Netvars");
        if (ctx->sdk.netvars) {
            ok("ClientClasses");
            ok("RecvTables");
            int probe = ctx->sdk.netvars->GetOffset("DT_BaseEntity", "m_vecOrigin");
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
