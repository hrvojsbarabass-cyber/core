#pragma once
#include "icvar.hpp"
#include <core/memory.hpp>
#include <generated/vstdlib/offsets.hpp>
#include "../../console.hpp"
#include <cstring>
namespace ICvarResolver {
    constexpr int kFindVarSlot = generated::vstdlib::VEngineCvar007_FindVar;
    inline ICvar* g_CvarInterface = nullptr;
    using FindVarFn = void*(__fastcall*)(void* self, const char* name);
    constexpr int FindVarSlot() { return kFindVarSlot; }
    static uintptr_t SlotFn(void* iface, int slot) {
        if (!iface || slot < 0) return 0;
        __try {
            void** table = *reinterpret_cast<void***>(iface);
            if (!Memory::IsValidPtr(table)) return 0;
            return reinterpret_cast<uintptr_t>(table[slot]);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return 0;
        }
    }
    static bool ValidateSlot(void* iface) {
        uintptr_t vstdlib_base = Memory::GetModuleBase("vstdlib.dll");
        if (!vstdlib_base) {
            Log(LogLevel::Error, "[cvar/resolver] vstdlib.dll not loaded");
            return false;
        }
        uintptr_t fn = SlotFn(iface, kFindVarSlot);
        if (!fn) {
            Log(LogLevel::Error, "[cvar/resolver] vtable[%d] null/unreadable", kFindVarSlot);
            return false;
        }
        if (!Memory::IsInModule(reinterpret_cast<void*>(fn), "vstdlib.dll")) {
            Log(LogLevel::Error, "[cvar/resolver] vtable[%d] not in vstdlib.dll: %p", kFindVarSlot, (void*)fn);
            return false;
        }
        uintptr_t expected = vstdlib_base + generated::vstdlib::VEngineCvar007_FindVarImpl;
        if (fn != expected) {
            Log(LogLevel::Error,
                "[cvar/resolver] vtable[%d] MISMATCH: got %p, expected %p (base+0x%X) — build drift, cvar reads disabled",
                kFindVarSlot, (void*)fn, (void*)expected,
                (unsigned)generated::vstdlib::VEngineCvar007_FindVarImpl);
            return false;
        }
        Log(LogLevel::Info,
            "[cvar/resolver] vtable[%d] = %p (ground truth match)",
            kFindVarSlot, (void*)fn);
        return true;
    }
    static bool Resolve(ICvar* cvar) {
        g_CvarInterface = cvar;
        if (!cvar) {
            Log(LogLevel::Error, "[cvar/resolver] null interface");
            return false;
        }
        return ValidateSlot(cvar);
    }
    static void* FindVar(const char* name) {
        if (!g_CvarInterface) return nullptr;
        auto fn = reinterpret_cast<FindVarFn>(SlotFn(g_CvarInterface, kFindVarSlot));
        if (!fn) return nullptr;
        __try {
            return fn(g_CvarInterface, name);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return nullptr;
        }
    }
    static const char* GetConVarName(void* convar) {
        if (!convar) return nullptr;
        for (int offset : ConVar::NAME_OFFSET_CANDIDATES) {
            const char* name = ConVar::TryGetName(convar, offset);
            if (name) return name;
        }
        return nullptr;
    }
};
