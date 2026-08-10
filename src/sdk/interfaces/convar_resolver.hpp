#pragma once
#include <cstdint>
#include <cstring>
#include <core/memory.hpp>
#include <generated/vstdlib/convar.hpp>
#include "../../console.hpp"
namespace ConVarResolver {
    using GetIntFn          = int(__fastcall*)(void* self);
    using GetFloatFn        = float(__fastcall*)(void* self);
    using SetValueStringFn  = void(__fastcall*)(void* self, const char* value);
    using SetValueIntFn     = void(__fastcall*)(void* self, int value);
    using SetValueFloatFn   = void(__fastcall*)(void* self, float value);
    inline bool g_validated = false;
    static const char* GetName(void* convar);
    static int GetFlags(void* convar);
    static void* Primary(void* convar) {
        if (!convar) return nullptr;
        __try {
            void* parent = *reinterpret_cast<void**>(
                reinterpret_cast<uintptr_t>(convar) + generated::vstdlib::ConVar_Parent);
            if (parent) return parent;
        } __except (EXCEPTION_EXECUTE_HANDLER) {}
        return convar;
    }
    static bool Validate(void* convar, const char* expected_name) {
        if (g_validated) return true;
        if (!convar) return false;
        __try {
            void** vt = *reinterpret_cast<void***>(convar);
            if (!Memory::IsValidPtr(vt)) {
                Log(LogLevel::Error, "[cvar/resolver] invalid vtable pointer");
                return false;
            }
            const char* name = GetName(convar);
            if (!name || !expected_name || _stricmp(name, expected_name) != 0) {
                Log(LogLevel::Error,
                    "[cvar/resolver] name mismatch at +0x%X: '%s' vs '%s'",
                    (unsigned)generated::vstdlib::ConVar_Name,
                    name ? name : "(null)", expected_name ? expected_name : "(null)");
                return false;
            }
            int flags = GetFlags(convar);
            if (flags < 0 || flags > 0x1000000) {
                Log(LogLevel::Error,
                    "[cvar/resolver] implausible flags at +0x%X: 0x%X",
                    (unsigned)generated::vstdlib::ConVar_Flags, flags);
                return false;
            }
            const char* where = "[other]";
            if (Memory::IsInModule(vt, "vstdlib.dll")) where = "[vstdlib]";
            else if (Memory::IsInModule(vt, "engine.dll")) where = "[engine]";
            Log(LogLevel::Info,
                "[cvar/resolver] vtable %p %s: name '%s' flags=0x%X",
                (void*)vt, where, name, flags);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return false;
        }
        g_validated = true;
        return true;
    }
    static int GetInt(void* convar) {
        if (!convar) return 0;
        auto fn = reinterpret_cast<GetIntFn>(
            Memory::GetVFunc(convar, generated::vstdlib::ConVar_GetInt));
        if (!fn) return 0;
        __try { return fn(convar); } __except (EXCEPTION_EXECUTE_HANDLER) { return 0; }
    }
    static float GetFloat(void* convar) {
        if (!convar) return 0.f;
        auto fn = reinterpret_cast<GetFloatFn>(
            Memory::GetVFunc(convar, generated::vstdlib::ConVar_GetFloat));
        if (!fn) return 0.f;
        __try { return fn(convar); } __except (EXCEPTION_EXECUTE_HANDLER) { return 0.f; }
    }
    static const char* GetString(void* convar) {
        void* p = Primary(convar);
        if (!p) return nullptr;
        const char* s = nullptr;
        __try {
            s = *reinterpret_cast<const char**>(
                reinterpret_cast<uintptr_t>(p) + generated::vstdlib::ConVar_StringValue);
        } __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
        if (!s || !Memory::IsValidPtr(const_cast<char*>(s))) return nullptr;
        return s;
    }
    static const char* GetName(void* convar) {
        void* p = Primary(convar);
        if (!p) return nullptr;
        const char* n = nullptr;
        __try {
            n = *reinterpret_cast<const char**>(
                reinterpret_cast<uintptr_t>(p) + generated::vstdlib::ConVar_Name);
        } __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
        if (!n || !Memory::IsValidPtr(const_cast<char*>(n))) return nullptr;
        return n;
    }
    static const char* GetHelpText(void* convar) {
        void* p = Primary(convar);
        if (!p) return nullptr;
        const char* h = nullptr;
        __try {
            h = *reinterpret_cast<const char**>(
                reinterpret_cast<uintptr_t>(p) + generated::vstdlib::ConVar_HelpText);
        } __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
        if (!h || !Memory::IsValidPtr(const_cast<char*>(h))) return nullptr;
        return h;
    }
    static int GetFlags(void* convar) {
        void* p = Primary(convar);
        if (!p) return 0;
        int flags = 0;
        __try {
            flags = *reinterpret_cast<const int*>(
                reinterpret_cast<uintptr_t>(p) + generated::vstdlib::ConVar_Flags);
        } __except (EXCEPTION_EXECUTE_HANDLER) { return 0; }
        return flags;
    }
    static bool IsFlagSet(void* convar, int flag) {
        return (GetFlags(convar) & flag) != 0;
    }
    static void SetValue(void* convar, int value) {
        if (!convar) return;
        auto fn = reinterpret_cast<SetValueIntFn>(
            Memory::GetVFunc(convar, generated::vstdlib::ConVar_SetValueInt));
        if (!fn) return;
        __try { fn(convar, value); } __except (EXCEPTION_EXECUTE_HANDLER) {}
    }
    static void SetValue(void* convar, float value) {
        if (!convar) return;
        auto fn = reinterpret_cast<SetValueFloatFn>(
            Memory::GetVFunc(convar, generated::vstdlib::ConVar_SetValueFloat));
        if (!fn) return;
        __try { fn(convar, value); } __except (EXCEPTION_EXECUTE_HANDLER) {}
    }
    static void SetValue(void* convar, const char* value) {
        if (!convar || !value) return;
        auto fn = reinterpret_cast<SetValueStringFn>(
            Memory::GetVFunc(convar, generated::vstdlib::ConVar_SetValueString));
        if (!fn) return;
        __try { fn(convar, value); } __except (EXCEPTION_EXECUTE_HANDLER) {}
    }
}
