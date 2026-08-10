#include "detours.hpp"
#include "../crashlog.hpp"
#include "../sdk/interfaces.hpp"
#include "../console.hpp"
#include <sdk/services.hpp>
#include <Windows.h>
#include <MinHook.h>
typedef bool(__fastcall* CreateMoveFn)(void*, int, float, bool);
static CreateMoveFn oCreateMove = nullptr;
static CoreContext* g_Ctx = nullptr;
bool __fastcall hkCreateMove(void* thisptr, int sequence_number, float input_sample_frametime, bool active)
{
    DBG_TRACE();
    SetHook("CreateMove");
    SetStage(Stage::CreateMove);
    bool result = oCreateMove(thisptr, sequence_number, input_sample_frametime, active);
    if (g_Ctx) {
        SdkServices* svc = sdk::Services();
        if (svc && svc->engine)
            svc->local_player = svc->engine->GetLocalPlayer();
        g_Ctx->InvokeOnFrame();
        g_Ctx->InvokeCreateMoveEvent(sequence_number, input_sample_frametime, active);
    }
    return result;
}
void Detours::Initialize(CoreContext* ctx)
{
    g_Ctx = ctx;
    auto* client = SDK::g_Interfaces.Client;
    if (client) {
        void* target = SDK::GetVFunc(client, 21);
        if (target) {
            MH_STATUS s = MH_CreateHook(target, (void*)&hkCreateMove, (void**)&oCreateMove);
            Log(LogLevel::Info,"CreateMove: %p (%d)", target, s);
        }
    }
    MH_STATUS en_status = MH_EnableHook(MH_ALL_HOOKS);
    Log(LogLevel::Info,"hooks enabled: %d", en_status);
}
void Detours::Shutdown()
{
    g_Ctx = nullptr;
    MH_DisableHook(MH_ALL_HOOKS);
    MH_RemoveHook(MH_ALL_HOOKS);
    Log(LogLevel::Info,"hooks removed");
}
