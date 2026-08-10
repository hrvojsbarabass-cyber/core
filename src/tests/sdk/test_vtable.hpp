#pragma once
#include <cstdio>
#include <Windows.h>
#include "sdk/memory/memory.hpp"
#include "console.hpp"
static inline bool ValidateVTable(void* instance, const char* module_name, const int expected_count) {
    if (!Memory::IsValidPtr(instance)) {
        Log(LogLevel::Error, "[vtable] %s: instance null", module_name);
        return false;
    }
    void** vtable = nullptr;
    __try {
        vtable = *reinterpret_cast<void***>(instance);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Log(LogLevel::Error, "[vtable] %s: vtable read AV", module_name);
        return false;
    }
    if (!Memory::IsValidPtr(vtable)) {
        Log(LogLevel::Error, "[vtable] %s: vtable null", module_name);
        return false;
    }
    int safe_count = min(expected_count, 10);
    int valid = 0;
    for (int i = 0; i < safe_count; i++) {
        void* func = nullptr;
        __try {
            func = vtable[i];
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            Log(LogLevel::Warn, "[vtable] %s: [%d] AV on read", module_name, i);
            continue;
        }
        if (Memory::IsValidPtr(func)) valid++;
    }
    Log(LogLevel::Info, "[vtable] %s: %d/%d valid", module_name, valid, safe_count);
    return valid > 0;
}
