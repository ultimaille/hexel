#pragma once
#include <cfloat>
#include <functional>
#include <optional>
#include <string>
#include <tuple>
#include <vector>
#include <imgui.h>
#include <ultimaille/all.h>

#include <core/path.h>
#include <layers/basic_renderers.h>
#include <layers/hexahedra_layer.h>
#include <layers/pointset_layer.h>
#include <layers/polyline_layer.h>
#include <layers/triangle_layer.h>
#include <layers/ssao.h>

using namespace UM;

static void DrawThinSection(const char *id, bool &section_open, const std::function<void()> &draw_content) {
    ImGui::PushID(id);

    const float thickness = 3.0f;
    const float hit_height = 10.0f;
    const float width = ImGui::GetContentRegionAvail().x;

    ImVec2 pos = ImGui::GetCursorScreenPos();
    ImGui::InvisibleButton("##toggle", ImVec2(width, hit_height));

    if (ImGui::IsItemClicked())
        section_open = !section_open;

    const bool hovered = ImGui::IsItemHovered();
    const ImU32 col = ImGui::GetColorU32(hovered ? ImGuiCol_SeparatorHovered : ImGuiCol_Separator);

    const float center_y = pos.y + hit_height * 0.5f;
    ImGui::GetWindowDrawList()->AddRectFilled(
        ImVec2(pos.x, center_y - thickness * 0.5f),
        ImVec2(pos.x + width, center_y + thickness * 0.5f),
        col);

    if (section_open && draw_content)
        draw_content();

    ImGui::PopID();
}

static void DrawThinSection2(const char *id, const char *label, bool &section_open,
                     const std::function<void()> &draw_content) {
    ImGui::PushID(id);

    const float thickness = 3.0f;
    const float hit_height = 10.0f;
    const float label_scale = 0.75f;
    const float label_padding = 4.0f;
    const float width = ImGui::GetContentRegionAvail().x;

    ImVec2 pos = ImGui::GetCursorScreenPos();
    ImGui::InvisibleButton("##toggle", ImVec2(width, hit_height));

    if (ImGui::IsItemClicked())
        section_open = !section_open;

    const bool hovered = ImGui::IsItemHovered();
    const ImU32 bar_col = ImGui::GetColorU32(hovered ? ImGuiCol_SeparatorHovered : ImGuiCol_Separator);
    const float center_y = pos.y + hit_height * 0.5f;

    ImDrawList *dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(ImVec2(pos.x, center_y - thickness * 0.5f),
                      ImVec2(pos.x + width, center_y + thickness * 0.5f),
                      bar_col);

    // Small label sitting on the bar, with a background so the bar doesn't show through.
    ImFont *font = ImGui::GetFont();
    const float font_size = ImGui::GetFontSize() * label_scale;
    const ImVec2 text_size = font->CalcTextSizeA(font_size, FLT_MAX, 0.0f, label);
    const ImVec2 text_pos(pos.x + label_padding, center_y - text_size.y * 0.5f);

    const ImU32 bg_col = ImGui::GetColorU32(ImGuiCol_WindowBg);
    const ImU32 text_col = ImGui::GetColorU32(ImGuiCol_Text);
    dl->AddRectFilled(ImVec2(text_pos.x - label_padding * 0.5f, text_pos.y - 1.0f),
                      ImVec2(text_pos.x + text_size.x + label_padding * 0.5f, text_pos.y + text_size.y + 1.0f),
                      bg_col);
    dl->AddText(font, font_size, text_pos, text_col, label);

    if (section_open && draw_content)
        draw_content();

    ImGui::PopID();
}

struct ButtonPalette { ImVec4 base, hovered, active; };

