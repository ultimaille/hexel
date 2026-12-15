#include "property_explorer.h"

#include <imgui.h>

#include <core/layers.h>
#include <layers/layer_ui.h>
#include <layers/ssao.h>

void PropertyExplorer::generate_gui(){
        ImGui::Begin("Properties", nullptr);

        // for (std::string layer_name : state.layer_pressed2) {
        for (auto &[layer_name, layer_ptr] : God::layers) {

            if (!state.layer_pressed2[layer_name]) continue;
            
            Layer &layer = *layer_ptr;
            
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
