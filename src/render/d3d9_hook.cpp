#include "d3d9_hook.hpp"
#include "renderer.hpp"
#include "menu.hpp"
#include "../console.hpp"
#include "../crashlog.hpp"
#include <Windows.h>
#include <d3d9.h>
#include <MinHook.h>
typedef HRESULT(__stdcall* PresentFn)(IDirect3DDevice9*, const RECT*, const RECT*, HWND, const RGNDATA*);
typedef HRESULT(__stdcall* ResetFn)(IDirect3DDevice9*, D3DPRESENT_PARAMETERS*);
static PresentFn oPresent = nullptr;
static ResetFn   oReset = nullptr;
static bool g_ShuttingDown = false;
static HWND g_GameHwnd = nullptr;
static HANDLE g_ExitEvent = nullptr;
static CoreContext* g_Ctx = nullptr;
HRESULT __stdcall hkPresent(IDirect3DDevice9* device, const RECT* src, const RECT* dest, HWND wnd, const RGNDATA* dirty) {
    if (!g_ShuttingDown) {
        Renderer::OnFrame(device, g_GameHwnd);
    }
    return oPresent(device, src, dest, wnd, dirty);
}
HRESULT __stdcall hkReset(IDirect3DDevice9* device, D3DPRESENT_PARAMETERS* params) {
    if (g_ShuttingDown)
        return oReset(device, params);
    Renderer::OnDeviceLost();
    HRESULT hr = oReset(device, params);
    if (SUCCEEDED(hr)) {
        Renderer::OnDeviceReset();
    }
    return hr;
}
static WNDPROC oGameWndProc = nullptr;
static LRESULT __stdcall hkGameWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_KEYDOWN && wParam == VK_END) {
        if (g_ExitEvent) SetEvent(g_ExitEvent);
        return 0;
    }
    if (msg == WM_KEYDOWN && wParam == VK_INSERT) {
        static bool menuOpen = false;
        menuOpen = !menuOpen;
        if (menuOpen) menu::Open();
        else menu::Close();
        return 0;
    }
    if (Renderer::HandleInput(hWnd, msg, wParam, lParam))
        return 1;
    return CallWindowProcA(oGameWndProc, hWnd, msg, wParam, lParam);
}
static bool GetDeviceVtable(HWND hwnd, void** outPresent, void** outReset) {
    D3DPRESENT_PARAMETERS pp{};
    pp.Windowed = TRUE;
    pp.SwapEffect = D3DSWAPEFFECT_DISCARD;
    pp.hDeviceWindow = hwnd;
    pp.BackBufferFormat = D3DFMT_UNKNOWN;
    pp.BackBufferWidth = 2;
    pp.BackBufferHeight = 2;
    pp.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
    IDirect3D9* d3d = Direct3DCreate9(D3D_SDK_VERSION);
    if (!d3d) return false;
    IDirect3DDevice9* device = nullptr;
    HRESULT hr = d3d->CreateDevice(
        D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, hwnd,
        D3DCREATE_SOFTWARE_VERTEXPROCESSING, &pp, &device);
    if (FAILED(hr) || !device) {
        d3d->Release();
        return false;
    }
    void** vtable = *reinterpret_cast<void***>(device);
    *outPresent = vtable[17];
    *outReset = vtable[16];
    Log(LogLevel::Info, "Present: %p", vtable[17]);
    Log(LogLevel::Info, "Reset:   %p", vtable[16]);
    device->Release();
    d3d->Release();
    return true;
}
void D3D9Hook::SetExitEvent(HANDLE hEvent) {
    g_ExitEvent = hEvent;
}
void D3D9Hook::Init(CoreContext* ctx) {
    g_Ctx = ctx;
    Renderer::Initialize(ctx);
    g_GameHwnd = FindWindowA("Valve001", nullptr);
    if (!g_GameHwnd) {
        Log(LogLevel::Error, "game window not found");
        return;
    }
    Log(LogLevel::Info, "game window: %p", g_GameHwnd);
    WNDCLASSEXA wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = DefWindowProcA;
    wc.hInstance = GetModuleHandleA(nullptr);
    wc.lpszClassName = "imgui_dummy";
    RegisterClassExA(&wc);
    HWND dummyWnd = CreateWindowExA(
        0, "imgui_dummy", "dummy", WS_OVERLAPPEDWINDOW,
        0, 0, 100, 100, nullptr, nullptr, wc.hInstance, nullptr);
    if (!dummyWnd) {
        Log(LogLevel::Error, "dummy window failed");
        return;
    }
    void* presentAddr = nullptr;
    void* resetAddr = nullptr;
    if (!GetDeviceVtable(dummyWnd, &presentAddr, &resetAddr)) {
        Log(LogLevel::Error, "failed to get vtable");
        DestroyWindow(dummyWnd);
        UnregisterClassA("imgui_dummy", wc.hInstance);
        return;
    }
    DestroyWindow(dummyWnd);
    UnregisterClassA("imgui_dummy", wc.hInstance);
    MH_STATUS s1 = MH_CreateHook(presentAddr, (void*)&hkPresent, (void**)&oPresent);
    Log(LogLevel::Info, "Present hook: %p status=%d", presentAddr, s1);
    if (s1 == MH_OK) MH_EnableHook(presentAddr);
    MH_STATUS s2 = MH_CreateHook(resetAddr, (void*)&hkReset, (void**)&oReset);
    Log(LogLevel::Info, "Reset hook: %p status=%d", resetAddr, s2);
    if (s2 == MH_OK) MH_EnableHook(resetAddr);
    oGameWndProc = (WNDPROC)SetWindowLongPtrA(g_GameHwnd, GWLP_WNDPROC, (LONG_PTR)&hkGameWndProc);
    Log(LogLevel::Info, "WndProc replaced");
}
void D3D9Hook::Shutdown() {
    g_ShuttingDown = true;
    MH_DisableHook(MH_ALL_HOOKS);
    if (oGameWndProc && g_GameHwnd) {
        SetWindowLongPtrA(g_GameHwnd, GWLP_WNDPROC, (LONG_PTR)oGameWndProc);
        oGameWndProc = nullptr;
    }
    Renderer::Shutdown();
    MH_RemoveHook(MH_ALL_HOOKS);
    oPresent = nullptr;
    oReset = nullptr;
    g_Ctx = nullptr;
    Log(LogLevel::Info, "D3D9 shutdown");
}
