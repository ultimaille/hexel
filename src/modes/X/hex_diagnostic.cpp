#include <modes/X/hex_diagnostic.h>
#include <modes/X/toolbox.h>
#include <core/basic.h>

namespace ModeX{


#define CHECKPOINT(argument_name)  void HexDiagnostic::argument_name##_test_impl(Hexahedra& hex)

    CHECKPOINT(geom_corner_det_positive){
        for (auto c : hex.iter_corners()){
            Volume::Halfedge h = c.halfedge();
            Tetrahedron tet(h.from().pos(), h.to().pos(), h.opposite_f().next().to(), h.prev().from().pos());
            if (tet.volume() < 0) {
                geom_corner_det_positive = FAIL;
                int off_v = verts.size();
                verts.push_back(h.from());
                verts.push_back(h.to());
                verts.push_back(h.opposite_f().next().to());
                verts.push_back(h.prev().from());
                FOR(lv0, 4) FOR(lv1, lv0) {
                    edges.push_back(off_v + lv0);
                    edges.push_back(off_v + lv1);
                }
            }
        }
    }

    CHECKPOINT(geom_edge_det_positive){
        for (auto h : hex.iter_halfedges()){
            Volume::Halfedge opp = h.opposite_f();
            if (opp > h) continue;
            Tetrahedron tet(
                h.from().pos(), .5 * (h.next().to().pos() + h.prev().from().pos()),
                opp.from().pos(), .5 * (opp.next().to().pos() + opp.prev().from().pos())
            );
            if (tet.volume() < 0) {
                geom_edge_det_positive = FAIL;
                int off_v = verts.size();
                verts.push_back(h.from());
                verts.push_back(h.to());
                edges.push_back(off_v);
                edges.push_back(off_v + 1);
            }
        }
    }


    CHECKPOINT(topo_hex_pair){
        if (!ToolBox(hex).validate_topo(verts, true))
            topo_hex_pair = FAIL;
    }

    CHECKPOINT(topo_no_3_connected_faces){
        PointAttribute<int> v2c(hex, -1);
        CellCornerAttribute<int> c2c(hex, -1);
        for (auto c : hex.iter_corners()) {
            c2c[c] = v2c[c.vertex()];
            v2c[c.vertex()] = c;
        }

        for (auto c : hex.iter_corners()) {
            Volume::Corner cir(hex, v2c[c.vertex()]);
            while (cir.active()){
                if (c == cir) {
                    cir = c2c[cir];
                    continue;
                }
                std::vector<int> shared_vertices;
                FOR(lv_c, 8)FOR(lv_cir, 8)
                    if (hex.vert(c.cell(), lv_c) == hex.vert(cir.cell(), lv_cir))
                        shared_vertices.push_back(hex.vert(c.cell(), lv_c));
                if (shared_vertices.size() == 3){
                    topo_no_3_connected_faces = FAIL;
                    for (int v : shared_vertices) verts.push_back(v);
                }
                cir = c2c[cir];
            }
        }
    }

    CHECKPOINT(topo_edge_manifoldness){
        EdgeGraph eg(hex);
        for (auto e : eg.iter_edges()) if (!e.opposite().active()){
            verts.push_back(e.from());
            verts.push_back(e.to());
            topo_edge_manifoldness = FAIL;
        }
    }

#undef CHECKPOINT

};