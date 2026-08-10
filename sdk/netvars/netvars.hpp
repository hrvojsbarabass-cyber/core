#pragma once
#include <sdk/game/netvars.hpp>
#include <sdk/services.hpp>
namespace sdk::netvars {
    inline int Offset(const char* table, const char* prop) {
        SdkServices* svc = Services();
        if (!svc || !svc->netvars || !table || !prop) return -1;
        return svc->netvars->GetOffset(table, prop);
    }
}
