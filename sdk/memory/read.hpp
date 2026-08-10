#pragma once
#include <cstdint>
#include <core/memory.hpp>
namespace sdk::mem {
    inline uintptr_t Addr(const void* p) {
        return reinterpret_cast<uintptr_t>(p);
    }
    template<typename T>
    inline T Read(const void* base, int offset) {
        if (!base || offset < 0) return T{};
        __try {
            return Memory::Read<T>(Addr(base) + offset);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return T{};
        }
    }
    template<typename T>
    inline T ReadPtr(const void* base, int offset) {
        if (!base || offset < 0) return nullptr;
        __try {
            return reinterpret_cast<T>(Memory::Read<uintptr_t>(Addr(base) + offset));
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return nullptr;
        }
    }
    template<typename T>
    inline void Write(void* base, int offset, const T& value) {
        if (!base || offset < 0) return;
        __try {
            Memory::Write<T>(Addr(base) + offset, value);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
    }
}
