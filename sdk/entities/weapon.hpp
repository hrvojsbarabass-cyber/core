#pragma once
#include "entity.hpp"
class C_BaseCombatWeapon : public C_BaseEntity {
public:
    using C_BaseEntity::C_BaseEntity;
    int Clip1() const {
        return sdk::mem::Read<int>(ptr_, sdk::netvars::Offset(
            "DT_BaseCombatWeapon", generated::client::netvars::DT_BaseCombatWeapon::m_iClip1));
    }
    int ItemDefinitionIndex() const {
        return sdk::mem::Read<int>(ptr_, sdk::netvars::Offset(
            "DT_BaseCombatWeapon", generated::client::netvars::DT_BaseCombatWeapon::m_iItemDefinitionIndex));
    }
};
