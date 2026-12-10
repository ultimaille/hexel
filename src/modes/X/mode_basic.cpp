#include <modes/X/mode_basic.h>
#include <modes/X/cmd.h>
#include <modes/X/root_mode.h>

#include <imgui.h>

#include <core/core.h>
#include <core/camera.h>
#include <core/window.h>
#include <core/xcf.h>

namespace ModeX{

        BasicInteractor::BasicInteractor(SubModeBasic& mode) : mode(mode), XCFview(mode.root_mode){}
        bool BasicInteractor::is_locked(){ return mode.has_lock != NULL; }
        bool BasicInteractor::have_lock(){ return mode.has_lock == this; }
        void BasicInteractor::get_lock(){ um_assert(!is_locked()); mode.has_lock = this; }
        void BasicInteractor::release_lock(){ um_assert(have_lock()); mode.has_lock = NULL; }




        InteractorMoveVertex::InteractorMoveVertex(SubModeBasic& mode) :BasicInteractor(mode){ moving_vertex = -1; }

        void InteractorMoveVertex::on_press(int button, vec2 p) {
            if (!key_state_is_OK()) return;
            if (button != 0) {
                if (button == 1) for (auto result : picker().at(p)){
                    int picked_vert = result.filtered_primitive_id(mesh_hexahedra_id, AttributeBase::TYPE::POINTS);
                    if (picked_vert == -1) picked_vert = result.filtered_primitive_id(mesh_points_id, AttributeBase::TYPE::POINTS);
                    if (picked_vert != -1) {
                        auto lock = attr_lock();
                        lock[picked_vert] = !lock[picked_vert];
                        Commands(mode, false);
                    }
                }
                mesh_hexahedra_id.broadcast(Event::UPDATED);
            return;
        }
        if (is_locked() && !have_lock()) return;

        for(auto result: picker().at(p)){
            int picked_vert = result.filtered_primitive_id(mesh_points_id, AttributeBase::TYPE::POINTS);
            if (picked_vert == -1) picked_vert = result.filtered_primitive_id(mesh_hexahedra_id, AttributeBase::TYPE::POINTS);
            if (picked_vert != -1) {
                moving_vertex = picked_vert;
                get_lock();
                return;
            }
        }
    }

    void InteractorMoveVertex::on_release(int button, vec2 p) {
        if (!key_state_is_OK()) return;
        if (button != 0) return;
        if (!have_lock()) {
            moving_vertex = -1; 
            return;
        }
        if (moving_vertex == -1) return;
        PointSet& pts = mesh_points_id; 

        {// try to merge the vertex with another one
            int target_vertex = -1;
            for (auto result : picker().at(p)){
                int picked_vert = result.filtered_primitive_id(mesh_points_id, AttributeBase::TYPE::POINTS);
                if (picked_vert != -1) target_vertex = picked_vert;
            }
            if (target_vertex != -1) {
                Commands(mode).merge_vertices(moving_vertex, target_vertex);
                reset();
                return;
            }
        }
        bool new_position_is_found = false;
        vec3 new_pos;
        if (mode.drop_vertices_on_geometry)
        {// try to move the vertex on the geometry
            for (auto result : picker().at(p)){
                int picked_triangle = result.filtered_primitive_id(geom_triangles_id, AttributeBase::TYPE::FACETS);
                if (picked_triangle != -1) {
                    Triangles& tri = geom_triangles_id;
                    Surface::Facet f(tri, picked_triangle);
                    new_pos = Triangle3(f).nearest_point(result.point());
                    new_position_is_found = true;
                }
            }
            if (!new_position_is_found) for (auto result : picker().at(p)){

                int picked_edge = result.filtered_primitive_id(geom_polyline_id, AttributeBase::TYPE::EDGES);
                if (picked_edge != -1) {
                    PolyLine& pl = geom_polyline_id;
                    PolyLine::Edge e(pl, picked_edge);
                    new_pos = Segment3(e).nearest_point(result.point());
                    new_position_is_found = true;
                }
            }
            if (!new_position_is_found) for (auto result : picker().at(p)){

                int picked_point = result.filtered_primitive_id(geom_points_id, AttributeBase::TYPE::POINTS);
                if (picked_point != -1) {
                    PointSet& geom_pts = geom_points_id;
                    new_pos = geom_pts[picked_point];
                    new_position_is_found = true;
                }
            }
        }

        if (!new_position_is_found) {// move paralell to screen if no better solution was found
            PointSet& pts = God::xcf["mesh"].pointset;
            vec3 P = pts[moving_vertex];
            vec3 view_dir = God::camera.pose.forward();

            auto [width, height] = God::context.screen_size();
            vec4 clip_space{ (2.f * p.x) / width - 1.0f, 1.0f - (2.f * p.y) / height, 0, 1.0f };
            vec4 view_space = God::camera.projection_matrix().invert() * clip_space;
            mat4x4 inv_view = God::camera.view_matrix().invert();
            vec4 world_space = inv_view * (view_space / view_space.data[3]);

            new_pos = world_space.xyz() + (view_dir * (P - world_space.xyz())) * view_dir;
        }
        Commands(mode).move_vertex(moving_vertex, new_pos);
        reset();
    }
    void InteractorMoveVertex::generate_gui(){
        if (!have_lock()) return;
        if (moving_vertex == -1) return;
        std::string msg = "InteractorMoveVertex #" + std::to_string(moving_vertex);
        ImGui::Text(msg.c_str());
    }
    void InteractorMoveVertex::reset(){
        moving_vertex = -1;
        release_lock();
    }


