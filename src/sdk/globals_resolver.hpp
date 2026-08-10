#pragma once
#include <core/memory.hpp>
#include <core/math.hpp>
#include <core/context.hpp>
#include <generated/client/offsets.hpp>
#include "../console.hpp"
namespace GlobalsResolver {
    static void DumpDiagnostics(CGlobalVarsBase* gv) {
        static bool logged = false;
        if (logged || !gv) return;
        logged = true;
        __try {
            Log(LogLevel::Error,
                "[globals] diag: realtime=%.3f framecount=%d absft=%.4f curtime=%.3f "
                "frametime=%.4f maxclients=%d tick=%d ipt=%.4f interp=%.4f simticks=%d "
                "proto=%d save=%p",
                gv->realtime, gv->framecount, gv->absoluteframetime, gv->curtime,
                gv->frametime, gv->maxClients, gv->tickcount, gv->interval_per_tick,
                gv->interpolation_amount, gv->simTicksThisFrame, gv->network_protocol,
                gv->pSaveData);
        } __except (EXCEPTION_EXECUTE_HANDLER) { }
    }
    static bool IsValid(CGlobalVarsBase* gv, bool detail) {
        auto FAIL = [&](const char* why) {
            if (detail) Log(LogLevel::Error, "[globals] check FAILED: %s", why);
            return false;
        };
        if (!Memory::IsValidPtr(gv)) return FAIL("gv not a valid pointer");
        __try {
            int    fc        = gv->framecount;
            double curtime   = gv->curtime;
            float  frametime = gv->frametime;
            int    maxcli    = gv->maxClients;
            int    tick      = gv->tickcount;
            float  ipt       = gv->interval_per_tick;
            int    proto     = gv->network_protocol;
            if (curtime < 0.0 || curtime > 1e7)
                return FAIL(curtime < 0.0 ? "curtime < 0" : "curtime > 1e7");
            if (frametime < 0.f || frametime > 10.f)
                return FAIL("frametime out of [0,10]");
            if (ipt <= 0.001f || ipt >= 0.5f)
                return FAIL("interval_per_tick out of (0.001, 0.5)");
            if (maxcli < 1 || maxcli > 256)
                return FAIL("maxClients out of [1,256]");
            if (fc < 0 || fc > 100000000 || tick < 0 || tick > 100000000)
                return FAIL("framecount/tickcount out of range");
            if (proto < 1 || proto > 100)
                return FAIL("network_protocol out of [1,100]");
            return true;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return FAIL("SEH fault while reading fields");
        }
    }
    struct RetryState {
        int  attempts    = 0;
        bool detailDone  = false;
        void OnFailure() {
            attempts++;
        }
    };
    static CGlobalVarsBase* Resolve(const Memory::Modules& modules, RetryState& retry) {
        if (!modules.client.Valid()) return nullptr;
        uintptr_t slot = modules.client.RVA(generated::client::Client_gpGlobals);
        if (!Memory::IsValidPtr(slot)) return nullptr;
        CGlobalVarsBase* gv = nullptr;
        __try {
            gv = Memory::Read<CGlobalVarsBase*>(slot);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            gv = nullptr;
        }
        if (!gv) {
            Log(LogLevel::Warn, "[globals] gpGlobals slot empty (0x%llX) -- not in game yet?",
                         (unsigned long long)slot);
            return nullptr;
        }
        bool firstFailure = !retry.detailDone;
        if (!IsValid(gv, firstFailure)) {
            retry.detailDone = true;
            retry.OnFailure();
            if (firstFailure) {
                Log(LogLevel::Error, "[globals] validation FAILED: gv=%p (slot 0x%llX)",
                             (void*)gv, (unsigned long long)slot);
                DumpDiagnostics(gv);
            }
            return nullptr;
        }
        Log(LogLevel::Info,
                     "[globals] resolved: gv=%p curtime=%.2f tick=%d maxclients=%d ipt=%.4f proto=%d",
                     (void*)gv, gv->curtime, gv->tickcount, gv->maxClients,
                     gv->interval_per_tick, gv->network_protocol);
        return gv;
    }
}
