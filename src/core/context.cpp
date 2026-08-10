#include <core/context.hpp>
static CoreContext g_Context = {};
CoreContext* GetCoreContext() {
    return &g_Context;
}
void InitCoreContext() {
    g_Context.version = CORE_API_VERSION;
}
