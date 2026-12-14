#include "property_explorer.h"

#include <imgui.h>

#include <core/layers.h>
#include <layers/layer_ui.h>
#include <layers/ssao.h>

void PropertyExplorer::generate_gui(){
        ImGui::Begin("Properties", nullptr);

        // for (std::string layer_name : state.layer_pressed2) {
        for (int i = 0; i < God::layers.size(); ++i) {
            if (!state.layer_pressed[i]) continue;
            
            Layer &layer = God::layers[i];
            std::string layer_name = God::layers.ith_name(i);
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
            }

            ImGui::PopID();
        }

        ImGui::End();
    }
