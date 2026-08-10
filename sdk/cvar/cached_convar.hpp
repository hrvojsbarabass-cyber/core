#pragma once
#include <string>
#include "../sdk.hpp"
class CachedConVar {
public:
    CachedConVar() = default;
    explicit CachedConVar(const char* name) { SetName(name); }
    void SetName(const char* name) {
        name_ = name ? name : "";
        if (name_.empty() || !sdk::HasCapability(Capability::ConVars)) {
            var_ = nullptr;
            return;
        }
        CoreContext* ctx = sdk::Ctx();
        var_ = (ctx && ctx->sdk.cvar.Find) ? ctx->sdk.cvar.Find(name_.c_str()) : nullptr;
    }
    const char* Name() const { return name_.c_str(); }
    ConVar* Raw() const { return var_; }
    bool Valid() const { return var_ != nullptr; }
    explicit operator bool() const { return Valid(); }
    int GetInt() const {
        CoreContext* ctx = sdk::Ctx();
        return (ctx && ctx->sdk.cvar.GetInt) ? ctx->sdk.cvar.GetInt(var_) : 0;
    }
    float GetFloat() const {
        CoreContext* ctx = sdk::Ctx();
        return (ctx && ctx->sdk.cvar.GetFloat) ? ctx->sdk.cvar.GetFloat(var_) : 0.f;
    }
    const char* GetString() const {
        CoreContext* ctx = sdk::Ctx();
        return (ctx && ctx->sdk.cvar.GetString) ? ctx->sdk.cvar.GetString(var_) : "";
    }
    bool GetBool() const {
        CoreContext* ctx = sdk::Ctx();
        return (ctx && ctx->sdk.cvar.GetBool) ? ctx->sdk.cvar.GetBool(var_) : false;
    }
    void SetInt(int value) {
        CoreContext* ctx = sdk::Ctx();
        if (ctx && ctx->sdk.cvar.SetInt) ctx->sdk.cvar.SetInt(var_, value);
    }
    void SetFloat(float value) {
        CoreContext* ctx = sdk::Ctx();
        if (ctx && ctx->sdk.cvar.SetFloat) ctx->sdk.cvar.SetFloat(var_, value);
    }
    void SetString(const char* value) {
        CoreContext* ctx = sdk::Ctx();
        if (ctx && ctx->sdk.cvar.SetString) ctx->sdk.cvar.SetString(var_, value);
    }
private:
    std::string name_;
    ConVar* var_ = nullptr;
};
