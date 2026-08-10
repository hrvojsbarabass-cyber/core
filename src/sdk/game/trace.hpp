#pragma once
#include <core/math.hpp>
#include <core/memory.hpp>
struct model_t {};
class IVModelInfo {
public:
    const model_t* GetModel(int modelindex) const {
        return Memory::SafeVTableCall<const model_t*>(const_cast<IVModelInfo*>(this), 1, modelindex);
    }
    int GetModelIndex(const char* name) const {
        return Memory::SafeVTableCall<int>(const_cast<IVModelInfo*>(this), 2, name);
    }
    const char* GetModelName(const model_t* model) const {
        return Memory::SafeVTableCall<const char*>(const_cast<IVModelInfo*>(this), 3, model);
    }
};
class IVModelInfoClient : public IVModelInfo {};
enum TraceType_t {
    TRACE_EVERYTHING = 0,
    TRACE_WORLD_ONLY,
    TRACE_ENTITIES_ONLY,
    TRACE_EVERYTHING_FILTER_PROPS_AND_DISPLACEMENTS,
};
struct cplane_t { Vector normal; float dist; int type; };
struct CBaseTrace {
    Vector startpos;
    Vector endpos;
    cplane_t plane;
    float fraction;
    int contents;
    unsigned short dispFlags;
    bool allsolid;
    bool startsolid;
};
struct trace_t : CBaseTrace {
    float fractionleftsolid;
    void* surface;
    int hitgroup;
    short physicsbone;
    unsigned short worldSurfaceIndex;
    void* m_pEnt;
    int hitbox;
};
class ITraceFilter {
public:
    virtual bool ShouldHitEntity(void* entity, int contentsMask) = 0;
    virtual TraceType_t GetTraceType() const = 0;
    virtual void PadVtable2() {}
    virtual void PadVtable3() {}
    virtual void PadVtable4() {}
    virtual void PadVtable5() {}
    virtual void PadVtable6() {}
    virtual void PadVtable7() {}
    virtual void PadVtable8() {}
    virtual int  PadVtable9_GetTraceType() { return TRACE_EVERYTHING; }
};
class CTraceFilterSimple : public ITraceFilter {
public:
    bool ShouldHitEntity(void*, int) override { return true; }
    TraceType_t GetTraceType() const override { return TRACE_EVERYTHING; }
};
class CTraceFilterWorldOnly : public ITraceFilter {
public:
    bool ShouldHitEntity(void* entity, int contentsMask) override { return false; }
    TraceType_t GetTraceType() const override { return TRACE_WORLD_ONLY; }
};
struct __declspec(align(16)) VectorAligned : public Vector {
    VectorAligned() { x = y = z = 0.0f; }
    VectorAligned(const Vector& v) : Vector(v) {}
    VectorAligned& operator=(const Vector& v) { Vector::operator=(v); return *this; }
};
struct Ray_t {
    VectorAligned       start;
    VectorAligned       delta;
    VectorAligned       startOffset;
    VectorAligned       extents;
    const matrix3x4_t*  worldAxisTransform;
    bool                isRay;
    bool                isSwept;
    Ray_t() : worldAxisTransform(&s_identityMatrix), isRay(true), isSwept(true) {}
    Ray_t(const Vector& src, const Vector& dst)
        : start(src), delta(dst - src), worldAxisTransform(&s_identityMatrix), isRay(true), isSwept(true) {}
    void Init(const Vector& src, const Vector& dst) {
        start = src;
        delta = dst - src;
        startOffset = VectorAligned();
        extents = VectorAligned();
        worldAxisTransform = &s_identityMatrix;
        isRay = true;
        isSwept = true;
    }
    inline static const matrix3x4_t s_identityMatrix = { 1,0,0,0, 0,1,0,0, 0,0,1,0 };
};
class IEngineTrace {
public:
    bool IsAvailable() { return this != nullptr; }
    void Connect(void* factory) { }
    void Disconnect() { }
    void* QueryInterface(const char*) { return nullptr; }
    void TraceRay(const Ray_t& ray, unsigned int mask, ITraceFilter* filter, trace_t* trace) {
        Memory::SafeVTableCallVoid(this, 4, ray, mask, filter, trace);
    }
    void TraceRayWithCoords(const Ray_t& ray, unsigned int mask, ITraceFilter* filter, trace_t* trace, const Vector& vStart, const Vector& vEnd) {
        Memory::SafeVTableCallVoid(this, 5, ray, mask, filter, trace, vStart, vEnd);
    }
    int GetPointContents(const Vector& pos) const {
        return Memory::SafeVTableCall<int>(const_cast<IEngineTrace*>(this), 3, pos, 0xFFFFFFFFu);
    }
};
