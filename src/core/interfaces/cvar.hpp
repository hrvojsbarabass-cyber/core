#pragma once
class ICvar;
struct ConVar;
struct CvarAPI {
    ICvar* instance;
    ConVar* (*Find)(const char* name);
    int (*GetInt)(ConVar* cvar);
    float (*GetFloat)(ConVar* cvar);
    const char* (*GetString)(ConVar* cvar);
    bool (*GetBool)(ConVar* cvar);
    const char* (*GetName)(ConVar* cvar);
    const char* (*GetHelpText)(ConVar* cvar);
    int (*GetFlags)(ConVar* cvar);
    bool (*IsFlagSet)(ConVar* cvar, int flag);
    void (*SetInt)(ConVar* cvar, int value);
    void (*SetFloat)(ConVar* cvar, float value);
    void (*SetString)(ConVar* cvar, const char* value);
};
