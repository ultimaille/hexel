#include "layer_ui.h"
#include <layers/basic_layers.h>
#include <layers/basic_renderers.h>
#include <layers/ssao.h>

bool RendererUI::ambiant_slider() {
    float val = ImGui::SliderFloat("##slider_ambiant", &renderer().ambient_prop, 0.0f, 1.0f, "%.3f", 0);
    renderer().ambient_prop = std::clamp(renderer().ambient_prop, 0.f, 1.f);
    return val;
}

bool RendererUI::color_picker() {
    return ImGui::ColorEdit3("##picker_color", (float*)&renderer().color, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel);
}

bool RendererUI::colormap_combo() {
    int texture = static_cast<int>(renderer().colormap);
    bool used = ColormapCombo("##combo_colormap", texture);
    renderer().set_colormap(static_cast<Colormap>(texture));
    return used;
}

void RendererUI::data_range_input() {
    ImGui::InputFloat2("##input_data_range", renderer().value_range, "%.2f", ImGuiInputTextFlags_ReadOnly);
}

void RendererUI::show_range_input() {
    ImGui::InputFloat2("##input_show_range", renderer().texture_range);
}

void RendererUI::auto_range_checkbox() {
    if (ImGui::Checkbox("##autorange", &renderer().auto_range)) {
        renderer().texture_range[0] = renderer().value_range[0];
        renderer().texture_range[1] = renderer().value_range[1];
    }
}

void RendererUI::texture_repeat_input() {
    if (ImGui::InputInt("##texture_repeat", &renderer().texture_repeat))
        renderer().texture_repeat = std::clamp(renderer().texture_repeat, 0, 1000000);
}

void PointRendererUI::show_parameters(RendererUIMode mode) {
    if (mode == RendererUIMode::BASIC) {
        PropertyTable("point_table_basic_parameter", {
            {"Style", [&] {
                if (r.color_map_prop <= 0) color_picker();
                ImGui::SameLine();
                ImGui::PushItemWidth(80);
                ImGui::InputInt("##point_size", &r.radius_in_pixel);
                ImGui::PopItemWidth();
            }}
        });
    }
    if (mode == RendererUIMode::ADVANCED) {
        PropertyTable("point_table_basic_parameter", {
            {"Ambient", [&] {
                ambiant_slider();
            }},
        });
    }
}

