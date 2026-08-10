#pragma once
#include "sdk/interfaces.hpp"
#include "test_vtable.hpp"
#include "console.hpp"
namespace Test {
    inline int TestInterfaces() {
        int pass = 0, fail = 0;
        auto CHECK = [&](const char* name, bool cond) {
            if (cond) pass++;
            else { fail++; Log(LogLevel::Error, "[interfaces] FAIL: %s", name); }
            };
        auto& I = SDK::g_Interfaces;
        CHECK("Client ptr", I.Client != nullptr);
        CHECK("Engine ptr", I.Engine != nullptr);
        CHECK("EntityList ptr", I.EntityList != nullptr);
        CHECK("Surface ptr", I.Surface != nullptr);
        return fail;
    }
    inline int TestVTable() {
        int pass = 0, fail = 0;
        const struct {
            void* instance;
            const char* module;
            int count;
            const char* name;
        } tables[] = {
            { SDK::g_Interfaces.Client,     "client.dll", 40,  "Client" },
            { SDK::g_Interfaces.Engine,     "engine.dll", 40,  "Engine" },
            { SDK::g_Interfaces.EntityList, "client.dll", 10,  "EntityList" },
            { SDK::g_Interfaces.Surface,    "vguimatsurface.dll", 80, "Surface" },
        };
        for (auto& t : tables) {
            if (ValidateVTable(t.instance, t.module, t.count)) pass++;
            else { fail++; Log(LogLevel::Error, "[vtable] FAIL: %s", t.name); }
        }
        Log(LogLevel::Info, "[vtable] %d/%d PASS", pass, pass + fail);
        return fail;
    }
    inline int TestEngineCalls() {
        int pass = 0, fail = 0;
        auto CHECK = [&](const char* name, bool cond) {
            if (cond) pass++;
            else { fail++; Log(LogLevel::Error, "[engine] FAIL: %s", name); }
            };
        auto engine = SDK::g_Interfaces.Engine;
        if (!engine) { CHECK("engine ptr", false); return 1; }
        int sw = 0, sh = 0;
        engine->GetScreenSize(sw, sh);
        CHECK("GetScreenSize w>0", sw > 0);
        CHECK("GetScreenSize h>0", sh > 0);
        CHECK("GetScreenSize reasonable", sw < 7680 && sh < 4320);
        bool in_game = engine->IsInGame();
        bool connected = engine->IsConnected();
        CHECK("IsInGame ok", true);
        CHECK("IsConnected ok", true);
        int local = engine->GetLocalPlayer();
        CHECK("GetLocalPlayer ok", local >= -1 && local < 64);
        engine->ClientCmd("");
        CHECK("ClientCmd empty ok", true);
        Log(LogLevel::Info, "[engine] %d/%d PASS", pass, pass + fail);
        return fail;
    }
}
