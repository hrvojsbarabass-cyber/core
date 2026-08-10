#pragma once
#include <Windows.h>
#include <core/context.hpp>
namespace D3D9Hook {
    void Init(CoreContext* ctx);
    void Shutdown();
    void SetExitEvent(HANDLE hEvent);
}
