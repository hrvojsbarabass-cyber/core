#pragma once
#include <unordered_set>
#include <cstring>
#include <core/interfaces/netvars.hpp>
#include <core/interfaces/entity.hpp>
#include <core/memory.hpp>
#include "console.hpp"
namespace Test {
    static RecvTable* ReadRecvTable(ClientClass* cc) {
        __try { return cc->recv_table; } __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
    }
    static ClientClass* ReadNext(ClientClass* cc) {
        __try { return cc->next; } __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
    }
    static bool IsPrintStr(const char* s) {
        if (!s || !Memory::IsValidPtr(const_cast<char*>(s))) return false;
        __try {
            for (int i = 0; i < 128; i++) {
                unsigned char c = (unsigned char)s[i];
                if (c == 0) return true;
                if (c < 0x20 || c >= 0x7F) return false;
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return false;
        }
        return false;
    }
    static void DumpNetvarDiagnostics(ClientClass* head) {
        __try {
            int n = 0, nonCte = 0;
            const char* sample[20] = {};
            const char* cn = nullptr;
            ClientClass* cur = head;
            while (cur && n < 4096) {
                if (!Memory::IsValidPtr(reinterpret_cast<uintptr_t>(cur))) break;
                __try { cn = cur->net_table_name; } __except (EXCEPTION_EXECUTE_HANDLER) { cn = nullptr; }
                if (n < 20 && cn) sample[n] = cn;
                if (cn && strncmp(cn, "CTE", 3) != 0) {
                    nonCte++;
                    if (nonCte <= 30)
                        Log(LogLevel::Info, "[netvars]   non-CTE[%d] class %s", nonCte, cn);
                }
                cur = ReadNext(cur);
                n++;
            }
            Log(LogLevel::Info, "[netvars]   first classes: %s, %s, %s, %s, %s, %s, %s, %s, %s, %s",
                         sample[0], sample[1], sample[2], sample[3], sample[4],
                         sample[5], sample[6], sample[7], sample[8], sample[9]);
            Log(LogLevel::Info, "[netvars]   total nodes=%d non-CTE=%d", n, nonCte);
            RecvTable* rt = ReadRecvTable(head);
            if (rt && Memory::IsValidPtr(reinterpret_cast<uintptr_t>(rt))) {
                const void* props = nullptr;
                int count = 0;
                __try {
                    props = rt->props;
                    count = rt->prop_count;
                } __except (EXCEPTION_EXECUTE_HANDLER) {
                }
                Log(LogLevel::Info, "[netvars]   head props=%p count=%d", props, count);
                if (props && count > 0 && Memory::IsValidPtr(reinterpret_cast<uintptr_t>(props))) {
                    auto* b = reinterpret_cast<const unsigned char*>(props);
                    for (int q = 0; q < 40; q++) {
                        uint64_t v = 0;
                        __try {
                            v = *reinterpret_cast<const uint64_t*>(b + q * 8);
                        } __except (EXCEPTION_EXECUTE_HANDLER) {
                            break;
                        }
                        Log(LogLevel::Info, "[netvars]     prop+0x%02X = 0x%016llX", q * 8,
                                     (unsigned long long)v);
                        if (IsPrintStr(reinterpret_cast<const char*>(v)))
                            Log(LogLevel::Info, "[netvars]         -> str: %s",
                                         reinterpret_cast<const char*>(v));
                    }
                }
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            Log(LogLevel::Error, "[netvars]   diagnostics faulted");
        }
    }
    inline int TestNetvars(ClientClass* head) {
        int pass = 0, fail = 0;
        auto CHECK = [&](const char* name, bool cond) {
            if (cond) pass++;
            else { fail++; Log(LogLevel::Error, "[netvars] FAIL: %s", name); }
        };
        Log(LogLevel::Info, "[netvars] ClientClass list:");
        if (!head) {
            Log(LogLevel::Error, "[netvars]   FAIL (null)");
            return 1;
        }
        Log(LogLevel::Info, "[netvars]   PASS (head=%p)", head);
        int classes = 0, tables = 0;
        std::unordered_set<const RecvTable*> seen;
        ClientClass* cur = head;
        while (cur && classes < 4096) {
            if (!Memory::IsValidPtr(reinterpret_cast<uintptr_t>(cur))) break;
            RecvTable* rt = ReadRecvTable(cur);
            if (rt && Memory::IsValidPtr(reinterpret_cast<uintptr_t>(rt)) && seen.insert(rt).second)
                tables++;
            classes++;
            cur = ReadNext(cur);
        }
        DumpNetvarDiagnostics(head);
        CHECK("ClientClass list non-empty", classes > 0);
        CHECK("RecvTable count sane", tables > 5);
        Log(LogLevel::Info, "[netvars]   %d classes, %d recv tables", classes, tables);
        NetvarManager* nv = GetNetvarManager();
        CHECK("NetvarManager available", nv != nullptr);
        int origin = nv ? nv->GetOffset("DT_BaseEntity", "m_vecOrigin") : -1;
        int health = nv ? nv->GetOffset("DT_BaseEntity", "m_iHealth") : -1;
        CHECK("DT_BaseEntity present", origin >= 0 || health >= 0);
        if (origin >= 0)
            Log(LogLevel::Info, "[netvars]   DT_BaseEntity.m_vecOrigin FOUND offset=0x%x", origin);
        else
            Log(LogLevel::Error, "[netvars]   DT_BaseEntity.m_vecOrigin NOT FOUND");
        if (health >= 0)
            Log(LogLevel::Info, "[netvars]   DT_BaseEntity.m_iHealth FOUND offset=0x%x", health);
        else
            Log(LogLevel::Error, "[netvars]   DT_BaseEntity.m_iHealth NOT FOUND");
        CHECK("m_vecOrigin FOUND", origin >= 0);
        CHECK("m_iHealth FOUND", health >= 0);
        Log(LogLevel::Info, "[netvars] %d/%d PASS", pass, pass + fail);
        if (fail) Log(LogLevel::Error, "[netvars] %d FAILURES", fail);
        if (nv) nv->Dump("netvars_dump.txt");
        return fail;
    }
}
