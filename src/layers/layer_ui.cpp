#include "layer_ui.h"

void LayerUI<PointSetLayer>::draw_ui(const std::string& layer_name, PointSetLayer& layer) {
    auto &r = layer.point_renderer;

    // One liner property
    draw_layer_one_line_properties(layer_name, layer, [&] {
        ImGui::ColorEdit3(
            "##picker_color",
            (float*)&r.color,
            ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel
        );
        
        ImGui::SameLine();
        ImGui::PushItemWidth(80.f);
        ImGui::InputInt("##point_size", &r.radius_in_pixel);
        ImGui::PopItemWidth();

        ImGui::SameLine();
        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
        auto new_attr_path_opt = AttributeCombo(
            layer.mesh_path.parent().name(),
            layer.mesh_path.name(),
            static_cast<PointSetAttributes&>(layer.mesh_path),
            layer.attr_path
        );

        if (new_attr_path_opt.has_value())
            layer.bind_attribute(new_attr_path_opt.value());
    });

    // Multi-lines property table
    if (mode & ADVANCED) {
        ImGui::Separator();

        draw_property_table("table_advanced", [&] {
            labeled_row("Attribute");
            auto new_attr_path_opt = AttributeCombo(
                layer.mesh_path.parent().name(),
                layer.mesh_path.name(),
                static_cast<PointSetAttributes&>(layer.mesh_path),
                layer.attr_path
            );

            if (new_attr_path_opt.has_value())
                layer.bind_attribute(new_attr_path_opt.value());


            labeled_row("Color");
            ImGui::ColorEdit3(
                "##picker_color",
                (float*)&r.color,
                ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel
            );


            labeled_row("Point size");
            ImGui::PushItemWidth(80.f);
            ImGui::InputInt("##point_size", &r.radius_in_pixel);
            ImGui::PopItemWidth();


            labeled_row("Mask value");
            if (ImGui::Checkbox("##cb_mask_value", &layer.mask))
                layer.update();

            if (layer.mask) {
                ImGui::SameLine();
                if (ImGui::InputInt("##input_mask_value", &layer.skip_value))
                    layer.update();
            }
        });
    }

    if (mode & ATTRIBUTE) {

        static const std::map<AttributeBase::TYPE, std::vector<std::tuple<std::string, int>>> render_types_by_attr_type {
            {AttributeBase::TYPE::POINTS, {
                {"POINT", PointSetLayer::RenderType::ATTRIBUTE_SPHERE}
            }}
        };

        draw_attribute_table(
            "table_attribute",
            layer,
            r,
            static_cast<int>(TrianglesLayer::RenderType::PLAIN),
            render_types_by_attr_type
        );

    }

    // Switch mode to Attribute if selected
    if (layer.attr_path.valid())
        mode |= ATTRIBUTE;
    else
        mode &= ~ATTRIBUTE;

}

