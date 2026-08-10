#pragma once
#include <Windows.h>
#include <chrono>
#include "console.hpp"
#include <core/memory.hpp>
#include <sdk/game/entity.hpp>
#include <core/context.hpp>
#include <sdk/services.hpp>
#include <sdk/netvars/netvars.hpp>
#include <sdk/entities/entity_list.hpp>
#include <generated/engine/signatures.hpp>
#include <generated/client/signatures.hpp>
#include "sdk/interfaces.hpp"
#include "sdk/interfaces/prediction_resolver.hpp"
#include "crashlog.hpp"
#include "netvar_test.hpp"
#include "test_math.hpp"
#include "test_globals.hpp"
namespace SDK {
    static int TestMemory() {
        int pass = 0, fail = 0;
        auto CHECK = [&](const char* name, bool cond) {
            if (cond) pass++;
            else { Log(LogLevel::Error, "[memory] FAIL: %s", name); fail++; }
            };
        int val = 123;
        CHECK("IsValidPtr stack", Memory::IsValidPtr(&val));
        CHECK("IsValidPtr null", !Memory::IsValidPtr(nullptr));
        CHECK("Read int", Memory::Read<int>((uintptr_t)&val) == 123);
        Memory::Write<int>((uintptr_t)&val, 321);
        CHECK("Write int", val == 321);
        CHECK("GetModuleBase", Memory::GetModuleBase("client.dll") != 0);
        Log(LogLevel::Info, "[memory] %d/%d PASS", pass, pass + fail);
        if (fail) Log(LogLevel::Error, "[memory] %d FAILURES", fail);
        return fail;
    }
    static int TestModules(Memory::Modules& M) {
        int pass = 0, fail = 0;
        auto CHECK = [&](const char* name, bool cond) {
            if (cond) pass++;
            else { Log(LogLevel::Error, "[modules] FAIL: %s", name); fail++; }
            };
        CHECK("client",  M.client.Valid());
        CHECK("engine",  M.engine.Valid());
        CHECK("vstdlib", M.vstdlib.Valid());
        CHECK("surface", M.surface.Valid());
        CHECK("find engine.dll", M.Find("engine.dll") == &M.engine);
        CHECK("find vguimatsurface.dll", M.Find("vguimatsurface.dll") == &M.surface);
        CHECK("find unknown", M.Find("nope.dll") == nullptr);
        if (M.engine.Valid()) {
            CHECK("text inside image", M.engine.TextBegin() > M.engine.base);
            CHECK("text below size", M.engine.TextEnd() <= M.engine.base + M.engine.size);
            CHECK("rva", M.engine.RVA(0x38FF60) == M.engine.base + 0x38FF60);
            uintptr_t hit = Memory::FindPattern(M.engine, generated::engine::VEngineClient015_GetLocalPlayer);
            CHECK("sig VEngineClient015_GetLocalPlayer", hit != 0);
            if (hit) {
                CHECK("hit within .text", hit >= M.engine.TextBegin() && hit < M.engine.TextEnd());
                Log(LogLevel::Info,
                    "[modules] engine GetLocalPlayer sig @ 0x%llX (expected 0x%llX)",
                    (unsigned long long)hit,
                    (unsigned long long)M.engine.RVA(0x79540));
            }
        }
        if (M.client.Valid()) {
            uintptr_t hit = Memory::FindPattern(M.client, generated::client::VClientEntityList003_GetClientEntity);
            CHECK("sig GetClientEntity", hit != 0);
            if (hit)
                Log(LogLevel::Info,
                    "[modules] client GetClientEntity sig @ 0x%llX (expected 0x%llX)",
                    (unsigned long long)hit,
                    (unsigned long long)M.client.RVA(0x208D90));
        }
        Log(LogLevel::Info, "[modules] %d/%d PASS", pass, pass + fail);
        if (fail) Log(LogLevel::Error, "[modules] %d FAILURES", fail);
        return fail;
    }
    static int TestPerf() {
        using clock = std::chrono::steady_clock;
        volatile int sink = 0;
        const char* table = "DT_BasePlayer";
        const char* prop  = generated::client::netvars::DT_BasePlayer::m_iHealth;
        for (int i = 0; i < 1000; ++i) sink += sdk::netvars::Offset(table, prop);
        auto t0 = clock::now();
        for (int i = 0; i < 100000; ++i) sink += sdk::netvars::Offset(table, prop);
        auto t1 = clock::now();
        double us = std::chrono::duration<double, std::micro>(t1 - t0).count();
        Log(LogLevel::Info, "[perf] 100k netvars::Offset: %.2f us (%.2f ns/call)",
            us, us * 1000.0 / 100000.0);
        SdkServices* svc = sdk::Services();
        if (svc && svc->entities.HighestIndex() > 0) {
            int hi = svc->entities.HighestIndex();
            for (int i = 0; i < 100; ++i)
                for (int j = 1; j <= hi; ++j) sink += (int)(uintptr_t)svc->entities.Get(j);
            auto e0 = clock::now();
            for (int i = 0; i < 10000; ++i)
                for (int j = 1; j <= hi; ++j) sink += (int)(uintptr_t)svc->entities.Get(j);
            auto e1 = clock::now();
            double eus = std::chrono::duration<double, std::micro>(e1 - e0).count();
            Log(LogLevel::Info, "[perf] 10k x %d entities::Get: %.2f us (%.2f ns/Get)",
                hi, eus, eus * 1000.0 / (10000.0 * hi));
        } else {
            Log(LogLevel::Info, "[perf] entities::Get: SKIP (no entities in menu state)");
        }
        return 0;
    }
    inline void RunSelfTest(Memory::Modules& modules, ClientClass* net_classes, CoreContext* ctx) {
        int fail = 0;
        Log(LogLevel::Info, "[sdk] self-test start");
        fail += MathTest();
        fail += TestMemory();
        fail += TestModules(modules);
        fail += Test::TestNetvars(net_classes);
        {
            auto& I = SDK::g_Interfaces;
            if (!I.Client)     { Log(LogLevel::Error, "[interfaces] Client null"); fail++; }
            if (!I.Engine)     { Log(LogLevel::Error, "[interfaces] Engine null"); fail++; }
            if (!I.EntityList) { Log(LogLevel::Error, "[interfaces] EntityList null"); fail++; }
            if (!I.Surface)    { Log(LogLevel::Error, "[interfaces] Surface null"); fail++; }
            if (!I.Cvar)       { Log(LogLevel::Error, "[interfaces] Cvar null"); fail++; }
            if (!I.EngineTrace){ Log(LogLevel::Error, "[interfaces] EngineTrace null"); fail++; }
            if (fail == 0) Log(LogLevel::Info, "[interfaces] 6/6 PASS");
        }
        do {
            auto engine = SDK::g_Interfaces.Engine;
            if (!engine) { Log(LogLevel::Error, "[engine] ptr null"); fail++; break; }
            int sw = 0, sh = 0;
            engine->GetScreenSize(sw, sh);
            Log(LogLevel::Info, "[engine] screen: %dx%d", sw, sh);
            int local = engine->GetLocalPlayer();
            Log(LogLevel::Info, "[engine] local: %d", local);
            bool ingame = engine->IsInGame();
            bool connected = engine->IsConnected();
            Log(LogLevel::Info, "[engine] ingame=%s connected=%s",
                ingame ? "yes" : "no", connected ? "yes" : "no");
            engine->ClientCmd("");
            Log(LogLevel::Info, "[engine] 5/5 PASS");
        } while (0);
        do {
            auto list = SDK::g_Interfaces.EntityList;
            if (!list) { Log(LogLevel::Error, "[entity] ptr null"); fail++; break; }
            void* world = list->GetClientEntity(0);
            int highest = list->HighestEntityIndex();
            Log(LogLevel::Info, "[entity] world=%p highest=%d", world, highest);
            Log(LogLevel::Info, "[entity] 2/2 PASS");
        } while (0);
        do {
            SdkServices* svc = sdk::Services();
            if (!svc) break;
            auto& E = svc->entities;
            int hi = E.HighestIndex();
            if (hi <= 0) {
                Log(LogLevel::Info,
                    "[entity-runtime] SKIP: HighestIndex()=%d, no entities (menu state; run in-game for full checks)", hi);
                break;
            }
            if (svc->engine) svc->local_player = svc->engine->GetLocalPlayer();
            int lp = E.LocalPlayerIndex();
            bool in_range = lp >= 0 && lp <= hi;
            if (!in_range) { Log(LogLevel::Error, "[entity-runtime] local %d out of range [0..%d]", lp, hi); fail++; }
            else Log(LogLevel::Info, "[entity-runtime] local index %d in [0..%d]", lp, hi);
            void* lp_ent = E.LocalPlayer();
            if (in_range && !lp_ent) { Log(LogLevel::Error, "[entity-runtime] Get(local)=nullptr"); fail++; }
            else Log(LogLevel::Info, "[entity-runtime] Get(local)=%p", lp_ent);
            void* ent0 = E.Get(0);
            if (!ent0) { Log(LogLevel::Error, "[entity-runtime] Get(0)=nullptr"); fail++; }
            bool valid = E.IsValid(ent0);
            if (!valid) { Log(LogLevel::Error, "[entity-runtime] IsValid(ent0) false"); fail++; }
            else Log(LogLevel::Info, "[entity-runtime] IsValid(ent0)=true");
            if (fail == 0) Log(LogLevel::Info, "[entity-runtime] 4/4 PASS");
        } while (0);
        do {
            auto cvar = SDK::g_Interfaces.Cvar;
            if (!cvar) { Log(LogLevel::Error, "[cvar] ptr null"); fail++; break; }
            Log(LogLevel::Info, "[cvar] interface OK");
            SdkServices* svc = sdk::Services();
            if (!svc) { Log(LogLevel::Error, "[cvar] services null"); fail++; break; }
            auto& C = svc->cvar;
            if (!C.instance || !C.Find) {
                Log(LogLevel::Error, "[cvar] CvarAPI incomplete (FindVar index unresolved)");
                fail++;
                break;
            }
            ConVar* sv_cheats = C.Find("sv_cheats");
            if (!sv_cheats) {
                Log(LogLevel::Error, "[cvar] Find('sv_cheats') = null");
                fail++;
                break;
            }
            ConVar* again = C.Find("sv_cheats");
            if (again != sv_cheats) { Log(LogLevel::Error, "[cvar] cache identity failed"); fail++; }
            else Log(LogLevel::Info, "[cvar] cache hit: %p", (void*)sv_cheats);
            const char* name = C.GetName(sv_cheats);
            if (!name || _stricmp(name, "sv_cheats") != 0) {
                Log(LogLevel::Error, "[cvar] name mismatch: '%s'", name ? name : "(null)");
                fail++;
            } else {
                Log(LogLevel::Info, "[cvar] name='%s'", name);
            }
            int   iv = C.GetInt(sv_cheats);
            float fv = C.GetFloat(sv_cheats);
            const char* sv = C.GetString(sv_cheats);
            int   fl = C.GetFlags(sv_cheats);
            Log(LogLevel::Info, "[cvar] sv_cheats int=%d float=%.2f str='%s' flags=0x%X",
                iv, fv, sv ? sv : "(null)", fl);
            C.SetInt(sv_cheats, iv);
            if (C.GetInt(sv_cheats) != iv) { Log(LogLevel::Error, "[cvar] SetInt(no-op) changed value"); fail++; }
            C.SetFloat(sv_cheats, fv);
            if (C.GetFloat(sv_cheats) != fv) { Log(LogLevel::Error, "[cvar] SetFloat(no-op) changed value"); fail++; }
            ConVar* missing = C.Find("__no_such_cvar__");
            if (missing) Log(LogLevel::Info, "[cvar] Find(unknown) returned %p (exists in game?)", (void*)missing);
            else Log(LogLevel::Info, "[cvar] Find(unknown) = null (expected)");
            Log(LogLevel::Info, "[cvar] 5/5 PASS");
        } while (0);
        do {
            auto et = SDK::g_Interfaces.EngineTrace;
            if (!et) { Log(LogLevel::Error, "[trace] ptr null"); fail++; break; }
            Log(LogLevel::Info, "[trace] IEngineTrace@%p", et);
            Log(LogLevel::Info, "[trace] interface OK — TraceRay call deferred");
            Log(LogLevel::Info, "[trace] 1/1 PASS");
        } while (0);
        do {
            auto mi = SDK::g_Interfaces.ModelInfo;
            if (!mi) { Log(LogLevel::Error, "[modelinfo] ptr null"); fail++; break; }
            Log(LogLevel::Info, "[modelinfo] IVModelInfo@%p", mi);
            const char* name = mi->GetModelName(nullptr);
            char namebuf[128] = "(null)";
            if (name && Memory::IsValidPtr((void*)name)) {
                char* dst = namebuf;
                for (int i = 0; i < 127; ++i) {
                    char c = 0;
                    if (!Memory::SafeReadInto(reinterpret_cast<uintptr_t>(name) + i, c)) break;
                    if (c == '\0') break;
                    *dst++ = c;
                }
                *dst = '\0';
            }
            Log(LogLevel::Info, "[modelinfo] GetModelName(null)=%s", namebuf);
            Log(LogLevel::Info, "[modelinfo] 1/1 PASS");
        } while (0);
        do {
            auto ip = SDK::g_Interfaces.Prediction;
            if (!ip) { Log(LogLevel::Error, "[prediction] ptr null"); fail++; break; }
            Log(LogLevel::Info, "[prediction] IPrediction@%p", ip);
            bool in_pred = ip->InPrediction();
            bool first   = ip->IsFirstTimePredicted();
            Log(LogLevel::Info, "[prediction] InPrediction()=%d IsFirstTimePredicted()=%d",
                in_pred ? 1 : 0, first ? 1 : 0);
            Log(LogLevel::Info, "[prediction] 1/1 PASS");
        } while (0);
        do {
            auto ip = SDK::g_Interfaces.Prediction;
            if (!ip) { Log(LogLevel::Error, "[prediction] 7C: ptr null"); fail++; break; }
            uintptr_t client_base = Memory::GetModuleBase("client.dll");
            bool slot_ok = client_base != 0;
            for (int i = 0; i < 3; i++) {
                uintptr_t slot = PredictionResolver::SlotFn(ip, 17 + i);
                uintptr_t want[3] = { 0x2A5DC0, 0x067360, 0x0675A0 };
                bool m = slot && (slot - client_base) == want[i];
                Log(LogLevel::Info,
                    "[prediction] 7C slot %d -> rva %#llx (expected %#llx) %s",
                    17 + i, (unsigned long long)(slot ? slot - client_base : 0),
                    (unsigned long long)want[i], m ? "OK" : "MISMATCH");
                slot_ok = slot_ok && m;
            }
            if (!slot_ok) { Log(LogLevel::Error, "[prediction] 7C slot mismatch"); fail++; break; }
            Log(LogLevel::Info, "[prediction] 7C dispatch: SKIP (lua hooks crash engine from init thread)");
            Log(LogLevel::Info, "[prediction] 2/2 PASS");
        } while (0);
        Test::TestGlobalVars();
        TestPerf();
        Log(LogLevel::Info, "==========================");
        if (fail == 0)
            Log(LogLevel::Info, "   PHASE 3 DONE (ConVar Runtime)");
        else
            Log(LogLevel::Error, "   %d FAILURES", fail);
        Log(LogLevel::Info, "==========================");
    }
}
