#pragma once
#include "../sdk.hpp"
#include "cached_convar.hpp"
namespace sdk {
class CvarsAPI {
public:
    CachedConVar Find(const char* name) const {
        return CachedConVar(name);
    }
    ConVar* Raw(const char* name) const {
        if (!sdk::HasCapability(Capability::ConVars)) return nullptr;
        CoreContext* ctx = Ctx();
        return (ctx && ctx->sdk.cvar.Find) ? ctx->sdk.cvar.Find(name) : nullptr;
    }
    int GetInt(ConVar* cvar) const {
        CoreContext* ctx = Ctx();
        return (ctx && ctx->sdk.cvar.GetInt) ? ctx->sdk.cvar.GetInt(cvar) : 0;
    }
    float GetFloat(ConVar* cvar) const {
        CoreContext* ctx = Ctx();
        return (ctx && ctx->sdk.cvar.GetFloat) ? ctx->sdk.cvar.GetFloat(cvar) : 0.f;
    }
    const char* GetString(ConVar* cvar) const {
        CoreContext* ctx = Ctx();
        return (ctx && ctx->sdk.cvar.GetString) ? ctx->sdk.cvar.GetString(cvar) : "";
    }
    bool GetBool(ConVar* cvar) const {
        CoreContext* ctx = Ctx();
        return (ctx && ctx->sdk.cvar.GetBool) ? ctx->sdk.cvar.GetBool(cvar) : false;
    }
};
inline const CvarsAPI& Cvars() {
    static const CvarsAPI api;
    return api;
}
}
