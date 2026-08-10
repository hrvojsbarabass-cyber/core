#pragma once
#include <cstdint>
#include <core/memory.hpp>
#include <core/interfaces.hpp>
#include <generated/vstdlib/convar.hpp>
#include "../../console.hpp"
struct ConVar {
    static constexpr int NAME_OFFSET_CANDIDATES[] = {
        (int)generated::vstdlib::ConVar_Name,
    };
    static const char* TryGetName(void* convar, int offset) {
        if (!convar) return nullptr;
        __try {
            auto name_ptr = *reinterpret_cast<const char**>(
                reinterpret_cast<uintptr_t>(convar) + offset
            );
            if (!name_ptr) return nullptr;
            if (!Memory::IsValidPtr(const_cast<char*>(name_ptr))) return nullptr;
            return name_ptr;
        } __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
    }
    static int GetFlags(void* convar) {
        if (!convar) return -1;
        __try {
            return *reinterpret_cast<const int*>(
                reinterpret_cast<uintptr_t>(convar) + generated::vstdlib::ConVar_Flags
            );
        } __except (EXCEPTION_EXECUTE_HANDLER) { return -1; }
    }
};
class ICvar {
public:
    void DumpVTable(int count = 60) {
        void** table = nullptr;
        __try {
            table = *reinterpret_cast<void***>(this);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            Log(LogLevel::Error, "[cvar] vtable read failed");
            return;
        }
        if (!Memory::IsValidPtr(table)) {
            Log(LogLevel::Error, "[cvar] vtable null");
            return;
        }
        Log(LogLevel::Info, "[cvar] vtable dump (%d entries scanned):", count);
        for (int i = 0; i < count; i++) {
            void* addr = nullptr;
            __try {
                addr = table[i];
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                break;
            }
            if (!Memory::IsValidPtr(addr)) continue;
            if (!Memory::IsExecutable(addr)) continue;
            bool in_vstdlib = Memory::IsInModule(addr, "vstdlib.dll");
            if (in_vstdlib) {
                Log(LogLevel::Info, "[cvar]   vtable[%d] = %p [vstdlib] *", i, addr);
            }
        }
    }
};