static ButtonPalette GetPalette(std::string type) {
    if (type == "none") 
        return { ImVec4(0.50f, 0.50f, 0.50f, 1.0f),
            ImVec4(0.62f, 0.62f, 0.62f, 1.0f),
            ImVec4(0.38f, 0.38f, 0.38f, 1.0f) }; // gray

    if (type == "points") 
        return { ImVec4(0.20f, 0.45f, 0.90f, 1.0f),
            ImVec4(0.30f, 0.55f, 1.00f, 1.0f),
            ImVec4(0.15f, 0.35f, 0.75f, 1.0f) }; // blue

    if (type == "corners") 
        return { ImVec4(0.95f, 0.55f, 0.15f, 1.0f),
            ImVec4(1.00f, 0.65f, 0.25f, 1.0f),
            ImVec4(0.80f, 0.45f, 0.10f, 1.0f) }; // orange

    if (type == "edges")   
        return { ImVec4(1.00f, 1.00f, 0.00f, 1.0f),
            ImVec4(1.00f, 1.00f, 0.35f, 1.0f),
            ImVec4(0.80f, 0.80f, 0.00f, 1.0f) }; // yellow

    if (type == "facets")  
        return { ImVec4(0.20f, 0.70f, 0.20f, 1.0f),
            ImVec4(0.30f, 0.80f, 0.30f, 1.0f),
            ImVec4(0.15f, 0.60f, 0.15f, 1.0f) }; // green

    if (type == "cells")   
        return { ImVec4(1.00f, 1.00f, 1.00f, 1.0f),
            ImVec4(0.92f, 0.92f, 0.92f, 1.0f),
            ImVec4(0.80f, 0.80f, 0.80f, 1.0f) }; // white
    return {};
}



struct AttrItem {
    AttributePath id;
    std::string key;    // unique: section + name
    std::string label;  // display text
    ImVec4 color;
};

template <typename Containers>
static void AddItems(std::vector<AttrItem> &items, Containers &containers,
                     const char *section, MultiMeshPath::AttributeCollection attributes_path) {
    for (const auto& [name, container] : containers) {
        items.push_back({
            attributes_path[name],
            std::string(section) + "/" + name,
            std::string(section) + ": " + name,
            GetPalette(section).base   // same color key ColoredButton uses
        });
    }
}

static std::optional<AttributePath> DrawAttributeCombo(const std::vector<AttrItem> &items, AttributePath &current_id) {
    static ImGuiTextFilter filter;
    std::optional<AttributePath> sel_attr_path;

    const AttrItem *current = nullptr;
    for (const auto &it : items)
        if (it.id == current_id) { current = &it; break; }

    const bool has_current = current != nullptr;
    if (has_current)
        ImGui::PushStyleColor(ImGuiCol_Text, current->color);
        const bool open = ImGui::BeginCombo("##attr_combo", has_current ? current->label.c_str() : "Select attribute...");

    if (has_current)
        ImGui::PopStyleColor();

    if (open) {
        filter.Draw("##attr_filter");
        ImGui::Separator();

        for (const auto &it : items) {
            if (!filter.PassFilter(it.label.c_str()))
                continue;

            ImGui::PushID(it.key.c_str());

            ImGui::ColorButton("##swatch", it.color,
                               ImGuiColorEditFlags_NoTooltip | ImGuiColorEditFlags_NoBorder,
                               ImVec2(12, 12));
            ImGui::SameLine();

            ImGui::PushStyleColor(ImGuiCol_Text, it.color);
            const bool clicked = ImGui::Selectable(it.label.c_str(), it.id == current_id);
            ImGui::PopStyleColor();

            ImGui::PopID();

            if (clicked) {
                current_id = it.id;
                sel_attr_path = it.id;
                ImGui::CloseCurrentPopup();
            }
        }
        ImGui::EndCombo();
    }

    return sel_attr_path;
}

static std::optional<AttributePath> AttributeCombo(std::string mm_name, std::string mesh_name,
                               SurfaceAttributes &attr, AttributePath &current_id) {

    RootPath root;
    auto point_path = root.xcf[mm_name].triangles[mesh_name].attr_points;
    auto corner_path = root.xcf[mm_name].triangles[mesh_name].attr_corners;
    auto facet_path = root.xcf[mm_name].triangles[mesh_name].attr_facets;

    std::vector<AttrItem> items;
    items.push_back({AttributePath{}, "none", "none", GetPalette("none").base});
    AddItems(items, attr.points,  "points",  point_path);
    AddItems(items, attr.corners, "corners", corner_path);
    AddItems(items, attr.facets,  "facets",  facet_path);
    return DrawAttributeCombo(items, current_id);
}

