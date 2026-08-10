#include "cvar_api.hpp"
#include "icvar_resolver.hpp"
#include "convar_resolver.hpp"
#include "../../console.hpp"
#include <string>
#include <unordered_map>
namespace {
    std::unordered_map<std::string, ConVar*>& Cache() {
        static std::unordered_map<std::string, ConVar*> cache;
        return cache;
    }
    ConVar* Cvar_Find(const char* name) {
        if (!name) return nullptr;
        auto& cache = Cache();
        auto it = cache.find(name);
        if (it != cache.end()) return it->second;
        if (!ICvarResolver::g_CvarInterface)
            return nullptr;
        ConVar* c = static_cast<ConVar*>(ICvarResolver::FindVar(name));
        if (!c) return nullptr;
        if (!ConVarResolver::Validate(c, name)) {
            Log(LogLevel::Error, "[cvar] layout validation failed for '%s'", name);
            return nullptr;
        }
        cache[name] = c;
        return c;
    }
    int Cvar_GetInt(ConVar* c)              { return ConVarResolver::GetInt(c); }
    float Cvar_GetFloat(ConVar* c)          { return ConVarResolver::GetFloat(c); }
    const char* Cvar_GetString(ConVar* c)   { return ConVarResolver::GetString(c); }
    bool Cvar_GetBool(ConVar* c)            { return Cvar_GetInt(c) != 0; }
    const char* Cvar_GetName(ConVar* c)     { return ConVarResolver::GetName(c); }
    const char* Cvar_GetHelpText(ConVar* c) { return ConVarResolver::GetHelpText(c); }
    int Cvar_GetFlags(ConVar* c)            { return ConVarResolver::GetFlags(c); }
    bool Cvar_IsFlagSet(ConVar* c, int f)   { return ConVarResolver::IsFlagSet(c, f); }
    void Cvar_SetInt(ConVar* c, int v)      { ConVarResolver::SetValue(c, v); }
    void Cvar_SetFloat(ConVar* c, float v)  { ConVarResolver::SetValue(c, v); }
    void Cvar_SetString(ConVar* c, const char* v) { ConVarResolver::SetValue(c, v); }
}
CvarAPI GetCvarAPI() {
    CvarAPI api{};
    api.instance    = nullptr;
    api.Find        = &Cvar_Find;
    api.GetInt      = &Cvar_GetInt;
    api.GetFloat    = &Cvar_GetFloat;
    api.GetString   = &Cvar_GetString;
    api.GetBool     = &Cvar_GetBool;
    api.GetName     = &Cvar_GetName;
    api.GetHelpText = &Cvar_GetHelpText;
    api.GetFlags    = &Cvar_GetFlags;
    api.IsFlagSet   = &Cvar_IsFlagSet;
    api.SetInt      = &Cvar_SetInt;
    api.SetFloat    = &Cvar_SetFloat;
    api.SetString   = &Cvar_SetString;
    return api;
}
