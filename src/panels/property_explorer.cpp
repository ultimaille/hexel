#include "property_explorer.h"

#include <imgui.h>

#include <core/layers.h>
#include <layers/layer_ui.h>
#include <layers/ssao.h>

void PropertyExplorer::generate_gui(){
        ImGui::Begin("Properties", nullptr);

        static std::unordered_map<std::string, bool> advanced_open;
        static std::unordered_map<std::string, bool> attributes_open;

        for (Path& id : layers){
            if (!id.valid()) continue;
            Layer &layer = id;
            auto layer_name = id.path.back(); // TODO maybe change that
            ImGui::PushID(layer_name.c_str());

            if (PointSetLayer *l = dynamic_cast<PointSetLayer*>(&layer)) {
                ps_ui.draw_ui(layer_name, *l);
            } else if (PolyLineLayer *l = dynamic_cast<PolyLineLayer*>(&layer)) {
                pl_ui.draw_ui(layer_name, *l);
            } else if (TrianglesLayer *l = dynamic_cast<TrianglesLayer*>(&layer)) {
                tri_ui.draw_ui(layer_name, *l);
            } else if (HexahedraLayer *l = dynamic_cast<HexahedraLayer*>(&layer)) {
                hex_ui.draw_ui(layer_name, *l);
            } else if (SSAO *l = dynamic_cast<SSAO*>(&layer)) {
                ssao_ui.draw_ui(layer_name, *l);
            } else {
                ImGui::PopID();
                continue;
            }

            ImGui::PopID();
        }

        // Keep this for compatibility, i don't know its purpose
        std::vector<Path> nv_layers;
        for (Path& id : layers){
            if (!id.valid()) continue;
            nv_layers.push_back(id);
        }

        ImGui::End();
        layers = nv_layers;
    }