static std::optional<AttributePath> AttributeCombo(std::string mm_name, std::string mesh_name,
                               VolumeAttributes &attr, AttributePath &current_id) {
    
    RootPath root;
    auto point_path = root.xcf[mm_name].hexahedra[mesh_name].attr_points;
    auto corner_path = root.xcf[mm_name].hexahedra[mesh_name].attr_corners;
    auto facet_path = root.xcf[mm_name].hexahedra[mesh_name].attr_facets;
    auto cell_path = root.xcf[mm_name].hexahedra[mesh_name].attr_cells;

    std::vector<AttrItem> items;
    items.push_back({AttributePath{}, "none", "none", GetPalette("none").base});
    AddItems(items, attr.points,       "points",  point_path);
    AddItems(items, attr.cell_corners, "corners", corner_path);
    AddItems(items, attr.cell_facets,  "facets",  facet_path);
    AddItems(items, attr.cells,        "cells",   cell_path);
    return DrawAttributeCombo(items, current_id);
}

static std::optional<AttributePath> AttributeCombo(std::string mm_name, std::string mesh_name,
                               PolyLineAttributes &attr, AttributePath &current_id) {

    RootPath root;
    auto point_path = root.xcf[mm_name].polylines[mesh_name].attr_points;
    auto edge_path = root.xcf[mm_name].polylines[mesh_name].attr_edges;

    std::vector<AttrItem> items;
    items.push_back({AttributePath{}, "none", "none", GetPalette("none").base});
    AddItems(items, attr.points, "points", point_path);
    AddItems(items, attr.edges,  "edges",  edge_path);
    return DrawAttributeCombo(items, current_id);
}

static std::optional<AttributePath> AttributeCombo(std::string mm_name, std::string mesh_name,
                               PointSetAttributes &attr, AttributePath &current_id) {
    RootPath root;
    auto point_path = root.xcf[mm_name].pointset.attr_points;

    std::vector<AttrItem> items;
    items.push_back({AttributePath{}, "none", "none", GetPalette("none").base});
    AddItems(items, attr.points, "points", point_path);
    return DrawAttributeCombo(items, current_id);
}

static void PropertyTable(std::string name, std::vector<std::pair<std::string, std::function<void()>>> rows) {
    if (ImGui::BeginTable(name.c_str(), 2, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
        ImGui::TableSetupColumn("Property", ImGuiTableColumnFlags_WidthFixed, 120.0f);
        ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch);
        for (auto &[row_name, row_f] : rows) {
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(row_name.c_str());
            ImGui::TableSetColumnIndex(1);
            row_f();
        }
        ImGui::EndTable();
    }
}


struct LayerUIBase {
    enum LayerUIMode { BASIC = 1, ADVANCED = 2, ATTRIBUTE = 4 };
    int mode = BASIC;

    protected:

