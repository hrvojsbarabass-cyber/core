#include "memory.hpp"
#include <cstring>
#include <vector>
namespace Memory {
    static bool PatternMatch(const uint8_t* data, const char* pattern) {
        for (;;) {
            if (*pattern == '\0') return true;
            if (*pattern == ' ') { pattern++; continue; }
            if (*pattern == '?') { data++; pattern++; continue; }
            uint8_t nibble_hi = (uint8_t)(*pattern);
            uint8_t nibble_lo = (uint8_t)(*(pattern + 1));
            uint8_t byte_val = 0;
            if (nibble_hi >= '0' && nibble_hi <= '9') byte_val = (uint8_t)((nibble_hi - '0') << 4);
            else if (nibble_hi >= 'A' && nibble_hi <= 'F') byte_val = (uint8_t)((nibble_hi - 'A' + 10) << 4);
            else if (nibble_hi >= 'a' && nibble_hi <= 'f') byte_val = (uint8_t)((nibble_hi - 'a' + 10) << 4);
            if (nibble_lo >= '0' && nibble_lo <= '9') byte_val |= (uint8_t)(nibble_lo - '0');
            else if (nibble_lo >= 'A' && nibble_lo <= 'F') byte_val |= (uint8_t)(nibble_lo - 'A' + 10);
            else if (nibble_lo >= 'a' && nibble_lo <= 'f') byte_val |= (uint8_t)(nibble_lo - 'a' + 10);
            if (*data != byte_val) return false;
            data++;
            pattern += 2;
        }
    }
    uintptr_t FindPattern(uintptr_t start, size_t size, const char* pattern) {
        if (!start || !size || !pattern) return 0;
        for (size_t i = 0; i < size; i++) {
            if (PatternMatch(reinterpret_cast<uint8_t*>(start + i), pattern))
                return start + i;
        }
        return 0;
    }
    static Module ResolveModule(const char* name) {
        Module m;
        m.name = name;
        m.base = reinterpret_cast<uintptr_t>(GetModuleHandleA(name));
        if (!m.base) return m;
        __try {
            auto dos = reinterpret_cast<PIMAGE_DOS_HEADER>(m.base);
            m.nt = reinterpret_cast<PIMAGE_NT_HEADERS>(m.base + dos->e_lfanew);
            m.size = m.nt->OptionalHeader.SizeOfImage;
            auto sec = IMAGE_FIRST_SECTION(m.nt);
            for (WORD i = 0; i < m.nt->FileHeader.NumberOfSections; i++, sec++) {
                if (memcmp(sec->Name, ".text", 5) == 0) {
                    m.text = sec;
                    break;
                }
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            m.nt = nullptr;
            m.text = nullptr;
            m.size = 0;
        }
        return m;
    }
    bool InitModules(Modules& out) {
        out.client  = ResolveModule("client.dll");
        out.engine  = ResolveModule("engine.dll");
        out.surface = ResolveModule("vguimatsurface.dll");
        out.vstdlib = ResolveModule("vstdlib.dll");
        return out.client.Valid() && out.engine.Valid()
            && out.surface.Valid() && out.vstdlib.Valid();
    }
    const Module* Modules::Find(const char* dll_name) const {
        if (!dll_name) return nullptr;
        struct { const Module* mod; const char* dll; } table[] = {
            { &client,  "client.dll" },
            { &engine,  "engine.dll" },
            { &surface, "vguimatsurface.dll" },
            { &vstdlib, "vstdlib.dll" },
        };
        for (auto& e : table)
            if (_stricmp(e.dll, dll_name) == 0) return e.mod;
        return nullptr;
    }
    Module* Modules::Find(const char* dll_name) {
        return const_cast<Module*>(static_cast<const Modules*>(this)->Find(dll_name));
    }
    uintptr_t FindPattern(const Module& module, const char* pattern) {
        if (!module.Valid() || !pattern) return 0;
        return FindPattern(module.TextBegin(), module.TextEnd() - module.TextBegin(), pattern);
    }
    uintptr_t FindPattern(const Module& module, const generated::Signature& signature) {
        return FindPattern(module, signature.pattern);
    }
}
