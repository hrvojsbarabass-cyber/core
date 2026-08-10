#include "renderer.hpp"
#include "menu.hpp"
#include "../sdk/server_state.hpp"
#include "../console.hpp"
#include "../crashlog.hpp"
#ifdef CORE_DEBUG
#include "../tests/sdk/health_report.hpp"
#endif
#include <d3d9.h>
#include "imgui.h"
#include "imgui_impl_dx9.h"
#include "imgui_impl_win32.h"
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
static CoreContext* g_Ctx = nullptr;
static bool g_ImGuiReady = false;
static void InitializeImGui(IDirect3DDevice9* device, HWND wnd) {
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 6.0f;
    style.FrameRounding = 4.0f;
    style.GrabRounding = 4.0f;
    style.Colors[ImGuiCol_WindowBg] = ImVec4(0.1f, 0.1f, 0.12f, 0.95f);
    ImGui_ImplWin32_Init(wnd);
    ImGui_ImplDX9_Init(device);
    if (g_Ctx) {
        g_Ctx->render.device = device;
        g_Ctx->render.imgui = ImGui::GetCurrentContext();
    }
    g_ImGuiReady = true;
    Log(LogLevel::Info, "ImGui initialized");
}
void Renderer::Initialize(CoreContext* ctx) {
    g_Ctx = ctx;
}
void Renderer::OnFrame(IDirect3DDevice9* device, HWND wnd) {
    if (!g_ImGuiReady) {
        InitializeImGui(device, wnd);
#ifdef CORE_DEBUG
        Test::RunHealthReport(g_Ctx);
#endif
    }
    D3DVIEWPORT9 vp{};
    if (SUCCEEDED(device->GetViewport(&vp))) {
        ImGui::GetIO().DisplaySize = ImVec2((float)vp.Width, (float)vp.Height);
    }
    ImGui_ImplDX9_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();
    if (menu::IsOpen()) {
        menu::RenderImGui();
    }
    ServerState::OnFrame();
    if (g_Ctx) {
        SetHook("Present");
        SetFunc("OnPresent");
        g_Ctx->InvokePresent();
    }
    ImGui::Render();
    ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
}
void Renderer::OnDeviceLost() {
    if (g_ImGuiReady) {
        ImGui_ImplDX9_InvalidateDeviceObjects();
    }
}
void Renderer::OnDeviceReset() {
    if (g_ImGuiReady) {
        ImGui_ImplDX9_CreateDeviceObjects();
    }
}
bool Renderer::HandleInput(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (!g_ImGuiReady || !menu::IsOpen())
        return false;
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
        return true;
    if (msg == WM_LBUTTONDOWN || msg == WM_RBUTTONDOWN || msg == WM_MBUTTONDOWN ||
        msg == WM_LBUTTONUP   || msg == WM_RBUTTONUP   || msg == WM_MBUTTONUP)
        return true;
    if (msg == WM_KEYDOWN || msg == WM_KEYUP || msg == WM_SYSKEYDOWN || msg == WM_SYSKEYUP) {
        ImGuiIO& io = ImGui::GetIO();
        if (io.WantCaptureKeyboard)
            return true;
    }
    return false;
}
void Renderer::Shutdown() {
    if (g_ImGuiReady) {
        ImGui_ImplDX9_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();
        g_ImGuiReady = false;
    }
    g_Ctx = nullptr;
}
