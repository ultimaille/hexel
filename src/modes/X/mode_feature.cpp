#include <modes/X/mode_feature.h>
#include <modes/X/root_mode.h>

#include <imgui.h>

#include <core/basic.h>
#include <core/core.h>
#include <algo/shuffle_for_colormap.h>

namespace ModeX{


    InteractorFeatureMergeKill::InteractorFeatureMergeKill(SubModeFeature& mode) :mode(mode), InteractorMultiSelector(mode.picker()){};

    void InteractorFeatureMergeKill::exploit_results(int button){
        PolyLine& pl = geom_polyline_id;
        PolyLineAttributes& attr = geom_polyline_id;
        //EdgeAttribute<int> feat_id("feat_id", attr, pl);
        auto feat_id = attr_feature_id();

        auto crossed_edges = primitives(geom_polyline_id, AttributeBase::TYPE::EDGES);
        if (crossed_edges.empty()) return;
        switch (button){
        case 0:
        {//==> split a layer

            if (crossed_edges.size() < 2) return;
            int new_feat_id = feat_id[crossed_edges.front().first];
            std::vector<int> feat2merge;
            auto id_in_feat2merge = [&](int feat){FOR(i, feat2merge.size()) if (feat2merge[i] == feat) return i; return -1; };

            for (auto it : crossed_edges)
                if (id_in_feat2merge(feat_id[it.first]) == -1)
                    feat2merge.push_back(feat_id[it.first]);

            bool has_branch = false;
            DisjointSet ds(feat2merge.size());
            for (auto v : pl.iter_vertices()){
                int nincident = 0;
                for (auto e : v.iter_edges()){
                    int id = id_in_feat2merge(feat_id[e]);
                    if (id != -1) nincident++;
                }
                has_branch = has_branch || nincident > 2;

                for (auto e0 : v.iter_edges()){
                    int id0 = id_in_feat2merge(feat_id[e0]);
                    if (id0 == -1) continue;
                    for (auto e1 : v.iter_edges()){
                        int id1 = id_in_feat2merge(feat_id[e1]);
                        if (id1 == -1) continue;
                        ds.merge(id0, id1);
                    }
                }
            }
            std::vector<int> trash;
            int nconnex_components = ds.get_sets_id(trash);

            if (nconnex_components == 1 && !has_branch) {
                for (auto it : crossed_edges) {
                    int f = feat_id[it.first];
                    for (auto e : pl.iter_edges()) if (feat_id[e] == f) feat_id[e] = new_feat_id;
                }
                smart_shuffle_edge_attribute(pl, feat_id);
                geom_polyline_id.broadcast(Event::UPDATED);
            }

            break;
        }
        case 1:
        {//==> remove a feature
            if (!crossed_edges.empty()){
                std::vector<bool> to_kill(pl.nedges(), false);
                for (auto it : crossed_edges) for (auto e : pl.iter_edges()) to_kill[e] = to_kill[e] || (feat_id[it.first] == feat_id[e]);
                pl.disconnect();
                pl.delete_edges(to_kill);
                pl.connect();
                smart_shuffle_edge_attribute(pl, feat_id);
                geom_polyline_id.broadcast(Event::UPDATED);
            }
        }
        }

    }





    void trace_feature(Triangles& tri, PolyLine& pl, EdgeAttribute<int>& feat_id, int org, int dest){

        std::vector<int> path;
        PointAttribute<double> dist(tri, 1e20);
        for (auto e : pl.iter_edges()) FOR(lv, 2) dist[pl.vert(e, lv)] = -1;
        dist[dest] = 1e20;


        PointAttribute<int> prev(tri, -1);
        auto cmp = [&](int i, int j) {// -1 needs special treatment for getting the first element
            if (i == -1) return true;
            if (j == -1) return false;
            if (dist[i] == dist[j]) return i < j;
            return dist[i] < dist[j];
            };
        std::set<int, decltype(cmp)> heap(cmp);
        dist[org] = 0;
        heap.insert(org);
        while (true) {
            if (heap.empty()) { Log::error("Path does not exist"); return; }
            auto cur = heap.upper_bound(-1);
            Surface::Vertex v(tri, *cur);
            heap.erase(cur);

            if (v == dest) {
                while (v != org) {
                    path.push_back(prev[v]);
                    v = Surface::Halfedge(tri, prev[v]).from();
                }
                break;
            }

            for (auto cir : v.iter_halfedges()) {
                auto opp_v = cir.to();
                double new_dist = dist[v] + (vec3(v) - vec3(opp_v)).norm();

                if (//prev[opp_v] == -1 || 
                    dist[opp_v] > new_dist) {
                    dist[opp_v] = new_dist;
                    prev[opp_v] = cir;
                    heap.insert(opp_v);
                }
            }
        }

        int max_feats = 0;
        for (auto e : pl.iter_edges()) max_feats = std::max(max_feats, feat_id[e]);
        int offset = pl.nedges();
        pl.create_edges(2 * path.size());
        FOR(e, path.size()){
            Surface::Halfedge h(tri, path[e]);
            feat_id[offset + 2 * e] = max_feats + 1;
            feat_id[offset + 2 * e + 1] = max_feats + 1;
            pl.vert(offset + 2 * e, 0) = h.from();
            pl.vert(offset + 2 * e, 1) = h.to();
            pl.vert(offset + 2 * e + 1, 1) = h.from();
            pl.vert(offset + 2 * e + 1, 0) = h.to();
        }
        pl.connect();
    }

