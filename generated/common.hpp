#pragma once
// Shared generated data types — used by generated/*/signatures.hpp etc.

namespace generated {

    // Pattern signature: which DLL to search + the byte pattern.
    // Extendable (description, ida_name, crc) without breaking callers.
    struct Signature {
        const char* module;
        const char* pattern;
    };

}
