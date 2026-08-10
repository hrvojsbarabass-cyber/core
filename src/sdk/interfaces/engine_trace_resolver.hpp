#pragma once
#include <core/interfaces.hpp>
#include <core/memory.hpp>
#include "../../console.hpp"
#define MASK_ALL   0xFFFFFFFF
#define MASK_SOLID 0x2000B
namespace TraceResolver {
    using TraceRayFn = void(__fastcall*)(void*, const Ray_t&, unsigned int, ITraceFilter*, trace_t*);
    inline int g_Index = -1;
    inline TraceRayFn g_TraceRay = nullptr;
    struct RayTest {
        Vector start;
        Vector end;
        const char* label;
    };
    static const RayTest kTests[] = {
        { Vector(0, 0, 0),     Vector(1, 1, 1),      "ray (0,0,0)->(1,1,1)" },
        { Vector(100,100,100), Vector(101,100,100),  "ray (100,100,100)->(101,100,100)" },
    };
    static bool TestSingleRay(void* iface, void* fn, const RayTest& test) {
        Ray_t ray(test.start, test.end);
        trace_t tr{};
        tr.fraction = -1.0f;
        CTraceFilterSimple filter;
        __try {
            reinterpret_cast<TraceRayFn>(fn)(iface, ray, MASK_ALL, &filter, &tr);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            Log(LogLevel::Info, "    CRASH (access violation)");
            return false;
        }
        if (tr.fraction < 0.0f || tr.fraction > 1.0f) {
            Log(LogLevel::Info, "    fraction=%.3f (unwritten/range)", tr.fraction);
            return false;
        }
        Vector expected = test.start + (test.end - test.start) * tr.fraction;
        float dist = (tr.endpos - expected).Length();
        if (dist > 5.0f) {
            Log(LogLevel::Info, "    fraction=%.3f endpos mismatch dist=%.1f", tr.fraction, dist);
            return false;
        }
        Log(LogLevel::Info, "    fraction=%.3f endpos OK", tr.fraction);
        return true;
    }
    static bool Resolve(void* iface) {
        g_Index = -1;
        g_TraceRay = nullptr;
        Log(LogLevel::Info, "[trace] resolver: scan vtable 0..9");
        __try { *(volatile int*)0 = 0; } __except (EXCEPTION_EXECUTE_HANDLER) {
            Log(LogLevel::Info, "[trace] SEH test OK");
        }
        uintptr_t engineBase = Memory::GetModuleBase("engine.dll");
        if (!engineBase) {
            Log(LogLevel::Error, "[trace] engine.dll not found");
            return false;
        }
        void** vtable = nullptr;
        __try {
            vtable = *reinterpret_cast<void***>(iface);
            if (!Memory::IsValidPtr(vtable)) return false;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return false;
        }
        Log(LogLevel::Info, "[trace] vtable ptr = %p", vtable);
        for (int i = 0; i < 10; i++) {
            void* fn = nullptr;
            __try {
                fn = vtable[i];
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                Log(LogLevel::Info, "  [%d] vtable read failed", i);
                continue;
            }
            uintptr_t rva = (uintptr_t)fn - engineBase;
            if (fn >= (void*)engineBase && rva < 0x600000) {
                Log(LogLevel::Info, "  [%d] RVA 0x%llX (%p)", i, (unsigned long long)rva, fn);
            } else {
                Log(LogLevel::Info, "  [%d] %p (RVA %llX, out of module range)", i, fn, (unsigned long long)rva);
            }
        }
        for (int i = 0; i < 10; i++) {
            void* fn = nullptr;
            __try {
                fn = vtable[i];
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                Log(LogLevel::Info, "  [%d] vtable read failed", i);
                continue;
            }
            if (!Memory::IsValidPtr(fn) || !Memory::IsExecutable(fn)) {
                continue;
            }
            if (engineBase && (uintptr_t)fn - engineBase >= 0x600000) {
                continue;
            }
            Log(LogLevel::Info, "  [%d] %p — testing...", i, fn);
            bool allPassed = true;
            for (auto& test : kTests) {
                if (!TestSingleRay(iface, fn, test)) {
                    allPassed = false;
                    break;
                }
            }
            if (allPassed) {
                g_Index = i;
                g_TraceRay = reinterpret_cast<TraceRayFn>(fn);
                Log(LogLevel::Info, "  [%d] CONFIRMED idx=%d", i, i);
                return true;
            }
        }
        Log(LogLevel::Error, "[trace] RESOLVE FAILED — no valid TraceRay found");
        return false;
    }
}
