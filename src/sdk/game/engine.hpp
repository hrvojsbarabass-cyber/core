#pragma once
#include <core/math.hpp>
#include <core/memory.hpp>
#include "usercmd.hpp"
namespace sdk::vt {
    inline int  (*GetLocalPlayer)(void*) = nullptr;
    inline bool (*IsInGame)(void*) = nullptr;
    inline bool (*IsConnected)(void*) = nullptr;
}
class IVEngineClient {
public:
    void GetScreenSize(int& w, int& h) {
        Memory::SafeVTableCallVoid(this, 5, w, h);
    }
    int GetLocalPlayer() {
        if (sdk::vt::GetLocalPlayer) {
            __try { return sdk::vt::GetLocalPlayer(this); }
            __except (EXCEPTION_EXECUTE_HANDLER) { return 0; }
        }
        return Memory::SafeVTableCall<int>(this, 12);
    }
    void* GetEntity(int ent_index) {
        return Memory::SafeVTableCall<void*>(this, 3, ent_index);
    }
    bool IsInGame() {
        if (sdk::vt::IsInGame) {
            __try { return sdk::vt::IsInGame(this); }
            __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
        }
        return Memory::SafeVTableCall<bool>(this, 26);
    }
    bool IsConnected() {
        if (sdk::vt::IsConnected) {
            __try { return sdk::vt::IsConnected(this); }
            __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
        }
        return Memory::SafeVTableCall<bool>(this, 27);
    }
    void GetViewAngles(CVector& angles) {
        Memory::SafeVTableCallVoid(this, 18, angles);
    }
    void SetViewAngles(const CVector& angles) {
        Memory::SafeVTableCallVoid(this, 19, angles);
    }
    void ClientCmd(const char* cmd) {
        Memory::SafeVTableCallVoid(this, 7, cmd);
    }
    VMatrix WorldToScreenMatrix() {
        VMatrix* p = Memory::SafeVTableCall<VMatrix*>(this, 37);
        return p ? *p : VMatrix{};
    }
};
