#pragma once
#include <sdk/services.hpp>
#include "cached_convar.hpp"
namespace sdk {
class CvarsAPI {
public:
    CachedConVar Find(const char* name) const {
        return CachedConVar(name);
    }
    ConVar* Raw(const char* name) const {
        if (!sdk::HasCapability(Capability::ConVars)) return nullptr;
        SdkServices* svc = Services();
        return (svc && svc->cvar.Find) ? svc->cvar.Find(name) : nullptr;
    }
    int GetInt(ConVar* cvar) const {
        SdkServices* svc = Services();
        return (svc && svc->cvar.GetInt) ? svc->cvar.GetInt(cvar) : 0;
    }
    float GetFloat(ConVar* cvar) const {
        SdkServices* svc = Services();
        return (svc && svc->cvar.GetFloat) ? svc->cvar.GetFloat(cvar) : 0.f;
    }
    const char* GetString(ConVar* cvar) const {
        SdkServices* svc = Services();
        return (svc && svc->cvar.GetString) ? svc->cvar.GetString(cvar) : "";
    }
    bool GetBool(ConVar* cvar) const {
        SdkServices* svc = Services();
        return (svc && svc->cvar.GetBool) ? svc->cvar.GetBool(cvar) : false;
    }
};
inline const CvarsAPI& Cvars() {
    static const CvarsAPI api;
    return api;
}
}
