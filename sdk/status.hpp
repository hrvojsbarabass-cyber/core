#pragma once
#include "sdk.hpp"
namespace sdk {
    inline bool HasCapability(Capability cap) {
        CoreContext* ctx = Ctx();
        return ctx && ctx->status.Has(cap);
    }
    inline const SdkStatus* Status() {
        CoreContext* ctx = Ctx();
        return ctx ? &ctx->status : nullptr;
    }
    inline const char* StatusLine() {
        CoreContext* ctx = Ctx();
        if (!ctx) return "SDK not initialized";
        return ctx->status.All() ? "all capabilities OK"
                                 : "some capabilities disabled (degradation mode)";
    }
}