void LayerUI<PolyLineLayer>::draw_ui(const std::string& layer_name, PolyLineLayer& layer) {
    // Get current renderer
    Renderer& r = (layer.rt == PolyLineLayer::RenderType::POINT_SPHERE)
        ? static_cast<Renderer&>(layer.point_renderer)
        : static_cast<Renderer&>(layer.edge_renderer);

    // One liner property
    draw_layer_one_line_properties(layer_name, layer, [&] {

        // Color picker
        ImGui::ColorEdit3(
            "##picker_color",
            (float*)&r.color,
            ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel
        );

        // Attribute combo
        ImGui::SameLine();
        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
        auto new_attr_path_opt = AttributeCombo(
            layer.mesh_path.parent().name(),
            layer.mesh_path.name(),
            static_cast<PolyLineAttributes&>(layer.mesh_path),
            layer.attr_path
        );

        if (new_attr_path_opt.has_value())
            layer.bind_attribute(new_attr_path_opt.value());
    });

    // --- ADVANCED MODE ---
    // ---------------------
    if (mode & ADVANCED) {
        ImGui::Separator();

        draw_property_table("table_advanced", [&] {

            // Attribute combo
            labeled_row("Attribute");
            auto new_attr_path_opt = AttributeCombo(
                layer.mesh_path.parent().name(),
                layer.mesh_path.name(),
                static_cast<PolyLineAttributes&>(layer.mesh_path),
                layer.attr_path
            );

            if (new_attr_path_opt.has_value())
                layer.bind_attribute(new_attr_path_opt.value());

            // Color picker
            labeled_row("Color");
            ImGui::ColorEdit3(
                "##picker_color",
                (float*)&r.color,
                ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel
            );

            if (layer.rt != PolyLineLayer::RenderType::POINT_SPHERE) {
                labeled_row("Scale");
                ImGui::SameLine();
                ImGui::SliderFloat("##slider_scale", &layer.edge_renderer.origin_scale, 0.4f, 1.0f, "%.3f", 0);
            }

            // Ambient slider
            labeled_row("Ambient");
            ImGui::SliderFloat(
                "##slider_ambient",
                &r.ambient_prop,
                0.0f,
                1.0f,
                "%.3f",
                0
            );
            r.ambient_prop = std::clamp(r.ambient_prop, 0.f, 1.f);

        });

    }

    if (mode & ATTRIBUTE) {

        static const std::map<AttributeBase::TYPE, std::vector<std::tuple<std::string, int>>> render_types_by_attr_type {
            {AttributeBase::TYPE::POINTS, {
                {"POINT", PolyLineLayer::RenderType::POINT}, 
                {"POINT_SPHERE", PolyLineLayer::RenderType::POINT_SPHERE}}
            },
            {AttributeBase::TYPE::EDGES, {
                {"EDGE", PolyLineLayer::RenderType::EDGE}, 
                {"EDGE_REPEAT", PolyLineLayer::RenderType::EDGE_REPEAT}}
            }
        };

        draw_attribute_table(
            "table_attribute",
            layer,
            r,
            static_cast<int>(PolyLineLayer::RenderType::PLAIN),
            render_types_by_attr_type
        );
    }

    // Switch mode to Attribute if selected
    if (layer.attr_path.valid())
        mode |= ATTRIBUTE;
    else
        mode &= ~ATTRIBUTE;
}

void LayerUI<TrianglesLayer>::draw_ui(const std::string& layer_name, TrianglesLayer& layer) {
    // Get current renderer
    Renderer& r = (layer.rt == TrianglesLayer::RenderType::POINT_SPHERE)
        ? static_cast<Renderer&>(layer.point_renderer)
        : static_cast<Renderer&>(layer.tri_renderer);

    // One liner property
    draw_layer_one_line_properties(layer_name, layer, [&] {

        // Color picker
        ImGui::ColorEdit3(
            "##picker_color",
            (float*)&r.color,
            ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel
        );

        // Attribute combo
        ImGui::SameLine();
        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
        auto new_attr_path_opt = AttributeCombo(
            layer.mesh_path.parent().name(),
            layer.mesh_path.name(),
            static_cast<SurfaceAttributes&>(layer.mesh_path),
            layer.attr_path
        );

        if (new_attr_path_opt.has_value())
            layer.bind_attribute(new_attr_path_opt.value());
    });

    // --- ADVANCED MODE ---
    // ---------------------
    if (mode & ADVANCED) {
        ImGui::Separator();

        draw_property_table("table_advanced", [&] {

            // Attribute combo
            labeled_row("Attribute");
            auto new_attr_path_opt = AttributeCombo(
                layer.mesh_path.parent().name(),
                layer.mesh_path.name(),
                static_cast<SurfaceAttributes&>(layer.mesh_path),
                layer.attr_path
            );

            if (new_attr_path_opt.has_value())
                layer.bind_attribute(new_attr_path_opt.value());

            // Color picker
            labeled_row("Color");
            ImGui::ColorEdit3(
                "##picker_color",
                (float*)&r.color,
                ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel
            );

            // Ambient slider
            labeled_row("Ambient");
            ImGui::SliderFloat(
                "##slider_ambient",
                &r.ambient_prop,
                0.0f,
                1.0f,
                "%.3f",
                0
            );
            r.ambient_prop = std::clamp(r.ambient_prop, 0.f, 1.f);

            // Cull mode combo
            if (layer.rt != TrianglesLayer::RenderType::POINT_SPHERE) {
                labeled_row("Cull mode");

                auto& tr = layer.tri_renderer;
                static const char* cull_modes[] = {"NONE", "BACK", "FRONT"};
                const char* current_mode = cull_modes[tr.cull_mode];

                if (ImGui::BeginCombo(
                        current_mode,
                        current_mode,
                        ImGuiComboFlags_NoPreview
                    )) {
                    for (int n = 0; n < 3; ++n) {
                        const bool is_selected = (tr.cull_mode == n);

                        if (ImGui::Selectable(cull_modes[n], is_selected))
                            tr.cull_mode = n;

                        if (is_selected)
                            ImGui::SetItemDefaultFocus();
                    }
                    ImGui::EndCombo();
                }
            }
        });

    }

    if (mode & ATTRIBUTE) {

        static const std::map<AttributeBase::TYPE, std::vector<std::tuple<std::string, int>>> render_types_by_attr_type {
            {AttributeBase::TYPE::POINTS, {
                {"POINT", TrianglesLayer::RenderType::POINT},
                {"POINT_SPHERE", TrianglesLayer::RenderType::POINT_SPHERE}
            }},
            {AttributeBase::TYPE::CORNERS, {
                {"CORNER", TrianglesLayer::RenderType::CORNER},
                {"CORNER_GLYPH", TrianglesLayer::RenderType::CORNER_GLYPH},
                {"HALFEDGE_GLYPH", TrianglesLayer::RenderType::HALFEDGE_GLYPH}
            }},
            {AttributeBase::TYPE::FACETS, {
                {"FACET", TrianglesLayer::RenderType::FACET}
            }}
        };

        draw_attribute_table(
            "table_attribute",
            layer,
            r,
            static_cast<int>(TrianglesLayer::RenderType::PLAIN),
            render_types_by_attr_type
        );
    }

    // Switch mode to Attribute if selected
    if (layer.attr_path.valid())
        mode |= ATTRIBUTE;
    else
        mode &= ~ATTRIBUTE;
}

