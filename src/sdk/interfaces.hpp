#pragma once
#include <sdk/game/entity.hpp>
#include <sdk/game/engine.hpp>
#include <sdk/game/surface.hpp>
#include <sdk/game/trace.hpp>
#include <sdk/game/prediction.hpp>
#include <sdk/game/cvar.hpp>
#include <core/math.hpp>
#include <core/context.hpp>
#include "interfaces/icvar.hpp"
#include <Windows.h>
#include <cstdio>
typedef void* (__fastcall* CreateInterfaceFn)(const char*, int*);
namespace SDK {
    inline void* FindInterfaceRetry(const char* module_name, const char* base_name, int max = 100) {
        auto fn = (CreateInterfaceFn)GetProcAddress(GetModuleHandleA(module_name), "CreateInterface");
        if (!fn) return nullptr;
        void* exact_result = nullptr;
        __try { exact_result = fn(base_name, nullptr); }
        __except (EXCEPTION_EXECUTE_HANDLER) { exact_result = nullptr; }
        if (exact_result) return exact_result;
        for (int i = 0; i < max; i++) {
            char buf[256];
            sprintf_s(buf, "%s%03d", base_name, i);
            void* result = nullptr;
            __try { result = fn(buf, nullptr); }
            __except (EXCEPTION_EXECUTE_HANDLER) { result = nullptr; }
            if (result) return result;
            sprintf_s(buf, "%s0%d", base_name, i);
            result = nullptr;
            __try { result = fn(buf, nullptr); }
            __except (EXCEPTION_EXECUTE_HANDLER) { result = nullptr; }
            if (result) return result;
        }
        return nullptr;
    }
    inline void* GetVFunc(void* base, int index) {
        return Memory::GetVFunc(base, index);
    }
    void Initialize(CoreContext* ctx);
    void InvalidateRuntime();
    void ResolveRuntime();
    bool RetryResolveRuntime();
    struct Interfaces {
        IBaseClientDLL*      Client     = nullptr;
        IVEngineClient*      Engine     = nullptr;
        IClientEntityList*   EntityList = nullptr;
        ISurface*            Surface    = nullptr;
        ICvar*               Cvar       = nullptr;
        IEngineTrace*        EngineTrace = nullptr;
        IVModelInfo*         ModelInfo   = nullptr;
        IPrediction*         Prediction  = nullptr;
    };
    extern Interfaces g_Interfaces;
    extern CGlobalVarsBase* GlobalVars;
}
