#pragma once
#include <string>
#include <sdk/services.hpp>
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
        SdkServices* svc = sdk::Services();
        var_ = (svc && svc->cvar.Find) ? svc->cvar.Find(name_.c_str()) : nullptr;
    }
    const char* Name() const { return name_.c_str(); }
    ConVar* Raw() const { return var_; }
    bool Valid() const { return var_ != nullptr; }
    explicit operator bool() const { return Valid(); }
    int GetInt() const {
        SdkServices* svc = sdk::Services();
        return (svc && svc->cvar.GetInt) ? svc->cvar.GetInt(var_) : 0;
    }
    float GetFloat() const {
        SdkServices* svc = sdk::Services();
        return (svc && svc->cvar.GetFloat) ? svc->cvar.GetFloat(var_) : 0.f;
    }
    const char* GetString() const {
        SdkServices* svc = sdk::Services();
        return (svc && svc->cvar.GetString) ? svc->cvar.GetString(var_) : "";
    }
    bool GetBool() const {
        SdkServices* svc = sdk::Services();
        return (svc && svc->cvar.GetBool) ? svc->cvar.GetBool(var_) : false;
    }
    void SetInt(int value) {
        SdkServices* svc = sdk::Services();
        if (svc && svc->cvar.SetInt) svc->cvar.SetInt(var_, value);
    }
    void SetFloat(float value) {
        SdkServices* svc = sdk::Services();
        if (svc && svc->cvar.SetFloat) svc->cvar.SetFloat(var_, value);
    }
    void SetString(const char* value) {
        SdkServices* svc = sdk::Services();
        if (svc && svc->cvar.SetString) svc->cvar.SetString(var_, value);
    }
private:
    std::string name_;
    ConVar* var_ = nullptr;
};