    InteractorKillHex::InteractorKillHex(SubModeBasic& mode) :BasicInteractor(mode){}
    void InteractorKillHex::on_click(int button, vec2 p) {
        if (!key_state_is_OK()) return;
        if (button != 1) return;
        if (is_locked()) return;
        for (auto result : picker().at(p)){
            int picked_cell = result.filtered_primitive_id(mesh_hexahedra_id, AttributeBase::TYPE::CELLS);
            if (picked_cell != -1){
                Hexahedra& hex = *(Hexahedra*)mesh_hexahedra_id;
                //VolumeAttributes& attr = *(VolumeAttributes*)mesh_hexahedra_id;
                //CellAttribute<int> block_id("block_id", attr, hex);
                //int block2kill = block_id[picked_cell];
                std::vector<bool> to_kill(hex.ncells(),false);
                to_kill[picked_cell] = true;
                //for (auto c : hex.iter_cells()) to_kill[c] = block_id[c] == block2kill;
                Commands(mode).kill_hexes(to_kill);
            }
        }
    }





    InteractorCreateHex::InteractorCreateHex(SubModeBasic& mode) :BasicInteractor(mode){}
    void InteractorCreateHex::reset(){
        if (have_lock()) release_lock();
        if (pts.empty()) return;
        pts.clear();
        feedback.desactivate();
    }
    void InteractorCreateHex::handle(Event event){
        if (!key_state_is_OK()) return;
        //if (event.who == root.xcf["mesh"].hexahedra[""] && event.what_happened == Event::UPDATED) reset();
        Interactor::handle(event);
    }

    void InteractorCreateHex::update_feedback(){
        
        if (pts.empty()) {
            feedback.desactivate();
            return;
        }
        if (pts.size() == 1) if (!have_lock()) get_lock();
        um_assert(have_lock());
        if (!feedback.activated()) feedback.activate();
        feedback.begin_mesh_update();
        feedback.add_polyline(pts);
        feedback.end_mesh_update();
    }

