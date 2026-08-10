#pragma once
#include <core/math.hpp>
#include <core/memory.hpp>
#include "usercmd.hpp"
class IVEngineClient {
public:
    void GetScreenSize(int& w, int& h) {
        Memory::SafeVTableCallVoid(this, 5, w, h);
    }
    int GetLocalPlayer() {
        return Memory::SafeVTableCall<int>(this, 12);
    }
    void* GetEntity(int ent_index) {
        return Memory::SafeVTableCall<void*>(this, 3, ent_index);
    }
    bool IsInGame() {
        return Memory::SafeVTableCall<bool>(this, 26);
    }
    bool IsConnected() {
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
