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
    const bool open = ImGui::BeginCombo("##attr_combo",
                                        has_current ? current->label.c_str() : "Select attribute...");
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

struct RendererUI {

    enum RendererUIMode { BASIC, ADVANCED };

    virtual Renderer& renderer() = 0;
    virtual void show_parameters(RendererUIMode mode) = 0;

    bool ambiant_slider();
    bool color_picker();
    bool colormap_combo();
    void data_range_input();
    void show_range_input();
    void auto_range_checkbox();
    void texture_repeat_input();
};

struct PointRendererUI : RendererUI {
    PointRendererUI(PointRenderer &r) : r(r) {}

    void show_parameters(RendererUIMode mode) override;
    Renderer& renderer() override { return static_cast<Renderer&>(r); }

    PointRenderer &r;
};

struct SegmentRendererUI : RendererUI {
    SegmentRendererUI(SegmentRenderer &r) : r(r) {}

    bool line_width_input();

    void show_parameters(RendererUIMode mode) override;
    Renderer& renderer() override { return static_cast<Renderer&>(r); }

    SegmentRenderer &r;
};

struct TriangleRendererUI : RendererUI {
    TriangleRendererUI(TriangleRenderer &r) : r(r) {}

    void show_parameters(RendererUIMode mode) override;
    Renderer& renderer() override { return static_cast<Renderer&>(r); }

    TriangleRenderer &r;
};

struct LayerUI {

    enum LayerUIMode { BASIC, ADVANCED, ATTRIBUTE };

    template<class T>
    std::optional<AttributePath> attribute_combo(std::string mm_name, std::string mesh_name, AttributePath attr_path, T attr);
    int render_type_combo(std::vector<std::tuple<std::string, int>> items, int cur_render_type);

    virtual void show_parameters(LayerUIMode mode) = 0;
};

struct PointSetLayerUI : public LayerUI {
    PointSetLayerUI(PointSetLayer &l) : l(l) {}

    void show_parameters(LayerUIMode mode) override;

    private:
    PointSetLayer &l;
};

struct PolyLineLayerUI : public LayerUI {
    PolyLineLayerUI(PolyLineLayer &l) : l(l) {}

    void show_parameters(LayerUIMode mode) override;

    private:
    PolyLineLayer &l;
};

struct TrianglesLayerUI : public LayerUI {
    TrianglesLayerUI(TrianglesLayer &l) : l(l) {}

    void show_parameters(LayerUIMode mode) override;

    private:
    TrianglesLayer &l;
};

struct HexahedraLayerUI : public LayerUI {
    HexahedraLayerUI(HexahedraLayer &l) : l(l) {}

    void show_parameters(LayerUIMode mode) override;

    private:
    HexahedraLayer &l;
};

struct SSAO;
struct SSAOUI : public LayerUI {
    SSAOUI(SSAO &l) : l(l) {}

    void show_parameters(LayerUIMode mode) override;

    private:
    SSAO &l;
};