    void InteractorCreateHex::on_click(int button, vec2 p) {
        if (!key_state_is_OK()) return;
        if (is_locked() && !have_lock()) return;
        if (button != 0) {
            if (!pts.empty()){
                pts.pop_back();
                update_feedback();
                if (pts.empty()) 
                    release_lock();
            }
            return;
        }
        // create an hex from a picked facet... may not be always avalaible (e.g. check group merge fct) 
        if (pts.empty() && !is_locked() && !have_lock())for (auto result : picker().at(p)){
            int picked_facet = result.filtered_primitive_id(mesh_hexahedra_id, AttributeBase::TYPE::CELLFACETS);
            if (picked_facet != -1){
                Commands(mode).extend_mesh_from_face(picked_facet);
                reset();
                return;
            }
        }



        bool picked_a_mesh_vertex = false;
        for (auto result : picker().at(p)){
            int picked_vert = result.filtered_primitive_id(mesh_points_id, AttributeBase::TYPE::POINTS);
            if (picked_vert != -1){
                Hexahedra& hex = mesh_hexahedra_id;
                pts.push_back(hex.points[picked_vert]);
                update_feedback(); 
                picked_a_mesh_vertex = true;
            }
        }


        if (!picked_a_mesh_vertex) for (auto result : picker().at(p)){
            int picked_triangle = result.filtered_primitive_id(geom_triangles_id, AttributeBase::TYPE::FACETS);
            if (picked_triangle != -1){
                Triangles& tri = geom_triangles_id;
                if (pts.size() != 4){
                    vec3 P = Triangle3(Surface::Facet(tri, picked_triangle)).nearest_point(result.point());
                    pts.push_back(P);
                    update_feedback();
                }
            }
            else{
                int picked_edge = result.filtered_primitive_id(geom_polyline_id, AttributeBase::TYPE::EDGES);
                if (picked_edge != -1){
                    PolyLine& pl = geom_polyline_id;
                    if (pts.size() != 4){
                        vec3 P = Segment3(PolyLine::Edge(pl, picked_edge)).nearest_point(result.point());
                        pts.push_back(P);
                        update_feedback();
                    }
                }
                else{
                    int picked_point = result.filtered_primitive_id(geom_points_id, AttributeBase::TYPE::POINTS);
                    if (picked_point != -1){
                        PointSet& ptset = geom_points_id;
                        if (pts.size() != 4){
                            vec3 P = ptset[picked_point];
                            pts.push_back(P);
                            update_feedback();
                        }
                    }
                }
            }
        }
        if (pts.size() == 4){
            Commands(mode).create_hex_from_quad(pts, mode.quad_to_hex_geom_strategy, mode.quad_to_hex_topo_strategy);
            reset();
        }

    }
    void InteractorCreateHex::generate_gui(){
        if (pts.empty()) return;

        std::string msg = "InteractorCreateHex\nSelected vertices:\n";
        for (auto v : pts) msg += "(" + std::to_string(v.x) + "," + std::to_string(v.y) + "," + std::to_string(v.z) + ")\n";
        ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f), msg.c_str());
    }






    SubModeBasic::SubModeBasic(RootMode& mode)
        : AbstractMode(mode), 
        quad_to_hex_geom_strategy(QuadToHexGeomStrategy::RAY_TRACE),
        quad_to_hex_topo_strategy(QuadToHexTopoStrategy::AUTO_MERGE),
        interactor_kill_kex(*this),
        interactor_create_hex(*this),
        interactor_move_vertex(*this){

        interactor_camera.ctrl_must_be_down = true;
        interactor_layer_selection.ctrl_must_be_down = true;

        interactor_kill_kex.ctrl_must_be_up = true;
        interactor_create_hex.ctrl_must_be_up = true;
        interactor_move_vertex.ctrl_must_be_up = true;

        interactors.push_back(&interactor_kill_kex);
        interactors.push_back(&interactor_create_hex);
        interactors.push_back(&interactor_move_vertex);


    }
    void SubModeBasic::handle(Event event) {
        AbstractMode::handle(event);
        Mode::handle(event);
    }
    void SubModeBasic::define_gui() {

        ImGui::Checkbox("Try to land vertices on geometry", &drop_vertices_on_geometry);
        {
            int i = int(quad_to_hex_geom_strategy);
            ImGui::Combo("GeomQuad2Hex", &i, QuadToHexGeomStrategy::names.data(), QuadToHexGeomStrategy::size);
            quad_to_hex_geom_strategy = static_cast<QuadToHexGeomStrategy::Choice>(i);
        }
        {
            int i = int(quad_to_hex_topo_strategy);
            ImGui::Combo("TopoQuad2Hex", &i, QuadToHexTopoStrategy::names.data(), QuadToHexTopoStrategy::size);
            quad_to_hex_topo_strategy = static_cast<QuadToHexTopoStrategy::Choice>(i);
        }
        ImGui::Separator();
        if (has_lock != NULL){
            std::string msg;
            if (has_lock == &interactor_move_vertex)
                ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f), "ACTIVE interactor: MoveVertex");
            if (has_lock == &interactor_create_hex)
                ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f), "ACTIVE interactor: CreateHex");
        }
        generate_interactor_gui();
    }
    void SubModeBasic::activate(){
        Layers::mesh_emb().point_renderer.radius_in_pixel = 20;

    }

};
