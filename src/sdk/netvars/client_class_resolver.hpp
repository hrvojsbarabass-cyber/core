#pragma once
#include <core/memory.hpp>
#include <core/interfaces/entity.hpp>
#include "../../console.hpp"
namespace ClientClassResolver {
    static constexpr int GetAllClassesSlot = 8;
    static bool IsReadableString(const char* s) {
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
    static void DumpRecvTable(RecvTable* rt, int node_idx) {
        if (!rt || !Memory::IsValidPtr(rt)) {
            Log(LogLevel::Error, "[netvars] node[%d] recv_table = null/invalid", node_idx);
            return;
        }
        auto* b = reinterpret_cast<const unsigned char*>(rt);
        Log(LogLevel::Error, "[netvars] node[%d] recv_table = %p", node_idx, rt);
        for (int q = 0; q < 8; q++) {
            uint64_t v = 0;
            __try {
                v = *reinterpret_cast<const uint64_t*>(b + q * 8);
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                break;
            }
            Log(LogLevel::Error, "[netvars]   recv+0x%02X = 0x%016llX", q * 8,
                         (unsigned long long)v);
            if (IsReadableString(reinterpret_cast<const char*>(v))) {
                Log(LogLevel::Error, "[netvars]       -> str: %s",
                             reinterpret_cast<const char*>(v));
            }
        }
        __try {
            const char* n0 = *reinterpret_cast<const char**>(rt);
            const char* n1 = *reinterpret_cast<const char**>(
                reinterpret_cast<char*>(rt) + 0x18);
            if (IsReadableString(n0))
                Log(LogLevel::Error, "[netvars]   name@+0x00 = '%s'", n0);
            if (IsReadableString(n1))
                Log(LogLevel::Error, "[netvars]   name@+0x18 = '%s'", n1);
        } __except (EXCEPTION_EXECUTE_HANDLER) {}
    }
    static void DumpRecvProps(RecvTable* rt) {
        if (!rt || !Memory::IsValidPtr(rt)) return;
        int count = 0;
        __try {
            count = *reinterpret_cast<const int*>(reinterpret_cast<const char*>(rt) + 0x08);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return;
        }
        void* props = nullptr;
        __try {
            props = *reinterpret_cast<void**>(rt);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return;
        }
        if (count <= 0 || count > 4096 || !Memory::IsValidPtr(props)) {
            Log(LogLevel::Error, "[netvars]   props=%p count=%d (bad)", props, count);
            return;
        }
        Log(LogLevel::Error, "[netvars]   props=%p count=%d", props, count);
        auto* b = reinterpret_cast<const unsigned char*>(props);
        for (int q = 0; q < 24; q++) {
            uint64_t v = 0;
            __try {
                v = *reinterpret_cast<const uint64_t*>(b + q * 8);
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                break;
            }
            Log(LogLevel::Error, "[netvars]   prop+0x%02X = 0x%016llX", q * 8,
                         (unsigned long long)v);
            if (IsReadableString(reinterpret_cast<const char*>(v))) {
                Log(LogLevel::Error, "[netvars]       -> str: %s",
                             reinterpret_cast<const char*>(v));
            }
        }
    }
    static void DebugDump(ClientClass* head) {
        __try {
            void* raw = Memory::IsValidPtr(head) ? head : nullptr;
            Log(LogLevel::Error, "[netvars] raw head = %p", raw);
            ClientClass* cur = raw ? head : nullptr;
            for (int n = 0; n < 40 && cur; n++) {
                auto* bytes = reinterpret_cast<const unsigned char*>(cur);
                const char* name = nullptr;
                __try {
                    name = cur->net_table_name;
                } __except (EXCEPTION_EXECUTE_HANDLER) {
                    name = nullptr;
                }
                Log(LogLevel::Error,
                             "[netvars] node[%d] = %p  name=%s  bytes: %02X %02X %02X %02X %02X %02X %02X %02X | "
                             "%02X %02X %02X %02X %02X %02X %02X %02X | "
                             "%02X %02X %02X %02X %02X %02X %02X %02X | "
                             "%02X %02X %02X %02X %02X %02X %02X %02X",
                             n, cur,
                             name && IsReadableString(name) ? name : "(?)",
                             bytes[0], bytes[1], bytes[2], bytes[3], bytes[4], bytes[5], bytes[6], bytes[7],
                             bytes[8], bytes[9], bytes[10], bytes[11], bytes[12], bytes[13], bytes[14], bytes[15],
                             bytes[16], bytes[17], bytes[18], bytes[19], bytes[20], bytes[21], bytes[22], bytes[23],
                             bytes[24], bytes[25], bytes[26], bytes[27], bytes[28], bytes[29], bytes[30], bytes[31]);
                if (n < 6) {
                    RecvTable* rt = nullptr;
                    __try {
                        rt = cur->recv_table;
                    } __except (EXCEPTION_EXECUTE_HANDLER) {
                        rt = nullptr;
                    }
                    DumpRecvTable(rt, n);
                    if (n == 0) DumpRecvProps(rt);
                }
                __try {
                    cur = cur->next;
                } __except (EXCEPTION_EXECUTE_HANDLER) {
                    break;
                }
                if (!cur) break;
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            Log(LogLevel::Error, "[netvars] DebugDump faulted");
        }
    }
    static bool ValidateNode(ClientClass* cc) {
        if (!Memory::IsValidPtr(cc)) return false;
        if (!IsReadableString(cc->net_table_name)) return false;
        RecvTable* rt = nullptr;
        __try {
            rt = cc->recv_table;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return false;
        }
        if (!Memory::IsValidPtr(rt)) return false;
        if (!IsReadableString(rt->name)) return false;
        if (rt->prop_count < 0 || rt->prop_count > 4096) return false;
        if (!Memory::IsValidPtr(rt->props)) return false;
        return true;
    }
    static int ChainScore(ClientClass* head) {
        int score = 0;
        ClientClass* cur = head;
        for (int i = 0; i < 64 && cur; i++) {
            if (!ValidateNode(cur)) break;
            score++;
            __try {
                cur = cur->next;
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                break;
            }
        }
        return score;
    }
    static ClientClass* Resolve(void* client) {
        if (!client) return nullptr;
        Log(LogLevel::Info, "[netvars] GetAllClasses: vtable[%d] (ground truth)", GetAllClassesSlot);
        ClientClass* head = Memory::SafeVTableCall<ClientClass*>(client, GetAllClassesSlot);
        if (!head) {
            Log(LogLevel::Error, "[netvars] GetAllClasses returned null");
            return nullptr;
        }
        int score = ChainScore(head);
        if (score < 3) {
            Log(LogLevel::Error, "[netvars] GetAllClasses chain validation FAILED (chain=%d)", score);
            DebugDump(head);
            return nullptr;
        }
        Log(LogLevel::Info, "[netvars] GetAllClasses resolved: %p chain=%d nodes", head, score);
        return head;
    }
}
