#pragma once
struct CoreContext;
namespace user {
    void OnInit(CoreContext* ctx);
    void OnPresent();
    void OnFrame(CoreContext* ctx);
    void OnCreateMoveEvent(int sequence_number, float frametime, bool active);
    void OnShutdown();
}
