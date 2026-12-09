#include <modes/X/mode_start.h>
#include <modes/X/root_mode.h>

#include <imgui.h>

namespace ModeX{
    StartingMode::StartingMode(RootMode& mode) : AbstractMode(mode){}
    void StartingMode::define_gui() {
        ImGui::Text("Break room:");
        ImGui::Text("Waiting for a model to be loaded...");
    }
    void StartingMode::handle(Event event) {
        Mode::handle(event);
    }
};