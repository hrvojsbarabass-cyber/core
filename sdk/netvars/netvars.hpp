#pragma once
#include <sdk/game/netvars.hpp>
#include <sdk/services.hpp>
#include <cstdint>
#include <unordered_map>
namespace sdk::netvars {
    inline int Offset(const char* table, const char* prop) {
        SdkServices* svc = Services();
        if (!svc || !svc->netvars || !table || !prop) return -1;
        uint64_t key = (static_cast<uint64_t>(reinterpret_cast<uintptr_t>(table)) << 32)
                       ^ reinterpret_cast<uintptr_t>(prop);
        static std::unordered_map<uint64_t, int> memo;
        auto it = memo.find(key);
        if (it != memo.end()) return it->second;
        int off = svc->netvars->GetOffset(table, prop);
        memo.emplace(key, off);
        return off;
    }
}
