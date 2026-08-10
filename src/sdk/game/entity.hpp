#pragma once
#include <core/math.hpp>
#include <core/memory.hpp>
#include "usercmd.hpp"
namespace sdk::vt {
    inline void* (*GetClientEntity)(void*, int) = nullptr;
    inline void* (*GetClientEntityFromHandle)(void*, void*) = nullptr;
    inline int   (*HighestEntityIndex)(void*) = nullptr;
}
struct RecvProp;
struct RecvTable {
    RecvProp* props;
    int prop_count;
    void* decoder;
    const char* name;
    char pad[0x18];
};
struct RecvProp {
    const char* name;
    int type;
    int pad0;
    void* pad1;
    void* pad2;
    void* pad3;
    void* pad4;
    void* pad5;
    void* proxy_fn;
    RecvTable* table;
    int offset;
    int pad6;
    void* pad7;
    void* pad8;
};
static_assert(sizeof(RecvProp) == 0x60, "RecvProp stride must be 0x60");
struct ClientClass {
    void* create_fn;
    void* create_event_fn;
    const char* net_table_name;
    RecvTable* recv_table;
    ClientClass* next;
    int class_id;
};
class IBaseClientDLL {
public:
    ClientClass* GetAllClasses() {
        return Memory::SafeVTableCall<ClientClass*>(this, 8);
    }
};
class IClientEntityList {
public:
    void* GetClientEntity(int ent_index) {
        if (sdk::vt::GetClientEntity) {
            __try { return sdk::vt::GetClientEntity(this, ent_index); }
            __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
        }
        return Memory::SafeVTableCall<void*>(this, 3, ent_index);
    }
    void* GetClientEntityFromHandle(unsigned long ent_handle) {
        if (sdk::vt::GetClientEntityFromHandle) {
            __try { return sdk::vt::GetClientEntityFromHandle(this, &ent_handle); }
            __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
        }
        return Memory::SafeVTableCall<void*>(this, 2, &ent_handle);
    }
    int HighestEntityIndex() {
        if (sdk::vt::HighestEntityIndex) {
            __try { return sdk::vt::HighestEntityIndex(this); }
            __except (EXCEPTION_EXECUTE_HANDLER) { return 0; }
        }
        return Memory::SafeVTableCall<int>(this, 6);
    }
};
class EntityRuntime {
public:
    void Init(IClientEntityList* list, int* local_index) {
        list_ = list;
        local_index_ = local_index;
    }
    void* Get(int index) const {
        if (!list_ || index < 0 || index > HighestIndex()) return nullptr;
        return list_->GetClientEntity(index);
    }
    int LocalPlayerIndex() const {
        return local_index_ ? *local_index_ : -1;
    }
    void* LocalPlayer() const {
        int idx = LocalPlayerIndex();
        if (idx <= 0 || idx > HighestIndex()) return nullptr;
        return Get(idx);
    }
    int HighestIndex() const {
        if (!list_) return -1;
        return list_->HighestEntityIndex();
    }
    bool IsValid(void* entity) const {
        return Memory::IsValidPtr(entity);
    }
private:
    IClientEntityList* list_        = nullptr;
    int*               local_index_ = nullptr;
};
