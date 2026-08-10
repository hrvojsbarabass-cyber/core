#pragma once
#include <Windows.h>
#include <core/context.hpp>
struct IDirect3DDevice9;
namespace Renderer {
    void Initialize(CoreContext* ctx);
    void OnFrame(IDirect3DDevice9* device, HWND wnd);
    void OnDeviceLost();
    void OnDeviceReset();
    bool HandleInput(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
    void Shutdown();
}
