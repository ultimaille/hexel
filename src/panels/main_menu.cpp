#include "main_menu.h"

#include <imgui.h>

#include <core/core.h>
#include <core/mode.h>
#include <core/xcf.h>
#include <misc/purgatory.h>

void MainMenu::generate_gui() {
    static std::string path; 

    bool load_xcf = false;
    bool save_xcf = false;
    bool load_mm = false;
    bool import_mesh = false;
    if (ImGui::BeginMainMenuBar()){
        if (ImGui::BeginMenu("Files")) {

            if (ImGui::MenuItem("Load XCF", NULL)) load_xcf = true;
            if (ImGui::MenuItem("Save XCF", NULL)) save_xcf = true;
            if (ImGui::MenuItem("Load MultiMesh", NULL)) load_mm = true;
            if (ImGui::MenuItem("Import .geogram", NULL))import_mesh = true;
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Modes")){
            ImGui::SeparatorText("Current mode");
            for (int i = 0; i < God::modes.size(); i++)
                if (ImGui::MenuItem(God::modes.ith_name(i).c_str(), NULL, God::modes.current_mode == i))
                    God::modes.current_mode = i;
            ImGui::EndMenu();
        }
        {   // framerate display, right-aligned (ImGui averages over the last ~60 frames)
            float fps = ImGui::GetIO().Framerate;
            char buf[64];
            snprintf(buf, sizeof(buf), "%.1f FPS", fps);
            float text_w = ImGui::CalcTextSize(buf).x;
            ImGui::SameLine(ImGui::GetWindowWidth() - text_w - ImGui::GetStyle().ItemSpacing.x * 2);
            ImGui::TextUnformatted(buf);
        }
        ImGui::EndMainMenuBar();
    }

    if (load_xcf){ ImGui::OpenPopup("LoadXCFFilePopup"); load_xcf = false; }
    if (FilePopup("LoadXCFFilePopup", std::string(TEST_INPUT_DIR), path, { ".tar" })) {
        if (!path.empty()) {
            God::xcf.load(path);
        }
    }

    if (save_xcf){ ImGui::OpenPopup("SaveXCFFilePopup"); save_xcf = false; }
    if (SaveFilePopup("SaveXCFFilePopup", std::string(TEST_INPUT_DIR), path, { })) {
        if (!path.empty()) {
            God::xcf.save(path, true);
        }
    }

    if (load_mm){ ImGui::OpenPopup("MMFilePopup"); load_mm = false; }
    if (FilePopup("MMFilePopup", std::string(TEST_INPUT_DIR), path, { ".mm" }))
        if (!path.empty()) {
            auto mm_path = God::xcf.load_mm_with_default_layers(path.substr(0, path.size() - 3));
            if (mm_path.valid())
                look_at_pointset(mm_path.pointset);
        }

    if (import_mesh){ ImGui::OpenPopup("ImportFilePopup"); import_mesh = false; }
    if (FilePopup("ImportFilePopup", std::string(TEST_INPUT_DIR), path, { ".geogram",".mesh",".meshb" }))
        if (!path.empty()) { 
            auto mm_path = God::xcf.load_mm_with_default_layers(path.substr(0));
            if (mm_path.valid())
                look_at_pointset(mm_path.pointset);
        }
}
