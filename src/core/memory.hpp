#pragma once
#include <cstdint>
#include <Windows.h>
#include <cstring>
#include <utility>
#include "generated/common.hpp"
namespace Memory {
    struct Module {
        const char*           name = nullptr;
        uintptr_t             base = 0;
        size_t                size = 0;
        IMAGE_NT_HEADERS*     nt   = nullptr;
        IMAGE_SECTION_HEADER* text = nullptr;
        uintptr_t TextBegin() const {
            if (!base || !text) return 0;
            return base + text->VirtualAddress;
        }
        uintptr_t TextEnd() const {
            if (!base || !text) return 0;
            return base + text->VirtualAddress + text->Misc.VirtualSize;
        }
        uintptr_t RVA(uintptr_t rva) const {
            return base + rva;
        }
        bool Valid() const {
            return base != 0 && nt != nullptr && text != nullptr;
        }
    };
    struct Modules {
        Module client;
        Module engine;
        Module surface;
        Module vstdlib;
        const Module* Find(const char* dll_name) const;
        Module*       Find(const char* dll_name);
    };
    bool InitModules(Modules& out);
    inline bool IsValidPtr(void* ptr) {
        if (!ptr) return false;
        MEMORY_BASIC_INFORMATION mbi{};
        if (!VirtualQuery(ptr, &mbi, sizeof(mbi))) return false;
        return mbi.State == MEM_COMMIT;
    }
    inline bool IsValidPtr(uintptr_t ptr) {
        return IsValidPtr(reinterpret_cast<void*>(ptr));
    }
    template<typename T>
    inline T Read(uintptr_t address) {
        return *reinterpret_cast<T*>(address);
    }
    template<typename T>
    inline void Write(uintptr_t address, T value) {
        *reinterpret_cast<T*>(address) = value;
    }
    inline uintptr_t GetModuleBase(const char* module_name) {
        return reinterpret_cast<uintptr_t>(GetModuleHandleA(module_name));
    }
    inline bool IsInModule(void* ptr, const char* module_name) {
        HMODULE mod = GetModuleHandleA(module_name);
        if (!mod) return false;
        uintptr_t addr = reinterpret_cast<uintptr_t>(ptr);
        uintptr_t base = reinterpret_cast<uintptr_t>(mod);
        __try {
            PIMAGE_DOS_HEADER dos = (PIMAGE_DOS_HEADER)base;
            PIMAGE_NT_HEADERS nt = (PIMAGE_NT_HEADERS)(base + dos->e_lfanew);
            return addr >= base && addr < base + nt->OptionalHeader.SizeOfImage;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return false;
        }
    }
    inline bool IsExecutable(void* ptr) {
        if (!IsValidPtr(ptr)) return false;
        MEMORY_BASIC_INFORMATION mbi{};
        if (!VirtualQuery(ptr, &mbi, sizeof(mbi))) return false;
        return mbi.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY);
    }
    inline void* GetVFunc(void* base, int index) {
        if (!IsValidPtr(base)) return nullptr;
        void** vtable = nullptr;
        __try {
            vtable = *reinterpret_cast<void***>(base);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return nullptr;
        }
        if (!IsValidPtr(vtable)) return nullptr;
        void* func = nullptr;
        __try {
            func = vtable[index];
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return nullptr;
        }
        if (!IsValidPtr(func)) return nullptr;
        return func;
    }
    uintptr_t FindPattern(const Module& module, const char* pattern);
    uintptr_t FindPattern(const Module& module, const generated::Signature& signature);
    uintptr_t FindPattern(uintptr_t start, size_t size, const char* pattern);
    template<typename T>
    inline T SafeRead(uintptr_t address) {
        if (!address || !IsValidPtr(reinterpret_cast<void*>(address))) return T{};
        __try { return *reinterpret_cast<const T*>(address); }
        __except (EXCEPTION_EXECUTE_HANDLER) { return T{}; }
    }
    template<typename T>
    inline bool SafeReadInto(uintptr_t address, T& out) {
        if (!address || !IsValidPtr(reinterpret_cast<void*>(address))) return false;
        __try { out = *reinterpret_cast<const T*>(address); return true; }
        __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    }
    template<typename T>
    inline T SafeReadField(const void* base, int offset) {
        if (!base || offset < 0) return T{};
        return SafeRead<T>(reinterpret_cast<uintptr_t>(base) + offset);
    }
    template<typename Ret, typename... Args>
    inline Ret SafeVTableCall(void* self, int index, Args&&... args) {
        if (!IsValidPtr(self)) return Ret{};
        void* fn = GetVFunc(self, index);
        if (!IsExecutable(fn)) return Ret{};
        using Fn = Ret(*)(void*, Args...);
        __try { return reinterpret_cast<Fn>(fn)(self, std::forward<Args>(args)...); }
        __except (EXCEPTION_EXECUTE_HANDLER) { return Ret{}; }
    }
    template<typename... Args>
    inline void SafeVTableCallVoid(void* self, int index, Args&&... args) {
        if (!IsValidPtr(self)) return;
        void* fn = GetVFunc(self, index);
        if (!IsExecutable(fn)) return;
        using Fn = void(*)(void*, Args...);
        __try { reinterpret_cast<Fn>(fn)(self, std::forward<Args>(args)...); }
        __except (EXCEPTION_EXECUTE_HANDLER) { }
    }
    template<typename Ret, typename... Args>
    inline Ret SafeCall(Ret(*fn)(Args...), Args&&... args) {
        if (!fn) return Ret{};
        __try { return fn(std::forward<Args>(args)...); }
        __except (EXCEPTION_EXECUTE_HANDLER) { return Ret{}; }
    }
}
