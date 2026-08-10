#pragma once
#include "sdk/memory/memory.hpp"
#include "console.hpp"
namespace Test {
    inline int TestMemory() {
        int pass = 0, fail = 0;
        auto CHECK = [&](const char* name, bool cond) {
            if (cond) pass++;
            else { fail++; Log(LogLevel::Error, "[memory] FAIL: %s", name); }
            };
        CHECK("ValidPtr null", !Memory::IsValidPtr(nullptr));
        CHECK("ValidPtr stack", Memory::IsValidPtr(&pass));
        int val = 123;
        CHECK("Read int", Memory::Read<int>((uintptr_t)&val) == 123);
        Memory::Write<int>((uintptr_t)&val, 321);
        CHECK("Write int", val == 321);
        uintptr_t base = Memory::GetModuleBase("client.dll");
        CHECK("GetModuleBase client", base != 0);
        CHECK("IsInModule client", Memory::IsInModule(reinterpret_cast<void*>(base), "client.dll"));
        CHECK("IsInModule not client", !Memory::IsInModule(reinterpret_cast<void*>(&pass), "client.dll"));
        Log(LogLevel::Info, "[memory] %d/%d PASS", pass, pass + fail);
        return fail;
    }
}
