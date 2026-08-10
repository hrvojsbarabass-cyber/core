#include <core/interfaces/netvars.hpp>
#include <core/interfaces/entity.hpp>
#include <core/memory.hpp>
#include "../../console.hpp"
#include <vector>
#include <algorithm>
#include <cstdio>
#include <cstring>
namespace {
    constexpr int DPT_DataTable = 6;
    constexpr int MAX_WALK_DEPTH = 16;
    constexpr int MAX_TABLES = 512;
    constexpr int MAX_CACHE = 300000;
    struct PropSnapshot {
        const char* name;
        int type;
        int offset;
        RecvTable* table;
    };
}
static bool ReadTableInfo(const RecvTable* table, int& propCount, const RecvProp*& props, const char*& name) {
    if (!table || !Memory::IsValidPtr(reinterpret_cast<uintptr_t>(table))) return false;
    __try {
        propCount = table->prop_count;
        props = table->props;
        name = table->name;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
    return true;
}
static const RecvProp* ReadPropAt(const RecvProp* props, int index) {
    __try {
        return &props[index];
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return nullptr;
    }
}
static bool IsSafeString(const char* s) {
    if (!s || !Memory::IsValidPtr(const_cast<char*>(s))) return false;
    __try {
        for (int i = 0; i < 256; i++) {
            unsigned char c = (unsigned char)s[i];
            if (c == 0) return true;
            if (c < 0x20 || c >= 0x7F) return false;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
    return false;
}
static bool ReadProp(const RecvProp* prop, PropSnapshot& out) {
    if (!prop || !Memory::IsValidPtr(reinterpret_cast<uintptr_t>(prop))) return false;
    __try {
        out.name = prop->name;
        out.type = prop->type;
        out.offset = prop->offset;
        out.table = prop->table;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
    return true;
}
static void WalkTable(const RecvTable* table, int baseOffset,
                      std::unordered_map<std::string, int>& cache,
                      std::unordered_map<std::string, std::vector<std::string>>& bases,
                      int depth) {
    if (depth > MAX_WALK_DEPTH) return;
    int propCount = 0;
    const RecvProp* props = nullptr;
    const char* tableName = nullptr;
    if (!ReadTableInfo(table, propCount, props, tableName)) return;
    if (!IsSafeString(tableName)) return;
    if (propCount < 0 || propCount > 4096) return;
    if (!Memory::IsValidPtr(reinterpret_cast<uintptr_t>(props))) return;
    for (int i = 0; i < propCount; i++) {
        const RecvProp* prop = ReadPropAt(props, i);
        if (!prop) break;
        if (!Memory::IsValidPtr(reinterpret_cast<uintptr_t>(prop))) continue;
        PropSnapshot snap{};
        if (!ReadProp(prop, snap)) continue;
        if (!IsSafeString(snap.name)) continue;
        if (snap.type == DPT_DataTable && snap.table && Memory::IsValidPtr(snap.table)) {
            if (strcmp(snap.name, "baseclass") == 0) {
                int bCount = 0;
                const RecvProp* bProps = nullptr;
                const char* bName = nullptr;
                if (ReadTableInfo(snap.table, bCount, bProps, bName) && IsSafeString(bName)) {
                    auto& chain = bases[std::string(tableName)];
                    if (std::find(chain.begin(), chain.end(), bName) == chain.end())
                        chain.push_back(bName);
                }
            }
            WalkTable(snap.table, baseOffset + snap.offset, cache, bases, depth + 1);
        } else if (tableName && cache.size() < MAX_CACHE) {
            cache[std::string(tableName) + "." + snap.name] = baseOffset + snap.offset;
        }
    }
}
void NetvarManager::Initialize(ClientClass* classes) {
    cache_.clear();
    int tables = 0;
    ClientClass* cur = classes;
    for (int i = 0; i < MAX_TABLES && cur; i++) {
        RecvTable* rt = nullptr;
        __try {
            rt = cur->recv_table;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            break;
        }
        if (rt && Memory::IsValidPtr(rt)) {
            __try {
                WalkTable(rt, 0, cache_, bases_, 0);
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                Log(LogLevel::Error, "[netvars] WalkTable faulted (class %s, table %p)",
                             IsSafeString(cur->net_table_name) ? cur->net_table_name : "(?)", rt);
            }
            tables++;
            if ((tables % 50) == 0)
                Log(LogLevel::Info, "[netvars] ... %d tables walked, %d offsets cached",
                             tables, (int)cache_.size());
        }
        __try {
            cur = cur->next;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            break;
        }
    }
    Log(LogLevel::Info, "[netvars] cached %d offsets from %d tables", (int)cache_.size(), tables);
}
int NetvarManager::GetOffset(const char* table, const char* prop) {
    if (!table || !prop) return -1;
    std::vector<std::string> visited;
    return LookupOffset(table, prop, visited);
}
int NetvarManager::LookupOffset(const char* table, const char* prop,
                                std::vector<std::string>& visited) {
    auto it = cache_.find(std::string(table) + "." + prop);
    if (it != cache_.end()) return it->second;
    if (std::find(visited.begin(), visited.end(), table) != visited.end()) return -1;
    visited.push_back(table);
    auto bit = bases_.find(table);
    if (bit != bases_.end()) {
        for (const auto& b : bit->second) {
            int r = LookupOffset(b.c_str(), prop, visited);
            if (r >= 0) return r;
        }
    }
    return -1;
}
void NetvarManager::Dump(const char* path) {
    if (!path) return;
    FILE* f = nullptr;
    if (fopen_s(&f, path, "w") != 0 || !f) {
        Log(LogLevel::Error, "[netvars] dump: cannot open %s", path);
        return;
    }
    std::vector<std::pair<std::string, int>> entries(cache_.begin(), cache_.end());
    std::sort(entries.begin(), entries.end(),
              [](const auto& a, const auto& b) { return a.first < b.first; });
    fprintf(f, "# runtime netvar dump  tables=%d\n", 0);
    int resolved = 0;
    for (const auto& [key, off] : entries) {
        fprintf(f, "%s = 0x%X\n", key.c_str(), off);
        resolved++;
    }
    fclose(f);
    Log(LogLevel::Info, "[netvars] dump: %d offsets -> %s", resolved, path);
}
namespace {
    NetvarManager g_Instance;
}
NetvarManager* GetNetvarManager() {
    return &g_Instance;
}
