#include <modes/X/cmd.h>
#include <modes/X/scene.h>
#include "misc/purgatory.h"
#include <layers/ssao.h>
#include <layers/basic_layers.h>
#include "algo.h"
#include <algo/pillowing.h>
#include <algo/raster_iterator.h>
#include <modes/X/root_mode.h>
#include <modes/X/mode_start.h>
#include <modes/X/mode_layer_split.h>
#include <modes/X/mode_feature.h>
#include <modes/X/mode_basic.h>
#include <modes/X/inspect.h>

namespace ModeX{

    // access to xcf objects
    
    MultiMeshPath::Volumes::Volume mesh_hexahedra_id = root.xcf["mesh"].hexahedra[""];
    MultiMeshPath::PolyLines::PolyLine mesh_polyline_id = root.xcf["mesh"].polylines[""];
    PointSetPath mesh_points_id = root.xcf["mesh"].pointset;

    MultiMeshPath::Surfaces::Surface geom_triangles_id = root.xcf["geom"].triangles[""];
    MultiMeshPath::PolyLines::PolyLine geom_polyline_id = root.xcf["geom"].polylines[""];
    PointSetPath geom_points_id = root.xcf["geom"].pointset;

    MultiMeshPath mm_mesh_id = root.xcf["mesh"];
    MultiMeshPath mm_geom_id = root.xcf["geom"];

    namespace Layers{
        PointSetLayer& geom_points(){ return static_cast<PointSetLayer&>(God::layers["geom_points"]); }
        PointSetLayer& geom_anchor(){ return static_cast<PointSetLayer&>(God::layers["geom_anchor"]); }
        PolyLineLayer& geom_feature(){ return static_cast<PolyLineLayer&> (God::layers["geom_feature"]); }
        TrianglesLayer& geom_surface(){ return static_cast<TrianglesLayer&> (God::layers["geom_surface"]); }

        PointSetLayer& mesh_emb(){ return static_cast<PointSetLayer&> (God::layers["mesh_emb"]); }
        HexahedraLayer& mesh_lock(){ return static_cast<HexahedraLayer&> (God::layers["mesh_lock"]); }
        HexahedraLayer& mesh_block(){ return static_cast<HexahedraLayer&> (God::layers["mesh_block"]); }
        PolyLineLayer& mesh_edges(){ return static_cast<PolyLineLayer&> (God::layers["mesh_edges"]); }

        PointSetLayer& interactor_points(){ return static_cast<PointSetLayer&>(God::layers["interactor_points"]); }
        PolyLineLayer& interactor_edges(){ return static_cast<PolyLineLayer&> (God::layers["interactor_edges"]); }
        TrianglesLayer& interactor_triangles(){ return static_cast<TrianglesLayer&> (God::layers["interactor_triangles"]); }

        PointSetLayer& panic_points(){ return static_cast<PointSetLayer&>(God::layers["panic_points"]); }
        PolyLineLayer& panic_edges(){ return static_cast<PolyLineLayer&> (God::layers["panic_edges"]); }
        TrianglesLayer& panic_triangles(){ return static_cast<TrianglesLayer&> (God::layers["panic_triangles"]); }

    };



    Picker& XCFview::picker(){ return root_mode.picker; }

    Volume::Halfedge Scene::hex_halfedge_from_pl_edge_SLOW(int eid){
        Hexahedra& hex = mesh_hexahedra_id;
        PolyLine& pl = mesh_polyline_id;
        EdgeGraph eg(hex);

        auto ple = pl.edge(eid);
        EdgeGraph::Vertex org(eg, ple.from());
        Volume::Halfedge h = hex.halfedge(-1);
        for (auto e : org.iter_edges()){
            if (e.to() != ple.to()) continue;
            h = eg.halfedge_from_edge(e);
        }
        return h;
    }

