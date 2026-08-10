#include <core/context.hpp>
#include <core/user.hpp>
#include <sdk/sdk.hpp>
namespace user {
void OnInit(CoreContext* ctx) {
    sdk::g_Ctx = ctx;
}
void OnPresent() {
}
void OnFrame(CoreContext* ctx) {
    (void)ctx;
}
void OnCreateMoveEvent(int sequence_number, float frametime, bool active) {
    (void)sequence_number; (void)frametime; (void)active;
}
void OnShutdown() {
}
}
