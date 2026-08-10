#include "runtime.hpp"
#include <process.h>
#include <MinHook.h>
#include "crashlog.hpp"
#include "sdk/interfaces.hpp"
#include "console.hpp"
#include "hooks/detours.hpp"
#include "render/d3d9_hook.hpp"
#include <core/context.hpp>
#include <core/user.hpp>
namespace Runtime {
    static HMODULE g_Module = nullptr;
    static HANDLE g_ExitEvent = nullptr;
    static void Unload() {
        SetStage(Stage::Shutdown);
        CoreContext* ctx = GetCoreContext();
        ctx->InvokeShutdown();
        ctx->plugin = {};
        D3D9Hook::Shutdown();
        Detours::Shutdown();
        MH_Uninitialize();
        CloseConsole();
        Shutdown();
        if (g_ExitEvent) CloseHandle(g_ExitEvent);
        FreeLibraryAndExitThread(g_Module, 0);
    }
    static unsigned __stdcall CoreThread(void* param) {
        HMODULE hMod = (HMODULE)param;
        g_Module = hMod;
        Init();
        InitConsole();
        SetStage(Stage::WaitModules);
        while (!GetModuleHandleA("client.dll") ||
               !GetModuleHandleA("engine.dll") ||
               !GetModuleHandleA("vguimatsurface.dll") ||
               !GetModuleHandleA("d3d9.dll")) {
            Sleep(100);
        }
        Log(LogLevel::Info, "=== core runtime ===");
        Log(LogLevel::Info, "Crash log: core_crash.log");
        Log(LogLevel::Info, "Initializing...");
        CoreContext* ctx = GetCoreContext();
        InitCoreContext();
        ctx->utils.Log = [](const char* fmt, ...) {
            char buf[1024];
            va_list args;
            va_start(args, fmt);
            vsnprintf(buf, sizeof(buf), fmt, args);
            va_end(args);
            Log(LogLevel::Info, "[plugin] %s", buf);
        };
        SetStage(Stage::MH_Init);
        MH_STATUS status = MH_Initialize();
        Log(LogLevel::Info, "MH_Initialize: %d", status);
        SetStage(Stage::SDK_Init);
        Log(LogLevel::Info, "SDK::Initialize...");
        SDK::Initialize(ctx);
        SetStage(Stage::Detours);
        Log(LogLevel::Info, "Detours...");
        Detours::Initialize(ctx);
        SetStage(Stage::D3D9);
        Log(LogLevel::Info, "D3D9Hook...");
        D3D9Hook::Init(ctx);
        SetStage(Stage::WaitModules);
        Log(LogLevel::Info, "Linking user code (unified build)...");
        user::OnInit(ctx);
        ctx->plugin.OnPresent          = &user::OnPresent;
        ctx->plugin.OnFrame            = &user::OnFrame;
        ctx->plugin.OnCreateMoveEvent  = &user::OnCreateMoveEvent;
        ctx->plugin.OnShutdown         = &user::OnShutdown;
        Log(LogLevel::Info, "user code linked");
        Log(LogLevel::Info, "READY - INSERT: menu, END: unload");
        g_ExitEvent = CreateEventA(nullptr, TRUE, FALSE, nullptr);
        D3D9Hook::SetExitEvent(g_ExitEvent);
        WaitForSingleObject(g_ExitEvent, INFINITE);
        Log(LogLevel::Info, "Unloading...");
        Sleep(200);
        Unload();
        return 0;
    }
    void Run(HMODULE hMod) {
        _beginthreadex(nullptr, 0, CoreThread, hMod, 0, nullptr);
    }
}