    bool Scene::update_hex(){
        Hexahedra& hex = mesh_hexahedra_id;
        PolyLine& pl = mesh_polyline_id;
        pl.disconnect();
        hex.disconnect();
        {//clean_up
            std::vector<bool> to_kill(pl.nedges(), true);
            pl.delete_edges(to_kill);
            hex.delete_isolated_vertices();
        }
        {//generate_edge_graph
            if (!hex.connected()) hex.connect();
            DisjointSet ds(hex.nhalfedges());
            for (auto h : hex.iter_halfedges())
                if (h.facet().opposite().active())
                    ds.merge(h, h.opposite_c().opposite_f());

            std::vector<int> edges_;
            int nedges = ds.get_sets_id(edges_);
            pl.create_edges(nedges);
            for (auto h : hex.iter_halfedges()) {
                int e = edges_[h];
                pl.vert(e, 0) = h.from();
                pl.vert(e, 1) = h.to();
            }
            pl.connect();
        }

        auto visible_cell = attr_visible_cell();


        VolumeAttributes& hex_attr = mesh_hexahedra_id;

        PointSetAttributes& pts_attr = mesh_points_id;
        PointSet& pts = mesh_points_id;
        auto visible_points = attr_visible_points();
        visible_points.fill(true);
        for (auto c : hex.iter_cells()) if (!visible_cell[c])
            FOR(lv, 8)visible_points[c.vertex(lv)] = false;

        for (auto c : hex.iter_cells()) if (visible_cell[c])
            FOR(lv, 8)visible_points[c.vertex(lv)] = true;

        PolyLineAttributes& pl_attr = mesh_polyline_id;



        auto visible_edge = attr_visible_edge();
        visible_edge.fill(false);
        for (auto e : pl.iter_edges()) if (visible_points[e.from()] && visible_points[e.to()])
            visible_edge[e] = true;

        auto emb_dim = attr_emb_dim();
        FOR(v, pts.size()){
            emb_dim[v] = 0;
        }


        mesh_hexahedra_id.broadcast(Event::UPDATED);
        mesh_polyline_id.broadcast(Event::UPDATED);
        mesh_points_id.broadcast(Event::UPDATED);
        return true;
    }

    void Scene::backup(){
        int undo_stack_size = 5;
        root_mode.undo_id++;
        if (root_mode.undo_begin < root_mode.undo_id - root_mode.undo_stack_size){
            root_mode.undo_begin++;
            std::string kill_dir = root_mode.working_directory + "undo" + std::to_string(root_mode.undo_begin);
            std::filesystem::remove_all(kill_dir);
        }

        std::string dir = root_mode.working_directory + "undo" + std::to_string(root_mode.undo_id) + "/";
        std::filesystem::create_directory(dir);
        save_project(dir);
    }

    void Scene::forget_last_backup(){
        if (root_mode.undo_id == root_mode.undo_begin) {
            Log::add("Undo stack is empty, not able to forget");
            return;
        }
        root_mode.undo_id--;
    }
    void Scene::undo(){
        if (root_mode.undo_id == root_mode.undo_begin) {
            Log::add("Undo stack is empty");
            return;
        }
        std::string dir = root_mode.working_directory + "undo" + std::to_string(root_mode.undo_id);


        // delete the actual mesh and geometry, but keep the corresponding rendering layers (by dirty clearing of events)
        if (God::xcf.contains("geom")) God::xcf.kill_multimesh("geom");
        if (God::xcf.contains("mesh")) God::xcf.kill_multimesh("mesh");
        God::events.queue.clear();

        // clear all other multimeshes (feedback and possible user loaded meshes)
        std::vector<std::string> mms;
        for (auto& [key, value] : God::xcf) mms.push_back(key);
        for (auto it : mms) God::xcf.kill_multimesh(it);
        //root.xcf["panic"].pointset.broadcast(Event::KILLED);
        God::events.dispatch();

        reset_xcf();
        God::xcf.load_multimesh(dir + "/geom", true);
        God::xcf.load_multimesh(dir + "/mesh", true);
        root_mode.undo_id--;
        Commands(root_mode.sub_mode(), false);
    }

    bool Scene::xcf_is_valid_for_editing(){
        if (!God::xcf.contains("mesh")) goto reset;
        if (!God::xcf.contains("geom")) goto reset;
        return true;
    reset:
        reset_xcf();
        return false;
    }

