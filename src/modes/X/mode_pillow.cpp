#include <modes/X/mode_pillow.h>
#include <modes/X/algo.h>
#include <modes/X/cmd.h>
#include <modes/X/root_mode.h>
#include <modes/X/SATgpt.h>
#include <algo/toolbox.h>

#include <imgui.h>

#include <core/basic.h>
#include <core/core.h>

namespace ModeX{



    bool seeds_to_pillow(Hexahedra& hex, std::vector<int> seeds, Volume::FacetAttribute<bool>& to_pillow){
        // compute layers
        CellFacetAttribute<int> layer_id(hex);
        compute_hex_layer_id(hex, layer_id);

        // set to -1 layerid without seed
        CellFacetAttribute<bool> wall(hex, false);
        for (auto f : hex.iter_facets())
            for (int s : seeds)
                wall[f] = wall[f] || (layer_id[s] == layer_id[f]);


        // compute charts
        EdgeGraph eg(hex);
        EdgeAttribute<bool> cut(eg, false);
        for (auto e : eg.iter_edges()){
            std::set<int> adj;
            {
                auto h = eg.halfedge_from_edge(e);
                for (auto cir : h.iter_CCW_around_edge()){
                    auto f = cir.facet();
                    if (wall[f]) adj.insert(layer_id[f]);
                }
            }
            {
                auto h = eg.halfedge_from_edge(e.opposite());
                for (auto cir : h.iter_CCW_around_edge()){
                    auto f = cir.facet();
                    if (wall[f]) adj.insert(layer_id[f]);
                }
            }
            if (adj.size() > 1) {
                cut[e] = true;
                cut[e.opposite()] = true;
            }
        }

        CellFacetAttribute<int> chart(hex,-1);
        DisjointSet ds(hex.nfacets());
        for (auto h : hex.iter_halfedges()){
            auto opp = h.opposite_c();
            if (!opp.active()) continue;
            if (cut[eg.edge_from_halfedge(h)]) continue;
            ds.merge(h.opposite_f().facet(), opp.opposite_f().facet());
        }
        ds.get_sets_id(chart.ptr->data);
        for (auto f : hex.iter_facets())
            if (!wall[f]) chart[f] = -1;

        // compress charts id
        int ncharts = 0;
        {
            std::map<int, int> old2new;
            for (auto f : hex.iter_facets())  {
                if (chart[f] == -1) continue;
                if (old2new.contains(chart[f])) continue; 
                //int n = old2new.size();
                old2new[chart[f]] = ncharts;
                ncharts++;
            }
            for (auto f : hex.iter_facets())
                if (chart[f] != -1) chart[f] = old2new[chart[f]];
        }

        write_by_extension("C:\\NICOTMP\\glo.geogram", hex, { {"chart", chart }});

        {// find a solution
            SATgpt::Solver solver(ncharts);
            
            // seeds must be pillowed
            for (int s : seeds) solver.force(chart[s], true);

            // no opposite
            for (auto f : hex.iter_facets()) {
                int cf = chart[f];
                if (cf == -1) continue;
                if (!f.opposite().active()) continue;
                int copp = chart[f.opposite()];
                if (copp != -1) {
                    solver.add_or(
                        {
                          SATgpt::Term{ SATgpt::Literal{ cf, false },SATgpt::Literal{ copp, false } },
                          SATgpt::Term{ SATgpt::Literal{ cf, true },SATgpt::Literal{ copp, false } },
                          SATgpt::Term{ SATgpt::Literal{ cf, false },SATgpt::Literal{ copp, true } }
                        }
                    );
                }
            }
            for (auto e : eg.iter_edges()){
                std::vector<int> cw_charts;
                std::vector<int> ccw_charts;
                std::vector<int> all_charts;
                bool on_border = false;
                for (auto h : eg.halfedge_from_edge(e).iter_CCW_around_edge()){
                    on_border = on_border || !h.facet().opposite().active();
                    int nc = chart[h.facet()];
                    if (nc != -1) {
                        ToolBox(ccw_charts).insert_elt(nc);
                        ToolBox(all_charts).insert_elt(nc);
                    }
                    auto opp = h.opposite_f();
                    if (!opp.active()) continue;
                    int nopp = chart[opp.facet()];
                    if (nopp != -1) {
                        ToolBox(cw_charts).insert_elt(nopp);
                        ToolBox(all_charts).insert_elt(nopp);
                    }
                }


                if (all_charts.size() < 2) continue;
                
                    std::vector<SATgpt::Term> expr;
                    // the edge is crossed by a chart: exactly 1 facet of each orientation    

                    for (int i : cw_charts)for (int j : ccw_charts){
                        if (i == j) continue;
                        SATgpt::Term term;
                        term.push_back(SATgpt::Literal{ i, true });
                        term.push_back(SATgpt::Literal{ j, true });
                        for (int k : all_charts) if (i != k && j != k)
                            term.push_back(SATgpt::Literal{ k, false });

                        expr.push_back(term);
                    }

                    // the edge is not crossed at all
                    {
                        SATgpt::Term term;
                        for (int i : all_charts)
                            term.push_back(SATgpt::Literal{ i, false });
                        expr.push_back(term);
                    }

                    // the edge is on border and crossed exactly once
                    if (on_border){
                        for (int i : all_charts) {
                            SATgpt::Term term;
                            term.push_back(SATgpt::Literal{ i, true });
                            for (int k : all_charts) if (k != i)
                                term.push_back(SATgpt::Literal{ k, false });
                            expr.push_back(term);
                        }
                    }
                    if (!expr.empty()) {
                        //SATgpt::show_term(expr);
                        solver.add_or(expr);
                    }
            }


            // get the result
            if (solver.solve()) {
                for (auto f : hex.iter_facets()) 
                    if (chart[f]!=-1 && solver.value(chart[f])) 
                        to_pillow[f] = true;
                return true;
            }
            else {
                std::cerr << "We didn't find a valid pillowing with the given set of constraints.\n";
                return false;
            }
        }
        return true;
    }





