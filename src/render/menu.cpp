#include "menu.hpp"
#include "imgui.h"
static bool gOpen = false;
void menu::Open() { gOpen = true; }
void menu::Close() { gOpen = false; }
bool menu::IsOpen() { return gOpen; }
void menu::RenderImGui() {
    if (!gOpen) return;
    ImGui::SetNextWindowSize(ImVec2(320, 400), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Module", &gOpen)) {
        ImGui::End();
        return;
    }
    ImGui::End();
}
