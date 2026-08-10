#pragma once
#include <sdk/sdk.hpp>
#include <core/math.hpp>
#include <sdk/game/engine.hpp>
#include <sdk/game/entity.hpp>
#include <sdk/game/surface.hpp>
#include <sdk/game/trace.hpp>
#include <sdk/game/prediction.hpp>
#include <sdk/game/cvar.hpp>
#include <sdk/game/netvars.hpp>
struct SdkServices {
    CoreContext*      self;
    IVEngineClient*   engine;
    IBaseClientDLL*   client;
    IClientEntityList* entity_list;
    ISurface*         surface;
    CvarAPI           cvar;
    IEngineTrace*     engine_trace;
    IVModelInfo*      model_info;
    IPrediction*      prediction;
    NetvarManager*    netvars;
    EntityRuntime     entities;
    CGlobalVarsBase*  globals;
    int               local_player;
    bool (*IsInGame)();
    bool (*IsConnected)();
};
namespace sdk {
    inline SdkServices* Services() {
        CoreContext* ctx = Ctx();
        return ctx ? ctx->sdk : nullptr;
    }
}
