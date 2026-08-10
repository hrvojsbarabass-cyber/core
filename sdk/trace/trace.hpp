#pragma once
#include <sdk/game/trace.hpp>
#include <sdk/services.hpp>
namespace sdk::trace {
    inline constexpr unsigned int CONTENTS_EMPTY    = 0;
    inline constexpr unsigned int CONTENTS_SOLID    = 0x1;
    inline constexpr unsigned int CONTENTS_WINDOW   = 0x2;
    inline constexpr unsigned int CONTENTS_LADDER   = 0x400;
    inline constexpr unsigned int CONTENTS_MOVEABLE = 0x4000;
    inline constexpr unsigned int CONTENTS_MONSTER  = 0x2000000;
    inline constexpr unsigned int CONTENTS_DEBRIS   = 0x4000000;
    inline constexpr unsigned int CONTENTS_HITBOX   = 0x40000000;
    inline constexpr unsigned int MASK_SOLID       = CONTENTS_SOLID | CONTENTS_MOVEABLE | CONTENTS_WINDOW | CONTENTS_MONSTER | CONTENTS_DEBRIS;
    inline constexpr unsigned int MASK_PLAYERSOLID = MASK_SOLID | CONTENTS_LADDER;
    inline constexpr unsigned int MASK_SHOT        = CONTENTS_SOLID | CONTENTS_MOVEABLE | CONTENTS_WINDOW | CONTENTS_DEBRIS | CONTENTS_HITBOX | 0x1000 | 0x1000000;
    inline constexpr unsigned int MASK_ALL         = 0xFFFFFFFF;
    inline IEngineTrace* EngineTrace() {
        if (!sdk::HasCapability(Capability::Trace)) return nullptr;
        SdkServices* svc = Services();
        return svc ? svc->engine_trace : nullptr;
    }
    class FilterSkipEntity : public ITraceFilter {
    public:
        explicit FilterSkipEntity(void* skip = nullptr) : skip_(skip) {}
        bool ShouldHitEntity(void* entity, int) override { return entity != skip_; }
        TraceType_t GetTraceType() const override { return TRACE_EVERYTHING; }
    private:
        void* skip_ = nullptr;
    };
    class FilterWorldOnly : public ITraceFilter {
    public:
        bool ShouldHitEntity(void*, int) override { return false; }
        TraceType_t GetTraceType() const override { return TRACE_WORLD_ONLY; }
    };
    inline trace_t TraceLine(const Vector& src, const Vector& dst, unsigned int mask, ITraceFilter* filter) {
        trace_t tr{};
        tr.fraction = 1.0f;
        tr.startpos = src;
        tr.endpos = dst;
        IEngineTrace* trace = EngineTrace();
        if (!trace || !filter) return tr;
        Ray_t ray;
        ray.start = src;
        ray.delta = dst - src;
        ray.startOffset = VectorAligned();
        ray.extents = VectorAligned();
        ray.worldAxisTransform = &Ray_t::s_identityMatrix;
        ray.isRay = true;
        ray.isSwept = (ray.delta.LengthSqr() != 0.0f);
        trace->TraceRay(ray, mask, filter, &tr);
        return tr;
    }
    inline trace_t TraceHull(const Vector& src, const Vector& dst, const Vector& mins,
                             const Vector& maxs, unsigned int mask, ITraceFilter* filter) {
        trace_t tr{};
        tr.fraction = 1.0f;
        tr.startpos = src;
        tr.endpos = dst;
        IEngineTrace* trace = EngineTrace();
        if (!trace || !filter) return tr;
        Vector centerOffset = (mins + maxs) * 0.5f;
        Ray_t ray;
        ray.start = src + centerOffset;
        ray.delta = dst - src;
        ray.startOffset = VectorAligned(centerOffset);
        ray.extents = VectorAligned((maxs - mins) * 0.5f);
        ray.worldAxisTransform = &Ray_t::s_identityMatrix;
        ray.isRay = false;
        ray.isSwept = (ray.delta.LengthSqr() != 0.0f);
        trace->TraceRay(ray, mask, filter, &tr);
        return tr;
    }
    inline bool Visible(const Vector& src, const Vector& dst, void* skip = nullptr) {
        FilterSkipEntity filter(skip);
        return TraceLine(src, dst, MASK_PLAYERSOLID, &filter).fraction >= 1.0f;
    }
    inline int GetPointContents(const Vector& pos) {
        IEngineTrace* trace = EngineTrace();
        return trace ? trace->GetPointContents(pos) : 0;
    }
}
namespace sdk {
class TraceAPI {
public:
    trace_t TraceLine(const Vector& src, const Vector& dst, unsigned int mask, ITraceFilter* filter) const {
        return trace::TraceLine(src, dst, mask, filter);
    }
    trace_t TraceHull(const Vector& src, const Vector& dst, const Vector& mins,
                      const Vector& maxs, unsigned int mask, ITraceFilter* filter) const {
        return trace::TraceHull(src, dst, mins, maxs, mask, filter);
    }
    bool Visible(const Vector& src, const Vector& dst, void* skip = nullptr) const {
        return trace::Visible(src, dst, skip);
    }
    int GetPointContents(const Vector& pos) const {
        return trace::GetPointContents(pos);
    }
};
inline const TraceAPI& Trace() {
    static const TraceAPI api;
    return api;
}
}
