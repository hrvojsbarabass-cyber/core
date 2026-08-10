#pragma once
#include <core/context.hpp>
namespace sdk {
    inline CoreContext* g_Ctx = nullptr;
    inline CoreContext* Ctx() {
        return g_Ctx;
    }
}
#include "status.hpp"
