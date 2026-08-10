#pragma once
#include <cstdint>
#include <core/memory.hpp>
#include <core/interfaces/prediction.hpp>
#include <generated/client/offsets.hpp>
#include "../../console.hpp"
namespace PredictionResolver {
    inline IPrediction* g_Interface = nullptr;
    inline bool g_validated = false;
    static uintptr_t SlotFn(void* obj, int slot) {
        if (!obj || !Memory::IsValidPtr(obj) || slot < 0) return 0;
        __try {
            void** vt = *reinterpret_cast<void***>(obj);
            if (!Memory::IsValidPtr(vt)) return 0;
            return reinterpret_cast<uintptr_t>(vt[slot]);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return 0;
        }
    }
    struct Method { int slot; uintptr_t rva; const char* name; };
    static constexpr Method kMethods[] = {
        { 14, 0x078530, "InPrediction" },
        { 15, 0x2A5070, "IsFirstTimePredicted" },
        { 17, 0x2A5DC0, "RunCommand" },
        { 18, 0x067360, "SetupMove" },
        { 19, 0x0675A0, "FinishMove" },
    };
    static bool Validate(void* iface) {
        if (!iface || !Memory::IsValidPtr(iface)) {
            Log(LogLevel::Error, "[prediction/resolver] interface NULL");
            return false;
        }
        uintptr_t client_base = Memory::GetModuleBase("client.dll");
        if (!client_base) {
            Log(LogLevel::Error, "[prediction/resolver] client.dll not loaded");
            return false;
        }
        __try {
            void** vt = *reinterpret_cast<void***>(iface);
            if (!Memory::IsValidPtr(vt)) {
                Log(LogLevel::Error, "[prediction/resolver] vtable null");
                return false;
            }
            if (reinterpret_cast<uintptr_t>(vt) !=
                client_base + generated::client::VClientPrediction001_vtable) {
                Log(LogLevel::Error,
                    "[prediction/resolver] vtable mismatch: %p != base+0x%X",
                    (void*)vt, (unsigned)generated::client::VClientPrediction001_vtable);
                return false;
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            Log(LogLevel::Error, "[prediction/resolver] vtable read fault");
            return false;
        }
        for (const Method& m : kMethods) {
            uintptr_t fn = SlotFn(iface, m.slot);
            if (!fn || fn != client_base + m.rva) {
                Log(LogLevel::Error,
                    "[prediction/resolver] slot %d (%s) rva mismatch: fn=%p expected base+0x%X",
                    m.slot, m.name, (void*)fn, (unsigned)m.rva);
                return false;
            }
        }
        Log(LogLevel::Info,
            "[prediction/resolver] vtable OK (rva %#llx), 5/5 method slots exact (14/15/17/18/19)",
            (unsigned long long)generated::client::VClientPrediction001_vtable);
        return true;
    }
    static bool Resolve(IPrediction* iface) {
        g_Interface = iface;
        g_validated = false;
        if (!iface) {
            Log(LogLevel::Error, "[prediction/resolver] null interface");
            return false;
        }
        g_validated = Validate(iface);
        return g_validated;
    }
    static bool Available() { return g_validated && g_Interface != nullptr; }
    static bool InPrediction() {
        return g_Interface ? g_Interface->InPrediction() : false;
    }
    static bool IsFirstTimePredicted() {
        return g_Interface ? g_Interface->IsFirstTimePredicted() : false;
    }
    static void RunCommand(CBaseEntity* player, CUserCmd* cmd, IMoveHelper* helper) {
        if (Available()) g_Interface->RunCommand(player, cmd, helper);
    }
    static void SetupMove(CBaseEntity* player, CUserCmd* cmd, IMoveHelper* helper, CMoveData* move) {
        if (Available()) g_Interface->SetupMove(player, cmd, helper, move);
    }
    static void FinishMove(CBaseEntity* player, CUserCmd* cmd, CMoveData* move) {
        if (Available()) g_Interface->FinishMove(player, cmd, move);
    }
};
