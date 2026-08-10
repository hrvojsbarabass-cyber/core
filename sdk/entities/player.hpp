#pragma once
#include "entity.hpp"
#include "handle.hpp"
#include "weapon.hpp"
#include <sdk/services.hpp>
class C_BasePlayer : public C_BaseEntity {
public:
    using C_BaseEntity::C_BaseEntity;
    int Health() const {
        return sdk::mem::Read<int>(ptr_, sdk::netvars::Offset(
            "DT_BasePlayer", generated::client::netvars::DT_BasePlayer::m_iHealth));
    }
    int Team() const {
        return sdk::mem::Read<int>(ptr_, sdk::netvars::Offset(
            "DT_BasePlayer", generated::client::netvars::DT_BasePlayer::m_iTeamNum));
    }
    bool Alive() const { return Health() > 0; }
    Vector ViewOffset() const {
        return sdk::mem::Read<Vector>(ptr_, sdk::netvars::Offset(
            "DT_BasePlayer", generated::client::netvars::DT_BasePlayer::m_vecViewOffset));
    }
    Vector EyePosition() const { return Origin() + ViewOffset(); }
    Vector Velocity() const {
        return sdk::mem::Read<Vector>(ptr_, sdk::netvars::Offset(
            "DT_BasePlayer", generated::client::netvars::DT_BasePlayer::m_vecVelocity));
    }
    C_BaseCombatWeapon ActiveWeapon() const {
        if (!sdk::HasCapability(Capability::Entities)) return C_BaseCombatWeapon(nullptr);
        int h = sdk::mem::Read<int>(ptr_, sdk::netvars::Offset(
            "DT_BasePlayer", generated::client::netvars::DT_BasePlayer::m_hActiveWeapon));
        if (!CBaseHandle(static_cast<uint32_t>(h)).IsValid()) return C_BaseCombatWeapon(nullptr);
        auto list = sdk::Services() ? sdk::Services()->entity_list : nullptr;
        if (!list) return C_BaseCombatWeapon(nullptr);
        void* raw = list->GetClientEntityFromHandle(static_cast<unsigned long>(h));
        return C_BaseCombatWeapon(raw);
    }
    int TickBase() const {
        return sdk::mem::Read<int>(ptr_, sdk::netvars::Offset(
            "DT_BasePlayer", generated::client::netvars::DT_BasePlayer::m_nTickBase));
    }
};
