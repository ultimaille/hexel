#include <modes/X/cmd.h>
#include <modes/X/inspect.h>
#include <modes/X/root_mode.h>
#include <modes/X/scene.h>
#include <modes/X/toolbox.h>

#include <core/basic.h>
#include <core/core.h>
#include <core/xcf.h>
#include <algo/hexTmesh.h>
#include <algo/pillowing.h>
#include <algo/shuffle_for_colormap.h>

namespace ModeX{


    


    FeedBack3D Commands::feedback("panic");


    HexDiagnostic& Commands::diagnostic(){ return mode.root_mode.hex_diagnostic; }


    Commands::Commands(AbstractMode& mode, bool backup ) :mode(mode) {
            if (backup) mode.scene().backup();
        }
        static FeedBack3D feedback;


        Commands::~Commands() {
            mode.scene().update_hex();

            Hexahedra& hex = mesh_hexahedra_id;
            auto lock = attr_lock();
            auto block = attr_block();
            construct_T_mesh(hex, block, lock);
            smart_shuffle_cell_attribute(hex, block);


            
            {// check validity and update feedback accordingly
                HexDiagnostic& diag = diagnostic();
                diag.reset().apply(mesh_hexahedra_id);
                if (!diag.verts.empty()) {
                    Hexahedra& hex = mesh_hexahedra_id;
                    if (!feedback.activated()) feedback.activate();
                    {
                        auto& layer = Layers::panic_points();
                        layer.point_renderer.radius_in_pixel = 15;
                        FOR(d, 3) layer.point_renderer.color[d] = d == 0 ? 255 : 0;
                    }
                    if (!diag.edges.empty()){
                        auto& layer = Layers::panic_edges();
                        FOR(d, 3) layer.edge_renderer.color[d] = d == 0 ? 255 : 0;
                    }

                    feedback.begin_mesh_update();
                    std::vector<vec3> pts(diag.verts.size());
                    FOR(i, pts.size())pts[i] = hex.points[diag.verts[i]];
                    feedback.add_points(pts);

                    FOR(e, diag.edges.size() / 2) {
                        std::vector<vec3> edg = { hex.points[diag.verts[diag.edges[2 * e]]], hex.points[diag.verts[diag.edges[2 * e + 1]]] };
                        feedback.add_polyline(edg);
                    }
                    feedback.end_mesh_update();

                }
                else {
                    if (feedback.activated()) feedback.desactivate();
                    //return;
                }
            }


            if (mode.root_mode.hex_diagnostic.error_detected()) Log::info("Hex state is broken");
                                                                                                                                      
            mesh_hexahedra_id.broadcast(Event::UPDATED);
        }







        void Commands::pillow(Hexahedra& hex, CellFacetAttribute<int>& pillow, double c){
            Pillow(hex, pillow).apply(c);
        }


      void Commands::remove_hex_layer(Hexahedra& hex, CellFacetAttribute<bool>& kill_layer){
        PointAttribute<int> map(hex);
        for (auto v : hex.iter_vertices()) map[v] = v;
        std::vector<bool> to_kill(hex.ncells(), false);
        for (auto f : hex.iter_facets()){
            if (!kill_layer[f]) continue;
            to_kill[f.cell()] = true;
            for (auto h : f.iter_halfedges())
                map[h.from()] = h.opposite_f().next().to();
        }
        for (auto v : hex.iter_vertices()) if (map[v] != v && map[map[v]] != map[v]) {
            Log::error("Cannot remove hex layers with Transitivity :(");
            return ;
        }
        hex.disconnect();
        for (auto c : hex.iter_cells()) FOR(lv, 8) hex.vert(c, lv) = map[hex.vert(c, lv)];
        hex.delete_cells(to_kill);
    }


        void Commands::merge_vertices(int source, int target) {
            Hexahedra& hex = mesh_hexahedra_id;
            ToolBox(hex).merge_vertices(source, target);
        }



        struct TMesh3D{
            struct OneBlock{
                bool is_initialized() { return size[0] > 0; }
                int& operator()(int i, int j, int k){ return ref_halfedge[i+size[0]*(j+size[1]*k)]; }
                std::vector<int> ref_halfedge;
                int size[3] = {0,0,0};
            };