    int render_type_combo(std::vector<std::tuple<std::string, int>> items, int cur_render_type) {
        int has_selected = -1;
        int current_item = cur_render_type;

        std::string label = "";
        for (auto &[l, i] : items) {
            if (current_item == i) {
                label = l;
                break;
            }
        }


        if (ImGui::BeginCombo("##RenderType", label.c_str())) {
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

    template<class RightContent>
    static void labeled_row(const char* label, RightContent&& right_content) {
        ImGui::TableNextRow();

        ImGui::TableSetColumnIndex(0);
        ImGui::TextUnformatted(label);

        ImGui::TableSetColumnIndex(1);
        right_content();
    }

    static void labeled_row2(const char* label) {
        ImGui::TableNextRow();

        ImGui::TableSetColumnIndex(0);
        ImGui::TextUnformatted(label);

        ImGui::TableSetColumnIndex(1);
    }

    template<class DrawRows>
    void draw_property_table(const char *id, DrawRows&& draw_rows) {

        if (!begin_two_column_table(id))
            return;

        draw_rows();

        ImGui::EndTable();
        ImGui::Separator();
    }
    
    static bool begin_two_column_table(const char* id) {
        if (!ImGui::BeginTable(id, 2, ImGuiTableFlags_SizingFixedFit))
            return false;

        ImGui::TableSetupColumn("Label", ImGuiTableColumnFlags_WidthFixed, 120.0f);
        ImGui::TableSetupColumn("Text", ImGuiTableColumnFlags_WidthStretch);
        return true;
    }

    template<class CompactControls>
    void draw_layer_one_line_properties(const std::string& layer_name, Layer &layer, CompactControls&& draw_compact_controls) {
        if (!begin_two_column_table("table_basic"))
            return;

        ImGui::TableNextRow();

        ImGui::TableSetColumnIndex(0);

        ImGui::Checkbox("##cb_visible", &layer.visible);
        ImGui::SameLine();

        if (mode & ADVANCED) {
            if (ImGui::SmallButton("-"))
                mode &= ~ADVANCED;
        } else {
            if (ImGui::SmallButton("+"))
                mode |= ADVANCED;
        }

        ImGui::SameLine();

        ImGui::TextUnformatted(layer_name.c_str());

        ImGui::TableSetColumnIndex(1);

        if (!(mode & ADVANCED)) {
            draw_compact_controls();
        }

        ImGui::EndTable();
    }

    template<class Layer, class Renderer, class RenderTypes>
    void draw_attribute_table(
        const char* table_id,
        Layer& layer,
        Renderer& renderer,
        int plain_render_type,
        const RenderTypes& render_types_by_attr_type
    ) {
        draw_property_table(table_id, [&] {
            labeled_row2("Render type");

            if (static_cast<int>(layer.rt) != plain_render_type) {
                const int last_rt = static_cast<int>(layer.rt);
                const auto& options =
                    render_types_by_attr_type.at(layer.attr_path.kind());
                const int new_rt = render_type_combo(options, last_rt);

                if (new_rt != -1) {
                    layer.rt = static_cast<decltype(layer.rt)>(new_rt);
                    if (new_rt != last_rt)
                        layer.reset();
                }
            }

            labeled_row2("Colormap");
            int texture = static_cast<int>(renderer.colormap);
            ColormapCombo("##combo_colormap", texture);
            renderer.set_colormap(static_cast<Colormap>(texture));

            labeled_row2("Data range");
            ImGui::InputFloat2(
                "Data range##input_data_range",
                renderer.value_range,
                "%.2f",
                ImGuiInputTextFlags_ReadOnly
            );

            labeled_row2("Show range");
            ImGui::InputFloat2(
                "Show range##input_show_range",
                renderer.texture_range
            );
            ImGui::SameLine();

            if (ImGui::Checkbox("##autorange", &renderer.auto_range)) {
                renderer.texture_range[0] = renderer.value_range[0];
                renderer.texture_range[1] = renderer.value_range[1];
            }

            labeled_row2("Repeat");
            if (ImGui::InputInt("Repeat##texture_repeat", &renderer.texture_repeat))
                renderer.texture_repeat =
                    std::clamp(renderer.texture_repeat, 0, 1000000);
        });
    }
};

template<typename T>
struct LayerUI2 : LayerUIBase {
    virtual void draw_ui(const std::string& layer_name, T& layer) = 0;
};

template<>
struct LayerUI2<PointSetLayer> : LayerUIBase {
    
    void draw_ui(const std::string& layer_name, PointSetLayer& layer) {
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
                labeled_row2("Attribute");
                auto new_attr_path_opt = AttributeCombo(
                    layer.mesh_path.parent().name(),
                    layer.mesh_path.name(),
                    static_cast<PointSetAttributes&>(layer.mesh_path),
                    layer.attr_path
                );

                if (new_attr_path_opt.has_value())
                    layer.bind_attribute(new_attr_path_opt.value());


                labeled_row2("Color");
                ImGui::ColorEdit3(
                    "##picker_color",
                    (float*)&r.color,
                    ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel
                );


                labeled_row2("Point size");
                ImGui::PushItemWidth(80.f);
                ImGui::InputInt("##point_size", &r.radius_in_pixel);
                ImGui::PopItemWidth();


                labeled_row2("Mask value");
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
};

template<>
struct LayerUI2<PolyLineLayer> : LayerUIBase {


    void draw_ui(const std::string& layer_name, PolyLineLayer& layer) {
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
                labeled_row2("Attribute");
                auto new_attr_path_opt = AttributeCombo(
                    layer.mesh_path.parent().name(),
                    layer.mesh_path.name(),
                    static_cast<PolyLineAttributes&>(layer.mesh_path),
                    layer.attr_path
                );

                if (new_attr_path_opt.has_value())
                    layer.bind_attribute(new_attr_path_opt.value());

                // Color picker
                labeled_row2("Color");
                ImGui::ColorEdit3(
                    "##picker_color",
                    (float*)&r.color,
                    ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel
                );

                if (layer.rt != PolyLineLayer::RenderType::POINT_SPHERE) {
                    labeled_row2("Scale");
                    ImGui::SameLine();
                    ImGui::SliderFloat("##slider_scale", &layer.edge_renderer.origin_scale, 0.4f, 1.0f, "%.3f", 0);
                }

                // Ambient slider
                labeled_row2("Ambient");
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
};

template<>
struct LayerUI2<TrianglesLayer> : LayerUIBase {


    void draw_ui(const std::string& layer_name, TrianglesLayer& layer) {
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
                labeled_row2("Attribute");
                auto new_attr_path_opt = AttributeCombo(
                    layer.mesh_path.parent().name(),
                    layer.mesh_path.name(),
                    static_cast<SurfaceAttributes&>(layer.mesh_path),
                    layer.attr_path
                );

                if (new_attr_path_opt.has_value())
                    layer.bind_attribute(new_attr_path_opt.value());

                // Color picker
                labeled_row2("Color");
                ImGui::ColorEdit3(
                    "##picker_color",
                    (float*)&r.color,
                    ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel
                );

                // Ambient slider
                labeled_row2("Ambient");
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
                    labeled_row2("Cull mode");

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
};

template<>
struct LayerUI2<HexahedraLayer> : LayerUIBase {


    void draw_ui(const std::string& layer_name, HexahedraLayer& layer) {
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
                labeled_row2("Attribute");
                auto new_attr_path_opt = AttributeCombo(
                    layer.mesh_path.parent().name(),
                    layer.mesh_path.name(),
                    static_cast<VolumeAttributes&>(layer.mesh_path),
                    layer.attr_path
                );

                if (new_attr_path_opt.has_value())
                    layer.bind_attribute(new_attr_path_opt.value());

                // Color picker
                labeled_row2("Color");
                ImGui::ColorEdit3(
                    "##picker_color",
                    (float*)&r.color,
                    ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel
                );

                // Shrink slider
                labeled_row2("Shrink");
                if (ImGui::SliderFloat("##slider_shrink", &layer.shrink, 0.0f, .9f, "%.2f", 0)) {
                    layer.reset();
                }

                // Ambient slider
                labeled_row2("Ambient");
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
                    labeled_row2("Cull mode");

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
};


template<>
struct LayerUI2<SSAO> : LayerUIBase {

    void draw_ui(const std::string& layer_name, SSAO& layer) {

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
                labeled_row2("Radius");
                if (layer.radius <= 0) { // automatic, set once the scene has geometry
                    ImGui::TextDisabled("auto");
                    return;
                }
                // world units: logarithmic, so that the drag speed follows the scale of the scene
                ImGui::DragFloat("##ssao_radius", &layer.radius, layer.radius * .01f, 1e-6f, 1e6f, "%.4g", ImGuiSliderFlags_Logarithmic);
                layer.radius = std::max(layer.radius, 1e-6f);

                // Power slider
                labeled_row2("Power");
                ImGui::SliderFloat("##ssao_power", &layer.power, .25f, 4.f, "%.2f");

                // Falloff slider
                labeled_row2("Falloff");
                ImGui::SliderFloat("##ssao_falloff", &layer.falloff, .05f, 1.f, "%.2f");

                // Slices slider
                labeled_row2("Slices");
                ImGui::SliderInt("##ssao_slices", &layer.slice_count, 1, 8);

                // Steps slider
                labeled_row2("Steps");
                ImGui::SliderInt("##ssao_steps",  &layer.step_count,  1, 32);
            });

        }
    }
};