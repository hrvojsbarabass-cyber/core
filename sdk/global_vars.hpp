#pragma once
#include <sdk/sdk.hpp>
#include <core/math.hpp>
namespace sdk {
    inline CGlobalVarsBase* GlobalVars() {
        if (!sdk::HasCapability(Capability::GlobalVars)) return nullptr;
        auto ctx = Ctx();
        if (!ctx) return nullptr;
        return ctx->runtime.globals;
    }
    inline CGlobalVarsBase* Globals() {
        return GlobalVars();
    }
}
