#pragma once
#include <core/interfaces/netvars.hpp>
#include "../sdk.hpp"
namespace sdk::netvars {
    inline int Offset(const char* table, const char* prop) {
        CoreContext* ctx = Ctx();
        if (!ctx || !ctx->sdk.netvars || !table || !prop) return -1;
        return ctx->sdk.netvars->GetOffset(table, prop);
    }
}
