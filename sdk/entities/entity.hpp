#pragma once
#include <core/math.hpp>
#include <generated/client/netvars.hpp>
#include "../sdk.hpp"
#include "../memory/read.hpp"
#include "../netvars/netvars.hpp"
class C_BaseEntity {
public:
    explicit C_BaseEntity(void* ptr = nullptr) : ptr_(ptr) {}
    void* Handle() const { return ptr_; }
    bool Valid() const { return ptr_ != nullptr; }
    explicit operator bool() const { return Valid(); }
    template<class T>
    T As() const { return T(ptr_); }
    Vector Origin() const {
        return sdk::mem::Read<Vector>(ptr_, sdk::netvars::Offset(
            "DT_BaseEntity", generated::client::netvars::DT_BaseEntity::m_vecOrigin));
    }
    Vector AbsOrigin() const {
        return sdk::mem::Read<Vector>(ptr_, sdk::netvars::Offset(
            "DT_BaseEntity", generated::client::netvars::DT_BaseEntity::m_vecAbsOrigin));
    }
    Vector Velocity() const {
        return sdk::mem::Read<Vector>(ptr_, sdk::netvars::Offset(
            "DT_BaseEntity", generated::client::netvars::DT_BaseEntity::m_vecVelocity));
    }
    int Flags() const {
        return sdk::mem::Read<int>(ptr_, sdk::netvars::Offset(
            "DT_BaseEntity", generated::client::netvars::DT_BaseEntity::m_iFlags));
    }
    bool OnGround() const { return (Flags() & 1) != 0; }
    float DistanceTo(const Vector& pos) const {
        Vector d = pos - Origin();
        return std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
    }
protected:
    void* ptr_ = nullptr;
};