void TriangleRendererUI::show_parameters(RendererUIMode mode) {
    if (mode == RendererUIMode::BASIC) {
        PropertyTable("tri_table_basic_parameter", {
            {"Style", [&] {
                if (r.color_map_prop <= 0) color_picker();
            }}
        });
    }
    if (mode == RendererUIMode::ADVANCED) {
        PropertyTable("tri_table_advanced_parameter", {
            {"Ambient", [&] {
                ambiant_slider();
            }},
        });

        static const char* cull_modes[] = { "NONE","BACK","FRONT" };
        const char* combo_preview_value = cull_modes[r.cull_mode];
        if (ImGui::BeginCombo(label("CULL " + std::string(cull_modes[r.cull_mode])), combo_preview_value, ImGuiComboFlags_NoPreview)){
            for (int n = 0; n < 3; n++){
                const bool is_selected = (r.cull_mode == n);
                if (ImGui::Selectable(cull_modes[n], is_selected)) r.cull_mode = n;
                if (is_selected)ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }
    }
}

bool SegmentRendererUI::line_width_input() {
    bool selected = ImGui::InputInt("##input_line_width", &r.line_width);
    r.line_width = std::clamp(r.line_width, int(r.width_range[0]), int(r.width_range[1]));
    return selected;
}

void SegmentRendererUI::show_parameters(RendererUIMode mode) {
    if (mode == RendererUIMode::BASIC) {
        PropertyTable("tri_table_basic_parameter", {
            {"Style", [&]() {
                if (r.color_map_prop <= 0) color_picker();
                ImGui::SameLine();
                ImGui::PushItemWidth(80);
                line_width_input();
                ImGui::PopItemWidth();
                ImGui::SameLine();
                ImGui::SliderFloat("##slider_scale", &r.origin_scale, 0.4f, 1.0f, "%.3f", 0);
            }}
        });
    }
    if (mode == RendererUIMode::ADVANCED) {
        PropertyTable("tri_table_basic_parameter", {
            {"Ambient", [&]() {
                ambiant_slider();
            }},
        });
    }
}

template<class T>
std::optional<AttributePath> LayerUI::attribute_combo(std::string mm_name, std::string mesh_name, AttributePath attr_path, T attr) {
    return AttributeCombo(mm_name, mesh_name, attr, attr_path);
}

int LayerUI::render_type_combo(std::vector<std::tuple<std::string, int>> items, int cur_render_type) {
    int has_selected = -1;
    int current_item = cur_render_type;

    std::string label = "";
    for (auto &[l, i] : items) {
        if (current_item == i) {
            label = l;
            break;
        }
    }


    if (ImGui::BeginCombo("RenderType", label.c_str())) {
        for (int n = 0; n < (int)items.size(); n++) {
            auto [name, rt] = items[n];
            bool is_selected = (current_item == rt);

            if (ImGui::Selectable(name.c_str(), is_selected)) {
                has_selected = rt;
            }
            if (is_selected)
                ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }

    return has_selected;
}

void PointSetLayerUI::show_parameters(LayerUIMode mode) {

    PointRendererUI renderer_ui(l.point_renderer);
    renderer_ui.show_parameters(static_cast<RendererUI::RendererUIMode>(mode));

    if (mode == LayerUIMode::ADVANCED) {
        PropertyTable("point_set_layer_table_advanced_parameter", {
            {"Mask value", [&] {
                if (ImGui::Checkbox("##cb_mask_value", &l.mask)) l.update();
                ImGui::SameLine();
                if (l.mask) if (ImGui::InputInt("##input_mask_value", &l.skip_value)) { l.update(); }
            }},
        });
    }

    if (mode == LayerUIMode::ATTRIBUTE) {

        std::map<AttributeBase::TYPE, std::vector<std::tuple<std::string, int>>> render_types_by_attr_type {
            {AttributeBase::TYPE::POINTS, {{"ATTRIBUTE_SPHERE", PointSetLayer::RenderType::ATTRIBUTE_SPHERE}}
        }};

        PropertyTable("pointset_layer_table_attribute", {
            {"Attribute", [&] {
                auto new_attr_path_opt = attribute_combo(l.mesh_path.parent().name(), l.mesh_path.name(), l.attr_path, static_cast<PointSetAttributes&>(l.mesh_path));
                if (new_attr_path_opt.has_value()) 
                    l.bind_attribute(new_attr_path_opt.value());
            }},
            {"Render type", [&] {
                if (l.rt != PointSetLayer::RenderType::PLAIN) {
                    int last_rt = static_cast<int>(l.rt);
                    int new_rt = render_type_combo(render_types_by_attr_type[l.attr_path.kind()], static_cast<int>(l.rt));
                    if (new_rt != -1) {
                        l.rt = static_cast<PointSetLayer::RenderType>(new_rt);
                        if (l.rt != last_rt)
                            l.reset();
                    }
                }
            }},
            {"Colormap", [&] {
                renderer_ui.colormap_combo();
            }},
            {"Data range", [&] { renderer_ui.data_range_input(); }},
            {"Show range", [&] { 
                renderer_ui.show_range_input(); 
                ImGui::SameLine();
                renderer_ui.auto_range_checkbox();
            }},
            {"Texture repeat", [&] { renderer_ui.texture_repeat_input(); }}
        });
    }
}

void PolyLineLayerUI::show_parameters(LayerUIMode mode) {

    std::unique_ptr<RendererUI> renderer_ui;
    if (l.rt == PolyLineLayer::RenderType::POINT)
        renderer_ui = std::make_unique<PointRendererUI>(l.point_renderer);
    else 
        renderer_ui = std::make_unique<SegmentRendererUI>(l.edge_renderer);

    renderer_ui->show_parameters(static_cast<RendererUI::RendererUIMode>(mode));


    if (mode == LayerUIMode::ATTRIBUTE) {

        std::map<AttributeBase::TYPE, std::vector<std::tuple<std::string, int>>> render_types_by_attr_type {
            {AttributeBase::TYPE::POINTS, {
                {"POINT", PolyLineLayer::RenderType::POINT}, 
                {"POINT_SPHERE", PolyLineLayer::RenderType::POINT_SPHERE}}
            },
            {AttributeBase::TYPE::EDGES, {
                {"EDGE", PolyLineLayer::RenderType::EDGE}, 
                {"EDGE_REPEAT", PolyLineLayer::RenderType::EDGE_REPEAT}}
            }
        };

        PropertyTable("polyline_layer_table_attribute", {
            {"Attribute", [&] {
                auto new_attr_path_opt = attribute_combo(l.mesh_path.parent().name(), l.mesh_path.name(), l.attr_path, static_cast<PolyLineAttributes&>(l.mesh_path));
                if (new_attr_path_opt.has_value()) l.bind_attribute(new_attr_path_opt.value());
            }},
            {"Render type", [&] {
                if (l.rt != PolyLineLayer::RenderType::PLAIN) {
                    int last_rt = static_cast<int>(l.rt);
                    int new_rt = render_type_combo(render_types_by_attr_type[l.attr_path.kind()], static_cast<int>(l.rt));
                    if (new_rt != -1) {
                        l.rt = static_cast<PolyLineLayer::RenderType>(new_rt);
                        if (l.rt != last_rt)
                            l.reset();
                    }
                }
            }},
            {"Colormap", [&] {
                renderer_ui->colormap_combo();
            }},
            {"Data range", [&] { renderer_ui->data_range_input(); }},
            {"Show range", [&] { 
                renderer_ui->show_range_input(); 
                ImGui::SameLine();
                renderer_ui->auto_range_checkbox();
            }},
            {"Texture repeat", [&] { renderer_ui->texture_repeat_input(); }}
        });
    }
}

void TrianglesLayerUI::show_parameters(LayerUIMode mode) {

    std::unique_ptr<RendererUI> renderer_ui;
    if (l.rt == TrianglesLayer::RenderType::POINT_SPHERE)
        renderer_ui = std::make_unique<PointRendererUI>(l.point_renderer);
    else 
        renderer_ui = std::make_unique<TriangleRendererUI>(l.tri_renderer);

    renderer_ui->show_parameters(static_cast<RendererUI::RendererUIMode>(mode));

    if (mode == LayerUIMode::BASIC) {
        switch (l.rt) {
            case TrianglesLayer::RenderType::CORNER_GLYPH: {
                PropertyTable("point_set_layer_table_basic_parameter", {
                    {"Shrink", [&] {
                        if (ImGui::SliderFloat("##slider_shrink", &l.shrink, 0.0f, .9f, "%.2f", 0)) l.reset();
                    }},
                    {"Corner size", [&] {
                        if (ImGui::SliderFloat("##slider_corner_size", &l.corner_size, 0.1f, 1.f, "%.2f", 0)) l.reset();
                    }},
                });
                break;
            }
        }
    }
    if (mode == LayerUIMode::ATTRIBUTE) {

        std::map<AttributeBase::TYPE, std::vector<std::tuple<std::string, int>>> render_types_by_attr_type {
            {AttributeBase::TYPE::POINTS, {
                {"POINT", TrianglesLayer::RenderType::POINT}, 
                {"POINT_SPHERE", TrianglesLayer::RenderType::POINT_SPHERE}}
            },
            {AttributeBase::TYPE::CORNERS, {
                {"CORNER", TrianglesLayer::RenderType::CORNER}, 
                {"CORNER_GLYPH", TrianglesLayer::RenderType::CORNER_GLYPH}, 
                {"HALFEDGE_GLYPH", TrianglesLayer::RenderType::HALFEDGE_GLYPH}}
            },
            {AttributeBase::TYPE::FACETS, {
                {"FACET", TrianglesLayer::RenderType::FACET}}
            },
        };

        PropertyTable("triangle_layer_table_attribute", {
            {"Attribute", [&] {
                auto new_attr_path_opt = attribute_combo(l.mesh_path.parent().name(), l.mesh_path.name(), l.attr_path, static_cast<SurfaceAttributes&>(l.mesh_path));
                if (new_attr_path_opt.has_value()) l.bind_attribute(new_attr_path_opt.value());
            }},
            {"Render type", [&] {
                if (l.rt != TrianglesLayer::RenderType::PLAIN) {
                    int last_rt = l.rt;
                    int new_rt = render_type_combo(render_types_by_attr_type[l.attr_path.kind()], static_cast<int>(l.rt));
                    if (new_rt != -1) {
                        l.rt = static_cast<TrianglesLayer::RenderType>(new_rt);
                        if (l.rt != last_rt)
                            l.reset();
                    }
                }
            }},
            {"Colormap", [&] {
                renderer_ui->colormap_combo();
            }},
            {"Data range", [&] { renderer_ui->data_range_input(); }},
            {"Show range", [&] { 
                renderer_ui->show_range_input(); 
                ImGui::SameLine();
                renderer_ui->auto_range_checkbox();
            }},
            {"Texture repeat", [&] { renderer_ui->texture_repeat_input(); }}
        });
    }
}

void HexahedraLayerUI::show_parameters(LayerUIMode mode) {
    std::unique_ptr<RendererUI> renderer_ui;
    if (l.rt == HexahedraLayer::RenderType::POINT_SPHERE)
        renderer_ui = std::make_unique<PointRendererUI>(l.point_renderer);
    else 
        renderer_ui = std::make_unique<TriangleRendererUI>(l.tri_renderer);

    renderer_ui->show_parameters(static_cast<RendererUI::RendererUIMode>(mode));

    if (mode == LayerUIMode::BASIC) {
        PropertyTable("hexahedra_layer_table_basic_parameter", {
            {"Shrink", [&] {
                float prev_shrink = l.shrink;
                ImGui::SliderFloat("##slider_shrink", &l.shrink, 0.0f, .9f, "%.2f", 0);
                if (prev_shrink != l.shrink) l.reset();
            }},
        });
    }
    if (mode == LayerUIMode::ATTRIBUTE) {

        std::map<AttributeBase::TYPE, std::vector<std::tuple<std::string, int>>> render_types_by_attr_type {
            {AttributeBase::TYPE::POINTS, {
                {"POINT", HexahedraLayer::RenderType::POINT}, 
                {"POINT_SPHERE", HexahedraLayer::RenderType::POINT_SPHERE}}
            },
            {AttributeBase::TYPE::CELLCORNERS, {
                {"CORNER", HexahedraLayer::RenderType::CORNER}, 
                {"CORNER_GLYPH", HexahedraLayer::RenderType::CORNER_GLYPH}}
            },
            {AttributeBase::TYPE::CELLFACETS, {{"FACET", HexahedraLayer::RenderType::FACET}}},
            {AttributeBase::TYPE::CELLS, {{"CELL", HexahedraLayer::RenderType::CELL}}}
        };

        PropertyTable("hexahedra_layer_table_attribute", {
            {"Attribute", [&] {
                auto new_attr_path_opt = attribute_combo(l.mesh_path.parent().name(), l.mesh_path.name(), l.attr_path, static_cast<VolumeAttributes&>(l.mesh_path));
                if (new_attr_path_opt.has_value()) l.bind_attribute(new_attr_path_opt.value());
            }},
            {"Render type", [&] {
                if (l.rt != HexahedraLayer::RenderType::PLAIN) {
                    int last_rt = static_cast<int>(l.rt);
                    int new_rt = render_type_combo(render_types_by_attr_type[l.attr_path.kind()], static_cast<int>(l.rt));
                    if (new_rt != -1) {
                        l.rt = static_cast<HexahedraLayer::RenderType>(new_rt);
                        if (l.rt != last_rt)
                            l.reset();
                    }
                }
            }},
            {"Colormap", [&] {
                renderer_ui->colormap_combo();
            }},
            {"Data range", [&] { renderer_ui->data_range_input(); }},
            {"Show range", [&] { 
                renderer_ui->show_range_input(); 
                ImGui::SameLine();
                renderer_ui->auto_range_checkbox();
                ImGui::SameLine();
                
            }},
            {"Texture repeat", [&] { renderer_ui->texture_repeat_input(); }}
        });
    }
}

void SSAOUI::show_parameters(LayerUIMode mode) {
    if (mode == LayerUIMode::BASIC) {
        PropertyTable("ssao_table_basic_parameter", {
            {"Radius", [&] {
                if (l.radius <= 0) { // automatic, set once the scene has geometry
                    ImGui::TextDisabled("auto");
                    return;
                }
                // world units: logarithmic, so that the drag speed follows the scale of the scene
                ImGui::DragFloat("##ssao_radius", &l.radius, l.radius * .01f, 1e-6f, 1e6f, "%.4g", ImGuiSliderFlags_Logarithmic);
                l.radius = std::max(l.radius, 1e-6f);
            }},
            {"Strength", [&] { ImGui::SliderFloat("##ssao_power", &l.power, .25f, 4.f, "%.2f"); }},
        });
    }
    if (mode == LayerUIMode::ADVANCED) {
        PropertyTable("ssao_table_advanced_parameter", {
            {"Falloff", [&] { ImGui::SliderFloat("##ssao_falloff", &l.falloff, .05f, 1.f, "%.2f"); }},
            {"Slices",  [&] { ImGui::SliderInt("##ssao_slices", &l.slice_count, 1, 8); }},
            {"Steps",   [&] { ImGui::SliderInt("##ssao_steps",  &l.step_count,  1, 32); }},
        });
    }
}