    InteractorSplitAddFeature::InteractorSplitAddFeature(SubModeFeature& mode) :mode(mode){}

    void InteractorSplitAddFeature::on_click(int button, vec2 p){
        if (button == 1 && org_vertex != -1) org_vertex = -1;

        Picker& picker = mode.picker();
        for (auto pr : picker.at(p)){
            int v_selected = pr.filtered_primitive_id(geom_points_id, AttributeBase::POINTS);
            if (v_selected != -1){
                PolyLine& pl = geom_polyline_id;
                PolyLineAttributes& attr = geom_polyline_id;
                auto feat_id = attr_feature_id();
                switch (button){
                case 0:
                {// trace feature
                    if (org_vertex == -1) {
                        org_vertex = v_selected;
                        return;
                    }
                    Triangles& tri = geom_triangles_id;
                    trace_feature(tri, pl, feat_id, org_vertex, v_selected);
                    org_vertex = -1;
                    smart_shuffle_edge_attribute(pl, feat_id);
                    geom_polyline_id.broadcast(Event::UPDATED);
                    break;
                }
                case 1:{
                    // split feature
                    DisjointSet ds(pl.nedges());
                    for (auto e : pl.iter_edges()){
                        auto opp = e.opposite();
                        if (opp.active() && feat_id[opp] == feat_id[e]) ds.merge(opp, e);
                    }
                    for (auto v : pl.iter_vertices()) {
                        if (v_selected != v)
                            for (auto e0 : v.iter_edges())for (auto e1 : v.iter_edges()){
                                if (feat_id[e0] == feat_id[e1]) ds.merge(e0, e1);
                            }
                    }
                    std::vector<int> new_feat;
                    ds.get_sets_id(new_feat);
                    for (auto e : pl.iter_edges()) feat_id[e] = new_feat[e];
                    smart_shuffle_edge_attribute(pl, feat_id);
                    geom_polyline_id.broadcast(Event::UPDATED);
                    break;
                }
                }
            }
        }

    }
    void InteractorSplitAddFeature::define_gui(){
        if (org_vertex == -1) return;
        std::string msg = "Origin vertex " + std::to_string(org_vertex) + " selected";
        ImGui::Text(msg.c_str());
        ImGui::Text("Pick a dest vertex to add a feature");
        ImGui::Text("Right pick anywhere to cancel");
    }






    SubModeFeature::SubModeFeature(RootMode& mode)
        : AbstractMode(mode),
        interactor_merge(*this),
        interactor_split(*this){
        interactor_merge.ctrl_must_be_up = true;
        interactor_split.ctrl_must_be_up = true;
        interactor_camera.ctrl_must_be_down = true;
        interactor_layer_selection.ctrl_must_be_down = true;
        interactors.push_back(&interactor_merge);
        interactors.push_back(&interactor_split);
    }
    void SubModeFeature::handle(Event event) {
        AbstractMode::handle(event);
        Mode::handle(event);
    }
    void SubModeFeature::define_gui() {
        interactor_merge.feed_back_gui();
        generate_interactor_gui();
    }

    void SubModeFeature::activate(){
        Log::add("SubModeFeature::activate()");
        Layers::mesh_block().visible = false;
        Layers::mesh_edges().visible = false;
        Layers::mesh_emb().visible = false;
        Layers::mesh_lock().visible = false;
        Layers::geom_points().visible = true;
        Layers::geom_feature().bind_attribute(root.xcf["geom"].polylines[""].attr_edges["feature_id"]);
        Layers::geom_points().point_renderer.radius_in_pixel = 7;
    }
};