void LayerUI<HexahedraLayer>::draw_ui(const std::string& layer_name, HexahedraLayer& layer) {
    // Get current renderer
    Renderer& r = (layer.rt == HexahedraLayer::RenderType::POINT_SPHERE)
        ? static_cast<Renderer&>(layer.point_renderer)
        : static_cast<Renderer&>(layer.tri_renderer);

    // One liner property
    draw_layer_one_line_properties(layer_name, layer, [&] {

        // Color picker
        ImGui::ColorEdit3(
            "##picker_color",
            (float*)&r.color,
            ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel
        );

        // Shrink slider
        ImGui::SameLine();
        // ImGui::PushItemWidth(80.f);
        float prev_shrink = layer.shrink;
        if (ImGui::SliderFloat("##slider_shrink", &layer.shrink, 0.0f, .9f, "%.2f", 0) && layer.shrink != prev_shrink) {
            layer.reset();
        }
        // ImGui::PopItemWidth();

        // Attribute combo
        ImGui::SameLine();
        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
        auto new_attr_path_opt = AttributeCombo(
            layer.mesh_path.parent().name(),
            layer.mesh_path.name(),
            static_cast<VolumeAttributes&>(layer.mesh_path),
            layer.attr_path
        );

        if (new_attr_path_opt.has_value())
            layer.bind_attribute(new_attr_path_opt.value());
    });

    // --- ADVANCED MODE ---
    // ---------------------
    if (mode & ADVANCED) {
        ImGui::Separator();

        draw_property_table("table_advanced", [&] {

            // Attribute combo
            labeled_row("Attribute");
            auto new_attr_path_opt = AttributeCombo(
                layer.mesh_path.parent().name(),
                layer.mesh_path.name(),
                static_cast<VolumeAttributes&>(layer.mesh_path),
                layer.attr_path
            );

            if (new_attr_path_opt.has_value())
                layer.bind_attribute(new_attr_path_opt.value());

            // Color picker
            labeled_row("Color");
            ImGui::ColorEdit3(
                "##picker_color",
                (float*)&r.color,
                ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel
            );

            // Shrink slider
            labeled_row("Shrink");
            if (ImGui::SliderFloat("##slider_shrink", &layer.shrink, 0.0f, .9f, "%.2f", 0)) {
                layer.reset();
            }

            // Ambient slider
            labeled_row("Ambient");
            ImGui::SliderFloat(
                "##slider_ambient",
                &r.ambient_prop,
                0.0f,
                1.0f,
                "%.3f",
                0
            );
            r.ambient_prop = std::clamp(r.ambient_prop, 0.f, 1.f);

            // Cull mode combo
            if (layer.rt != HexahedraLayer::RenderType::POINT_SPHERE) {
                labeled_row("Cull mode");

                auto& tr = layer.tri_renderer;
                static const char* cull_modes[] = {"NONE", "BACK", "FRONT"};
                const char* current_mode = cull_modes[tr.cull_mode];

                if (ImGui::BeginCombo(
                        current_mode,
                        current_mode,
                        ImGuiComboFlags_NoPreview
                    )) {
                    for (int n = 0; n < 3; ++n) {
                        const bool is_selected = (tr.cull_mode == n);

                        if (ImGui::Selectable(cull_modes[n], is_selected))
                            tr.cull_mode = n;

                        if (is_selected)
                            ImGui::SetItemDefaultFocus();
                    }
                    ImGui::EndCombo();
                }
            }
        });

    }

    if (mode & ATTRIBUTE) {

        static const std::map<AttributeBase::TYPE, std::vector<std::tuple<std::string, int>>> render_types_by_attr_type {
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

        draw_attribute_table(
            "table_attribute",
            layer,
            r,
            static_cast<int>(HexahedraLayer::RenderType::PLAIN),
            render_types_by_attr_type
        );
    }

    // Switch mode to Attribute if selected
    if (layer.attr_path.valid())
        mode |= ATTRIBUTE;
    else
        mode &= ~ATTRIBUTE;
}

void LayerUI<SSAO>::draw_ui(const std::string& layer_name, SSAO& layer) {

    // One liner property
    draw_layer_one_line_properties(layer_name, layer, [&] {

        // Radius drag
        if (layer.radius <= 0) { // automatic, set once the scene has geometry
            ImGui::TextDisabled("auto");
            return;
        }
        // world units: logarithmic, so that the drag speed follows the scale of the scene
        ImGui::SameLine();
        ImGui::PushItemWidth(80.f);
        ImGui::DragFloat("Radius##ssao_radius", &layer.radius, layer.radius * .01f, 1e-6f, 1e6f, "%.4g", ImGuiSliderFlags_Logarithmic);
        ImGui::PopItemWidth();
        layer.radius = std::max(layer.radius, 1e-6f);

        // Power slider
        ImGui::SameLine();
        ImGui::PushItemWidth(80.f);
        ImGui::SliderFloat("Power##ssao_power", &layer.power, .25f, 4.f, "%.2f");
        ImGui::PopItemWidth();
    });

    // --- ADVANCED MODE ---
    // ---------------------
    if (mode & ADVANCED) {
        ImGui::Separator();

        draw_property_table("table_advanced", [&] {

            // Radius drag
            labeled_row("Radius");
            if (layer.radius <= 0) { // automatic, set once the scene has geometry
                ImGui::TextDisabled("auto");
                return;
            }
            // world units: logarithmic, so that the drag speed follows the scale of the scene
            ImGui::DragFloat("##ssao_radius", &layer.radius, layer.radius * .01f, 1e-6f, 1e6f, "%.4g", ImGuiSliderFlags_Logarithmic);
            layer.radius = std::max(layer.radius, 1e-6f);

            // Power slider
            labeled_row("Power");
            ImGui::SliderFloat("##ssao_power", &layer.power, .25f, 4.f, "%.2f");

            // Falloff slider
            labeled_row("Falloff");
            ImGui::SliderFloat("##ssao_falloff", &layer.falloff, .05f, 1.f, "%.2f");

            // Slices slider
            labeled_row("Slices");
            ImGui::SliderInt("##ssao_slices", &layer.slice_count, 1, 8);

            // Steps slider
            labeled_row("Steps");
            ImGui::SliderInt("##ssao_steps",  &layer.step_count,  1, 32);
        });

    }
}