#include <Windows.h>
#include "runtime.hpp"
BOOL APIENTRY DllMain(HMODULE hMod, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hMod);
        Runtime::Run(hMod);
    }
    return TRUE;
}
