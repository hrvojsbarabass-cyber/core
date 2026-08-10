#pragma once
#include <cstdint>
class CBaseHandle {
public:
    static constexpr int    ENT_ENTRY_MASK      = 0xFFF;
    static constexpr int    ENT_ENTRY_MASK_BITS = 12;
    static constexpr int    NUM_SERIAL_BITS     = 20;
    static constexpr uint32_t INVALID_EHANDLE   = 0xFFFFFFFF;
    explicit constexpr CBaseHandle(uint32_t raw = 0) : raw_(raw) {}
    int  GetEntryIndex() const { return static_cast<int>(raw_ & ENT_ENTRY_MASK); }
    int  GetSerialNumber() const { return static_cast<int>(raw_ >> NUM_SERIAL_BITS); }
    uint32_t Raw() const { return raw_; }
    bool IsValid() const {
        return raw_ != 0 && raw_ != INVALID_EHANDLE && GetEntryIndex() != ENT_ENTRY_MASK;
    }
    explicit operator bool() const { return IsValid(); }
private:
    uint32_t raw_ = 0;
};
