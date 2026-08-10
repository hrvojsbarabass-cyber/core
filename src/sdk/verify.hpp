#pragma once
#include <core/context.hpp>
#include <core/memory.hpp>
#include <sdk/services.hpp>
namespace SDK {
    void VerifyGenerated(CoreContext* ctx, SdkServices* svc, Memory::Modules& modules);
}
