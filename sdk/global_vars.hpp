#pragma once
#include <sdk/sdk.hpp>
#include <sdk/services.hpp>
namespace sdk {
    inline CGlobalVarsBase* GlobalVars() {
        if (!sdk::HasCapability(Capability::GlobalVars)) return nullptr;
        SdkServices* svc = Services();
        return svc ? svc->globals : nullptr;
    }
    inline CGlobalVarsBase* Globals() {
        return GlobalVars();
    }
}
