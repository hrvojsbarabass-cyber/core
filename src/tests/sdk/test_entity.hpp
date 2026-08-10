#pragma once
#include "sdk/interfaces.hpp"
#include "console.hpp"
namespace Test {
    inline int TestEntity() {
        int pass = 0, fail = 0;
        auto CHECK = [&](const char* name, bool cond) {
            if (cond) pass++;
            else { fail++; Log(LogLevel::Error, "[entity] FAIL: %s", name); }
            };
        auto list = SDK::g_Interfaces.EntityList;
        if (!list) { CHECK("EntityList ptr", false); return 1; }
        int highest = list->HighestEntityIndex();
        CHECK("HighestEntityIndex >= 0", highest >= 0);
        CHECK("HighestEntityIndex reasonable", highest < 16384);
        void* world = list->GetClientEntity(0);
        CHECK("GetClientEntity(0) not null", world != nullptr);
        void* invalid = list->GetClientEntityFromHandle(0xFFFFFFFF);
        CHECK("GetClientEntityFromHandle invalid null", invalid == nullptr);
        Log(LogLevel::Info, "[entity] %d/%d PASS", pass, pass + fail);
        return fail;
    }
}
