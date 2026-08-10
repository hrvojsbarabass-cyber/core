#pragma once
#include "entity.hpp"
#include "player.hpp"
#include "handle.hpp"
namespace sdk::entities {
    inline bool Enabled() {
        return sdk::HasCapability(Capability::Entities);
    }
    inline int Count() {
        if (!Enabled()) return 0;
        CoreContext* ctx = Ctx();
        return ctx ? ctx->sdk.entities.HighestIndex() : 0;
    }
    inline C_BaseEntity At(int index) {
        if (!Enabled()) return C_BaseEntity(nullptr);
        CoreContext* ctx = Ctx();
        if (!ctx) return C_BaseEntity(nullptr);
        return C_BaseEntity(ctx->sdk.entities.Get(index));
    }
    inline C_BasePlayer LocalPlayer() {
        if (!Enabled()) return C_BasePlayer(nullptr);
        CoreContext* ctx = Ctx();
        if (!ctx) return C_BasePlayer(nullptr);
        return C_BasePlayer(ctx->sdk.entities.LocalPlayer());
    }
    inline C_BaseEntity FromHandle(uint32_t handle) {
        if (!Enabled() || !CBaseHandle(handle).IsValid()) return C_BaseEntity(nullptr);
        CoreContext* ctx = Ctx();
        if (!ctx || !ctx->sdk.entity_list) return C_BaseEntity(nullptr);
        void* raw = ctx->sdk.entity_list->GetClientEntityFromHandle(handle);
        return C_BaseEntity(raw);
    }
    class AllRange {
    public:
        class iterator {
        public:
            iterator(int idx, int end) : idx_(idx), end_(end) { SkipInvalid(); }
            C_BaseEntity operator*() const { return At(idx_); }
            iterator& operator++() { ++idx_; SkipInvalid(); return *this; }
            bool operator!=(const iterator& o) const { return idx_ != o.idx_; }
        private:
            void SkipInvalid() { while (idx_ < end_ && !At(idx_).Valid()) ++idx_; }
            int idx_, end_;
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
