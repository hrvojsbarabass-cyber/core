#pragma once
#include <cstdint>
enum class Capability : int {
    Client,
    Entities,
    Engine,
    Surface,
    ConVars,
    Trace,
    ModelInfo,
    Prediction,
    Netvars,
    GlobalVars,
    Count,
};
struct SdkStatus {
    void* interfaces[static_cast<int>(Capability::Count)] = {};
    uintptr_t vtable_rva[static_cast<int>(Capability::Count)] = {};
    bool ok[static_cast<int>(Capability::Count)] = {};
    bool Has(Capability c) const {
        int i = static_cast<int>(c);
        return i >= 0 && i < static_cast<int>(Capability::Count) && ok[i];
    }
    bool All() const {
        for (int i = 0; i < static_cast<int>(Capability::Count); i++)
            if (!ok[i]) return false;
        return true;
    }
};
