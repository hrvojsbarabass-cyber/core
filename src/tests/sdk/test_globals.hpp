#pragma once
#include <core/math.hpp>
#include "sdk/interfaces.hpp"
#include "console.hpp"
namespace Test {
    inline int TestGlobalVars() {
        int pass = 0, fail = 0;
        auto CHECK = [&](const char* name, bool cond) {
            if (cond) pass++;
            else { fail++; Log(LogLevel::Error, "[globals] FAIL: %s", name); }
            };
        CGlobalVarsBase* gv = SDK::GlobalVars;
        if (!gv) {
            Log(LogLevel::Warn, "[globals] SKIP: not resolved yet (resolved on in-game transition)");
            return 0;
        }
        CHECK("pointer not null", gv != nullptr);
        CHECK("realtime > 0", gv->realtime > 0.f);
        CHECK("curtime >= 0", gv->curtime >= 0.f);
        CHECK("interval_per_tick > 0", gv->interval_per_tick > 0.f);
        CHECK("maxClients > 0", gv->maxClients > 0);
        CHECK("framecount >= 0", gv->framecount >= 0);
        CHECK("tickcount >= 0", gv->tickcount >= 0);
        CHECK("interval_per_tick sane", gv->interval_per_tick > 0.001f && gv->interval_per_tick < 0.5f);
        CHECK("network_protocol sane", gv->network_protocol >= 1 && gv->network_protocol <= 100);
        Log(LogLevel::Info, "[globals] %d/%d PASS", pass, pass + fail);
        return fail;
    }
}