    void Scene::restore_default_scene_rendering(){
        if (!xcf_is_valid_for_editing()) return;

        {// rendering of the geom object

            {// geom points are invisible by default to make it easier to pick triangles
                Layers::geom_points().set_default_values();
                Layers::geom_points().visible = false;
                Layers::geom_points().point_renderer.radius_in_pixel = 5;
            }
            {// geom triangles are rendered as plain
                Layers::geom_surface().set_default_values();
                Layers::geom_surface().visible = true;
            }

            {// geom features are rendered by ids 
                Layers::geom_feature().set_default_values();
                Layers::geom_feature().visible = true;
                Layers::geom_feature().bind_attribute(root.xcf["geom"].polylines[""].attr_edges["feature_id"]);
            }

            {
                Layers::geom_anchor().set_default_values();
                Layers::geom_anchor().mask = true;
                Layers::geom_anchor().skip_value = false;
                Layers::geom_anchor().bind_attribute(root.xcf["geom"].pointset.attr_points["anchor"]);
                Layers::geom_anchor().point_renderer.radius_in_pixel = 10;
            }

        }

        {// rendering of the hexahedral mesh
            {// hex points are shown with their lock attribute
                Layers::mesh_lock().visible = true;
                attr_lock();// just create it if does not exists
                

                Layers::mesh_lock().bind_attribute(mesh_hexahedra_id.attr_points["lock"]);
                Layers::mesh_lock().rt = HexahedraLayer::POINT_SPHERE;
                Layers::mesh_lock().point_renderer.radius_in_pixel = 10;
                Layers::mesh_lock().mask = true;
                Layers::mesh_lock().skip_value = 0;
            }

            {// hex points are shown with their emb attribute
                Layers::mesh_emb().visible = true;
                
                Layers::mesh_emb().bind_attribute(mesh_hexahedra_id.attr_points["emb"]);

                {
                    Layers::mesh_emb().point_renderer.radius_in_pixel = 8;
                    glDeleteTextures(1, &Layers::mesh_emb().point_renderer.colormap_texture);
                    Layers::mesh_emb().point_renderer.colormap = Colormap::RAINBOW;
                    Layers::mesh_emb().point_renderer.auto_range = false;
                    Layers::mesh_emb().point_renderer.texture_range[0] = 0;
                    Layers::mesh_emb().point_renderer.texture_range[1] = 2;
                    load_colormap(Layers::mesh_emb().point_renderer.colormap, Layers::mesh_emb().point_renderer.colormap_texture);
                }
            }



            {// hexahedra arr shown with their block id
                Layers::mesh_block().visible = true;
                Layers::mesh_block().bind_attribute(mesh_hexahedra_id.attr_cells["block"]);
                //HexahedraLayer& layer = static_cast<HexahedraLayer&>(God::layers["meshHex"]);
                glDeleteTextures(1, &Layers::mesh_block().tri_renderer.colormap_texture);
                Layers::mesh_block().tri_renderer.colormap = Colormap::COOLWARM;
                load_colormap(Layers::mesh_block().tri_renderer.colormap, Layers::mesh_block().tri_renderer.colormap_texture);
            }

            {// mesh edges are rendered with plain style
                Layers::mesh_edges().visible = true;
            }
        }

        God::layers.groups.find_group_ptr("mesh")->blend_op = Group::BlendOp::AVERAGE;
    }

    // manage import/load/write of project
    void Scene::reset_xcf(){
        std::vector<std::string> mms;
        for (auto& [key, value] : God::xcf) mms.push_back(key);
        for (auto it : mms) God::xcf.kill_multimesh(it);
        God::events.dispatch();
    }
    void Scene::save_project(std::string directory){
        MultiMesh& geommm = God::xcf["geom"];
        geommm.save_to_path(directory + "geom", true);
        MultiMesh& meshmm = God::xcf["mesh"];
        meshmm.save_to_path(directory + "mesh", true);
    }
    void Scene::load_project(std::string directory){
        reset_xcf();
        const std::filesystem::path project_dir{ directory };

        // load the geometry
        {
            God::xcf.load_multimesh((project_dir / "geom").string(), true);
            look_at_pointset(God::xcf["geom"].pointset);

            const std::string group_name = "geom";
            God::layers.groups.add_group(group_name);
            {// point set
                PointSetLayer& layer = God::layers.add<PointSetLayer>("geom_points", group_name);
                layer.init(geom_points_id);
            }
            {
                PointSetLayer& layer = God::layers.add<PointSetLayer>("geom_anchor", group_name);
                layer.init(geom_points_id);
            }
            {
                PolyLineLayer& layer = God::layers.add<PolyLineLayer>("geom_feature", group_name);
                layer.init(geom_polyline_id);
            }
            {
                TrianglesLayer& layer = God::layers.add<TrianglesLayer>("geom_surface", group_name);
                layer.init(geom_triangles_id);
            }
        }

        //load_mm_with_default_layers((project_dir / "mesh").string());
        {
            God::xcf.load_multimesh((project_dir / "mesh").string(), true);
            const std::string group_name = "mesh";
            God::layers.groups.add_group(group_name);

            {// reset edges
                Hexahedra& hex = mesh_hexahedra_id;
                God::xcf["mesh"].polylines.clear();
                God::xcf["mesh"].polylines.try_emplace("");
                PolyLine& pl = God::xcf["mesh"].polylines[""].mesh;
                pl.points = hex.points;

            }
            {
                PointSetLayer& layer = God::layers.add<PointSetLayer>("mesh_emb", group_name);
                layer.init(mesh_points_id);
            }
            {
                PolyLineLayer& layer = God::layers.add<PolyLineLayer>("mesh_edges", group_name);
                layer.init(mesh_polyline_id);
            }
            {
                HexahedraLayer& layer = God::layers.add<HexahedraLayer>("mesh_lock", group_name);
                layer.init(mesh_hexahedra_id);
            }
            {
                HexahedraLayer& layer = God::layers.add<HexahedraLayer>("mesh_block", group_name);
                layer.init(mesh_hexahedra_id);
            }
        }
        update_hex();
        restore_default_scene_rendering();
    }
};