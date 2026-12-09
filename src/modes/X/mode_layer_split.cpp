#include <modes/X/mode_layer_split.h>
#include <modes/X/algo.h>
#include <modes/X/cmd.h>
#include <modes/X/root_mode.h>

#include <core/basic.h>

namespace ModeX{


    InteractorSplitLayer::InteractorSplitLayer(SubModeSplit& mode) :mode(mode), InteractorMultiSelector(mode.picker()){};

    void InteractorSplitLayer::exploit_results(int button){
        Log::add("need to actually split the stuff");
            auto crossed_edges = primitives(mesh_polyline_id,AttributeBase::TYPE::EDGES );

            PolyLine& pl = mesh_polyline_id;
            Hexahedra& hex = mesh_hexahedra_id;

            HexDiagnostic diag;
            diag.skip_geom_corner_det_positive().skip_geom_edge_det_positive().skip_topo_hex_pair().skip_topo_no_3_connected_faces();
            diag.apply(hex);
            if (diag.topo_edge_manifoldness != HexDiagnostic::PASS) {
                Log::error("Cannot split with non manifold edges"); return;
            }

            if (crossed_edges.empty()) return;

            int prim = crossed_edges.front().first;
            vec3 I = crossed_edges.front().second;
            vec3 P[2];
            FOR(i, 2) P[i] = pl.points[pl.vert(prim, i)];
            double c = (P[1] - P[0]) * (I - P[0]) / (P[1] - P[0]).norm2();

            switch(button){
            case 0:
            {
                c = std::clamp(c, .1, .9);
                CellFacetAttribute<int> layer_id(hex);
                compute_hex_layer_id(hex, layer_id);


                Volume::Halfedge h = mode.scene().hex_halfedge_from_pl_edge_SLOW(prim);
                um_assert(h.active());
                int selected_layer = layer_id[h.prev().opposite_f().facet()];

                CellFacetAttribute<int> pillow(hex, 0);
                for (auto f : hex.iter_facets())
                    if (selected_layer == layer_id[f])
                        pillow[f] = 1;

                CellAttribute<int> block_id("block_id", mesh_hexahedra_id, hex, -1);
                Commands(mode).pillow(hex, pillow, 1. - c);
                //for (auto f : hex.iter_facets()){
                //    auto opp = f.opposite();
                //    if (pillow[f]) block_id[opp.cell()] = block_id[f.cell()];
                //}
                break;
            }
            case 1:
            {
                
                CellFacetAttribute<int> layer_id(hex);
                compute_hex_layer_id(hex, layer_id);
                Volume::Halfedge h = mode.scene().hex_halfedge_from_pl_edge_SLOW(prim);
                //auto h = hex_halfedge_from_edge(prim);
                if (c > .5) h = h.opposite_f();
                int selected_layer = layer_id[h.prev().opposite_f().facet()];
                CellFacetAttribute<bool> kill_layer(hex, false);
                for (auto f : hex.iter_facets())
                    if (selected_layer == layer_id[f])
                        kill_layer[f] = true;

                Commands(mode).remove_hex_layer(hex, kill_layer);

            }
            }

    }



    SubModeSplit::SubModeSplit(RootMode& mode)
        : AbstractMode(mode),
        interactor_split(*this){
        interactor_split.ctrl_must_be_up = true;
        interactor_camera.ctrl_must_be_down = true;
        interactor_layer_selection.ctrl_must_be_down = true;

        interactors.push_back(&interactor_split);
    }
    void SubModeSplit::handle(Event event) {
        AbstractMode::handle(event);
        Mode::handle(event);
    }
    void SubModeSplit::define_gui() {
        interactor_split.feed_back_gui();
        generate_interactor_gui();
    }
};
