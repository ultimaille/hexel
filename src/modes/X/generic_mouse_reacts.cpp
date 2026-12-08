#include "generic_mouse_reacts.h"
#include <core/all.h>
#include <algo/raster_iterator.h>
#include <modes/X/abstract_mode.h>
#include <modes/X/root_mode.h>
namespace ModeX{
    void InteractorLayerSelection::on_click(int button, vec2 p) {
        if (!key_state_is_OK()) return;
        if (button != 0) return;
        if (!mesh_hexahedra_id.valid()) return;
        Picker& picker = mode.root_mode.picker;
        auto visible_cell = attr_visible_cell();
        auto visible_pts = attr_visible_points();
        auto visible_edge = attr_visible_edge();

        visible_cell.fill(true);
        visible_pts.fill(true);
        visible_edge.fill(true);

        for(auto pr: picker.at(p)){
            int prim = pr.filtered_primitive_id(mesh_hexahedra_id, AttributeBase::TYPE::CELLFACETS);
            if (prim != -1){
                Hexahedra& hex = mesh_hexahedra_id;
                CellFacetAttribute<int> layer_id(hex);
                compute_hex_layer_id(hex, layer_id);

                visible_cell.fill(false);
                for (auto f : hex.iter_facets()) if (layer_id[f] == layer_id[prim])
                    visible_cell[f.cell()] = true;

                PointSet& pts = mesh_points_id;
                for (auto c : hex.iter_cells()) if (visible_cell[c])
                    FOR(lv, 8)visible_pts[c.vertex(lv)] = true;

                PolyLine& pl = mesh_polyline_id;
                for (auto e : pl.iter_edges()) if (visible_pts[e.from()] && visible_pts[e.to()])
                    visible_edge[e] = true;

                mesh_hexahedra_id.broadcast(Event::UPDATED);
                mesh_polyline_id.broadcast(Event::UPDATED);
                mesh_points_id.broadcast(Event::UPDATED);
                return;
            }
        }
        {
            mesh_hexahedra_id.broadcast(Event::UPDATED);
            mesh_polyline_id.broadcast(Event::UPDATED);
            mesh_points_id.broadcast(Event::UPDATED);
            return;
        }
    }

};