#pragma once
#include "entity.hpp"
#include "player.hpp"
#include "handle.hpp"
#include <sdk/services.hpp>
namespace sdk::entities {
    inline bool Enabled() {
        return sdk::HasCapability(Capability::Entities);
    }
    inline int Count() {
        if (!Enabled()) return 0;
        SdkServices* svc = Services();
        return svc ? svc->entities.HighestIndex() : 0;
    }
    inline C_BaseEntity At(int index) {
        if (!Enabled()) return C_BaseEntity(nullptr);
        SdkServices* svc = Services();
        if (!svc) return C_BaseEntity(nullptr);
        return C_BaseEntity(svc->entities.Get(index));
    }
    inline C_BasePlayer LocalPlayer() {
        if (!Enabled()) return C_BasePlayer(nullptr);
        SdkServices* svc = Services();
        if (!svc) return C_BasePlayer(nullptr);
        return C_BasePlayer(svc->entities.LocalPlayer());
    }
    inline C_BaseEntity FromHandle(uint32_t handle) {
        if (!Enabled() || !CBaseHandle(handle).IsValid()) return C_BaseEntity(nullptr);
        SdkServices* svc = Services();
        if (!svc || !svc->entity_list) return C_BaseEntity(nullptr);
        void* raw = svc->entity_list->GetClientEntityFromHandle(handle);
        return C_BaseEntity(raw);
    }
    class AllRange {
    public:
        class iterator {
        public:
            iterator(int idx, int end) : idx_(idx), end_(end) { SkipInvalid(); }
            C_BaseEntity operator*() const { return cur_; }
            iterator& operator++() { ++idx_; SkipInvalid(); return *this; }
            bool operator!=(const iterator& o) const { return idx_ != o.idx_; }
        private:
            void SkipInvalid() {
                for (;;) {
                    if (idx_ >= end_) { cur_ = C_BaseEntity(nullptr); return; }
                    C_BaseEntity e = At(idx_);
                    if (e.Valid()) { cur_ = e; return; }
                    ++idx_;
                }
            }
            int idx_, end_;
            C_BaseEntity cur_;
        };
        explicit AllRange(int count) : count_(count) {}
        iterator begin() const { return iterator(1, count_ + 1); }
        iterator end() const { return iterator(count_ + 1, count_ + 1); }
    private:
        int count_;
    };
    inline AllRange All() { return AllRange(Count()); }
}
namespace sdk {
class EntitiesAPI {
public:
    int Count() const { return entities::Count(); }
    C_BaseEntity At(int index) const { return entities::At(index); }
    C_BasePlayer LocalPlayer() const { return entities::LocalPlayer(); }
    C_BaseEntity FromHandle(uint32_t handle) const { return entities::FromHandle(handle); }
    entities::AllRange All() const { return entities::All(); }
};
inline const EntitiesAPI& Entities() {
    static const EntitiesAPI api;
    return api;
}
}