            TMesh3D(Hexahedra& hex,CellAttribute<int>& block, PointAttribute<bool>& lock): hex(hex),block_id(block),lock(lock){
                CellCornerAttribute<int> cc("hexorient", static_cast<VolumeAttributes&>(mesh_hexahedra_id), hex,0);
                for (auto h_seed : hex.iter_halfedges()){
                    int cur_block_id = block_id[h_seed.facet().cell()];
                    if (cur_block_id >= blocks.size()) blocks.resize(cur_block_id + 1);
                    if (blocks[cur_block_id].is_initialized()) continue;

                    Volume::Halfedge h[3] = { h_seed, h_seed.prev().opposite_f(), h_seed.opposite_f().next() };
                    if (h[0].facet().opposite().active() && cur_block_id == block_id[h[0].facet().opposite().cell()]) continue;
                    if (h[1].facet().opposite().active() && cur_block_id == block_id[h[1].facet().opposite().cell()]) continue;
                    if (h[2].facet().opposite().active() && cur_block_id == block_id[h[2].facet().opposite().cell()]) continue;

                    plop("new block");

                    std::vector<int>& data = blocks[cur_block_id].ref_halfedge;
                    int* size = blocks[cur_block_id].size;
                    auto cur2 = h_seed;
                    size[2] = 0;
                    while (true){
                        size[2] ++;
                        size[1] = 0;
                        auto cur1 = cur2;
                        while (true){
                            size[1]++;
                            size[0] = 0;
                            auto cur0 = cur1;
                            while (true){
                                data.push_back(cur0);
                                size[0]++;

                                cur0 = cur0.next().opposite_f().opposite_c();
                                if (!cur0.active()) break;
                                if (block_id[cur0.cell()] != cur_block_id) break;
                                cur0 = cur0.opposite_f().next();
                            }
                            cur1 = cur1.next().next().opposite_f().opposite_c();
                            if (!cur1.active()) break;
                            if (block_id[cur1.cell()] != cur_block_id) break;
                            cur1 = cur1.opposite_f();
                        }
                        cur2 = cur2.opposite_f().next().next().opposite_f().opposite_c();
                        if (!cur2.active()) break;
                        if (block_id[cur2.cell()] != cur_block_id) break;
                        //cur2 = cur2.opposite_f();
                    }
                    FOR(d, 3) plop(size[d]);
                    FOR(k, size[2])FOR(j, size[1])FOR(i, size[0]) {
                        cc[hex.halfedge(blocks[cur_block_id](i, j, k)).from_corner()] = 2;
                        cc[hex.halfedge(blocks[cur_block_id](i, j, k)).to_corner()] = 1;
                    }
                }
            }

            void move_vertex(int v, vec3 dest){
                hex.points[v] = dest;
            }
            Hexahedra& hex;
            CellAttribute<int>& block_id;
            PointAttribute<bool>& lock;

            std::vector<OneBlock> blocks;
        };



        void Commands::move_vertex(int moving_vertex, vec3 new_pos){
            PointSet& pts = mesh_points_id;

            Hexahedra& hex = mesh_hexahedra_id;
            auto block = attr_block();
            auto lock = attr_lock();

            lock[moving_vertex] = true;
            //pts[moving_vertex] = new_pos;

            construct_T_mesh(hex, block, lock);
            smart_shuffle_cell_attribute(hex, block);
            TMesh3D tmesh(hex, block, lock);
            tmesh.move_vertex(moving_vertex, new_pos);
        }