    InteractorPillow::InteractorPillow(SubModePillow& mode) :mode(mode),XCFview(mode.root_mode){
        feedback.merge_on_next_activation = false;
    }
    void InteractorPillow::reset(){
        seed_hex_facets.clear();
        feedback.desactivate();
    }
    void InteractorPillow::handle(Event event){
        if (event.who == root.xcf["mesh"].hexahedra[""] && event.what_happened == Event::UPDATED) reset();
        Interactor::handle(event);
    }

    void InteractorPillow::update_feedback(){
        Hexahedra & hex= mesh_hexahedra_id;
        if (seed_hex_facets.empty()) {
            feedback.desactivate();
            return;
        }
        if (!feedback.activated()) feedback.activate();
        feedback.begin_mesh_update();
        for (int fid : seed_hex_facets){
            auto f = hex.facet(fid);
            {
                std::vector<vec3> verts = { f.vertex(0).pos(), f.vertex(1).pos(), f.vertex(2).pos(), f.vertex(3).pos() , f.vertex(0).pos() };
                feedback.add_polyline(verts);
            }
        }

        Volume::FacetAttribute<bool> to_pillow(hex,false);
        if (seeds_to_pillow(hex, seed_hex_facets, to_pillow)){
            for (auto f : hex.iter_facets()) if(to_pillow[f]){
                feedback.add_tri({ f.vertex(0).pos(), f.vertex(1).pos(), f.vertex(2).pos() });
                feedback.add_tri({ f.vertex(0).pos(), f.vertex(2).pos(), f.vertex(3).pos() });
            }
        }


        feedback.end_mesh_update();
    }

    void InteractorPillow::on_click(int button, vec2 p) {
        if (!key_state_is_OK()) return;
        if (button == 1) { 
            bool unselect = false;
            for (auto result : picker().at(p)){
                int picked_facet = result.filtered_primitive_id(mesh_hexahedra_id, AttributeBase::TYPE::CELLFACETS);
                if (picked_facet != -1){
                    if (ToolBox(seed_hex_facets).remove_elt(picked_facet)){
                        update_feedback();
                            unselect = true;
                    }
                }
            }
            if (!unselect)reset();
            return; 
        }

        // check for non manifold edges
        if (seed_hex_facets.empty()){
            Hexahedra& hex = mesh_hexahedra_id;
            HexDiagnostic diag;
            diag.skip_geom_corner_det_positive().skip_geom_edge_det_positive().skip_topo_hex_pair().skip_topo_no_3_connected_faces();
            diag.apply(hex);
            if (diag.topo_edge_manifoldness != HexDiagnostic::PASS) {
                Log::error("Cannot split with non manifold edges"); 
                return;
            }
        }

        for (auto result : picker().at(p)){
            int picked_facet = result.filtered_primitive_id(mesh_hexahedra_id, AttributeBase::TYPE::CELLFACETS);
            if (picked_facet != -1)
                seed_hex_facets.push_back(picked_facet);
        }
        update_feedback();
    }
    void InteractorPillow::generate_gui(){
        std::string msg = "Seed facets id: ";
        for (int seed : seed_hex_facets)
            msg += std::to_string(seed) + " , ";
        ImGui::Text(msg.c_str());
    }






    SubModePillow::SubModePillow(RootMode& mode): AbstractMode(mode), interactor_pillow(*this){
        interactor_camera.ctrl_must_be_down = true;
        interactor_layer_selection.ctrl_must_be_down = true;
        interactor_pillow.ctrl_must_be_up = true;

        interactors.push_back(&interactor_pillow);
    }
    void SubModePillow::handle(Event event) {
        AbstractMode::handle(event);
        Mode::handle(event);
    }
    void SubModePillow::define_gui() {

        ImGui::Text("Pillow GUI");
        
        if (ImGui::Button(label("Pillow !", "pillow"))){
            Hexahedra& hex = mesh_hexahedra_id;
            CellFacetAttribute<int> pillow(hex, 0);
            CellFacetAttribute<bool> to_pillow(hex, 0);
            if (seeds_to_pillow(hex, interactor_pillow.seed_hex_facets, to_pillow)){
                for (auto f : hex.iter_facets()) 
                    if (to_pillow[f]) pillow[f] = 1;
                Commands(*this).pillow(hex, pillow, .5);
                interactor_pillow.reset();
            }
        }

        generate_interactor_gui();
    }

    void SubModePillow::activate(){
        Layers::geom_anchor().visible = false;
        Layers::geom_feature().visible = false;
        Layers::geom_points().visible = false;
        Layers::geom_surface().visible = false;
        Layers::mesh_edges().visible = false;
        Layers::mesh_lock().visible = false;
        Layers::mesh_emb().visible = false;
        Layers::mesh_block().shrink = .3;
    }
};
