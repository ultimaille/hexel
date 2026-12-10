#pragma once
#include <optional>
#include <tuple>
#include <imgui.h>

#include <core/path.h>
#include <layers/hexahedra_layer.h>
#include <layers/pointset_layer.h>
#include <layers/polyline_layer.h>
#include <layers/triangle_layer.h>
#include <layers/ssao.h>

using namespace UM;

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

    static void labeled_row(const char* label) {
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
            labeled_row("Render type");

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

            labeled_row("Colormap");
            int texture = static_cast<int>(renderer.colormap);
            ColormapCombo("##combo_colormap", texture);
            renderer.set_colormap(static_cast<Colormap>(texture));

            labeled_row("Data range");
            ImGui::InputFloat2(
                "Data range##input_data_range",
                renderer.value_range,
                "%.2f",
                ImGuiInputTextFlags_ReadOnly
            );

            labeled_row("Show range");
            ImGui::InputFloat2(
                "Show range##input_show_range",
                renderer.texture_range
            );
            ImGui::SameLine();

            if (ImGui::Checkbox("##autorange", &renderer.auto_range)) {
                renderer.texture_range[0] = renderer.value_range[0];
                renderer.texture_range[1] = renderer.value_range[1];
            }

            labeled_row("Repeat");
            if (ImGui::InputInt("Repeat##texture_repeat", &renderer.texture_repeat))
                renderer.texture_repeat =
                    std::clamp(renderer.texture_repeat, 0, 1000000);
        });
    }
};

template<typename T>
struct LayerUI : LayerUIBase {
    virtual void draw_ui(const std::string& layer_name, T& layer) = 0;
};

template<>
struct LayerUI<PointSetLayer> : LayerUIBase {
    void draw_ui(const std::string& layer_name, PointSetLayer& layer);
};

template<>
struct LayerUI<PolyLineLayer> : LayerUIBase {
    void draw_ui(const std::string& layer_name, PolyLineLayer& layer);
};

template<>
struct LayerUI<TrianglesLayer> : LayerUIBase {
    void draw_ui(const std::string& layer_name, TrianglesLayer& layer);
};

template<>
struct LayerUI<HexahedraLayer> : LayerUIBase {
    void draw_ui(const std::string& layer_name, HexahedraLayer& layer);
};

template<>
struct LayerUI<SSAO> : LayerUIBase {
    void draw_ui(const std::string& layer_name, SSAO& layer);
};