        void Commands::create_hex_from_quad(std::vector<vec3>& pts, QuadToHexGeomStrategy geom_strat, QuadToHexTopoStrategy topo_strat) {
            MultiMesh& mm = God::xcf["mesh"];
            Hexahedra& hex = mesh_hexahedra_id;
            auto block = attr_block();
            vec3 hex_pts[8] = {
                pts[0], pts[1], pts[3], pts[2],
                pts[0], pts[1], pts[3], pts[2]
            };

            if (geom_strat == QuadToHexGeomStrategy::OFFSET_PROP_TO_QUAD){
                Quad3 quad(pts[0], pts[1], pts[2], pts[3]);
                vec3 decal = -.2 * std::sqrt(quad.unsigned_area()) * quad.normal();
                FOR(lv, 4) hex_pts[lv] += decal;
            }
            else if (geom_strat == QuadToHexGeomStrategy::RAY_TRACE){
                Quad3 quad(pts[0], pts[1], pts[2], pts[3]);
                vec3 n = -quad.normal();

                double min_decal = .05 * std::sqrt(quad.unsigned_area());
                Triangles& tri = geom_triangles_id;
                FOR(lv, 4) {
                    vec3 dir = n;
                    Inspect::Embedding emb = mode.inspect().get_embedding(hex_pts[lv]);
                    if (emb.dim == 2) {
                        Surface::Facet f(tri, emb.id);
                        dir = Triangle3(f).normal();
                        if (dir * n < 0) dir = -dir;
                    }
                    hex_pts[lv] = ToolBox(tri).next_intersection(hex_pts[lv] + min_decal * dir, dir);
                }
            }
            else{
                Log::error("Strategy is not yet implemented, abort hex creation");
                return;
            }
            int hex_vert[8];
            if (topo_strat == QuadToHexTopoStrategy::NO_MERGE){
                int offset = hex.points.create_points(8);
                FOR(lv, 8) hex_vert[lv] = offset + lv;
            }
            else if (topo_strat == QuadToHexTopoStrategy::AUTO_MERGE){
                // merge vertices clicked by the user
                FOR(lv, 8) {
                    hex_vert[lv] = -1;
                    for (auto v : hex.iter_vertices())
                        if (mode.inspect().on_point(hex_pts[lv], v.pos()))
                            hex_vert[lv] = v;
                    if (hex_vert[lv] == -1)
                        hex_vert[lv] = hex.points.create_points(1);
                }
                // attempt to merge hex facets for an interface a la quad retopo 
                EdgeGraph eg(hex);
                int next_around_quad[4] = { 1,3,0,2 };
                FOR(lh_org, 4){
                    EdgeGraph::Vertex v(eg, hex_vert[lh_org + 4]);
                    int lh_dest = next_around_quad[lh_org];
                    for (auto e : v.iter_edges()){
                        if (e.to() != hex_vert[lh_dest + 4]) continue;
                        Volume::Halfedge h = eg.halfedge_from_edge(e);
                        if (!h.active()) continue;
                        if (h.facet().opposite().active()) continue;
                        hex_vert[lh_org] = h.prev().from();
                        hex_vert[lh_dest] = h.next().to();
                    }
                }
            }
            else{
                Log::error("Strategy is not yet implemented, abort hex creation");
                return;
            }

            int c = hex.create_cells(1);
            block[c] = c;
            FOR(lv, 8) hex.vert(c, lv) = hex_vert[lv];
            FOR(lv, 8) hex.points[hex_vert[lv]] = hex_pts[lv];
        }
        void Commands::extend_mesh_from_face(int f_id){
            MultiMesh& mm = God::xcf["mesh"];
            Hexahedra& hex = mesh_hexahedra_id;
            CellAttribute<int> block_id("block_id", mm.hexahedra[""].attributes, mm.hexahedra[""].mesh);

            Volume::Facet f(hex, f_id);
            // create an hex
            vec3 n = Quad3(f).normal();
            double scale = std::sqrt(Quad3(f).unsigned_area());
            int hex_vert[8];
            hex_vert[0] = f.vertex(0);
            hex_vert[1] = f.vertex(1);
            hex_vert[2] = f.vertex(3);
            hex_vert[3] = f.vertex(2);
            int offset = hex.points.create_points(4);
            FOR(lv, 4) {
                hex_vert[4 + lv] = offset + lv;
                hex.points[offset + lv] = hex.points[hex_vert[lv]] + scale * n;
            }

            int new_cell = hex.create_cells(1);
            block_id[new_cell] = new_cell;
            FOR(lv, 8) hex.vert(new_cell, lv) = hex_vert[lv];
            hex.connect();

            // try to connect the other faces of the hex
            bool no_more_possible_face_connection = false;
            while (!no_more_possible_face_connection){
                no_more_possible_face_connection = true;
                Volume::Cell c(hex, new_cell);
                for (auto f : c.iter_facets()){
                    if (!f.opposite().active()) continue;
                    for (auto h : f.iter_halfedges()){
                        Volume::Halfedge it = h.opposite_f();
                        if (it.facet().opposite().active()) continue;//  face is already connected
                        int nn = 0;
                        while (it.active()) {
                            it = it.opposite_f().opposite_c();
                            nn++;
                        }
                        if (nn == 4){
                            no_more_possible_face_connection = false;
                            it = h;
                            FOR(i, 3) it = it.opposite_c().opposite_f();
                            int to_merge[2][2] = {
                                { h.opposite_f().next().to(),it.prev().from() },
                                { h.opposite_f().prev().from(),it.next().to() }
                            };
                            FOR(i, 2) ToolBoxHexahedra(hex).merge_vertices(to_merge[i][0], to_merge[i][1]);
                        }
                    }
                }
                hex.connect();
            }
        }

        void Commands::kill_hexes(std::vector<bool>& to_kill){
            Hexahedra& hex = mesh_hexahedra_id;
            hex.disconnect();
            hex.delete_cells(to_kill);
        }

};