#pragma once
#include <iostream>
#include <ultimaille/all.h>

#include <core/core.h>
#include <core/mode.h>
#include <core/groups.h>
#include <core/layers.h>
#include <layers/basic_layers.h>
#include <core/picker.h>
#include <core/xcf.h>

#include <misc/purgatory.h>

#include <imgui.h>

// -----------------------------------------------
// -----------------------------------------------
// ---------- DEFINE CUSTOM INTERACTORS ----------
// -----------------------------------------------
// -----------------------------------------------

// Shows how to define custom interactors

// Note: interactor should be moved into its own file
struct MyInteractor : public Interactor {
    
    void on_wheel(double v) override {
        std::cout << "delta wheel: " << v << std::endl;
    }

    // When click press & release mouse button
    void on_click(int button, vec2 p) override {
        if (button == 0)
            std::cout << "left click" << std::endl;
        else if (button == 1)
            std::cout << "right click" << std::endl;
        
        std::cout << "at pos: " << p << std::endl;
    }

    // When press mouse button
    void on_press(int button, vec2 p) override {}
    // When release mouse button
    void on_release(int button, vec2 p) override  {}
    // When drag mouse (press & move)
    void on_drag(int button, vec2 a, vec2 b) override {}

    // Capture app events (something, created, updated, deleted)
    virtual void handle(Event event) override {}

    // Note: still used ? don't find any implementation
    // seems drawing is made in mode define_gui...
    virtual void draw_data_gui() override {}
    virtual void generate_gui() override {}


    // Note: must be protected !
    // bool key_state_is_OK();

};

struct PickPointInteractor : public Interactor {


    void on_press(int button, vec2 p) override {
        // Note: here possible to use delegate pattern in order to check key_state_is_ok on Interator
        if (button != 0 || !key_state_is_OK()) return;

        std::cout << "--------" << std::endl;

        // Create picking rendering
        Picker picker;
        // Get results at p coordinates
        auto results = picker.at(p);

        // For all picked render buffer
        for (auto &result : results) {
            // Get picked mesh path
            std::cout << "path:" << result.mesh_path << std::endl;
            // Get raw primitive id
            std::cout << "raw prim:" << result.raw_primitive_id << std::endl;
            // Get picked mesh 3D point
            std::cout << "point:" << result.point() << std::endl;
        }

        // Proposition:
        // I'm happy
    }

};

struct PickFacetInteractor : public Interactor {


    void on_press(int button, vec2 p) override {
        // Note: here possible to use delegate pattern in order to check key_state_is_ok on Interator
        if (button != 0 || !key_state_is_OK()) return;

        std::cout << "--------" << std::endl;

        MeshPath mesh_path = root.xcf["MM"].hexahedra["MM_tri"];

        // Create picking rendering
        Picker picker;
        // Get results at p coordinates
        auto results = picker.at(p);

        // For all picked render buffer
        for (auto &result : results) {
            // Search picking result for a specific mesh / primitive
            int facet_id = result.filtered_primitive_id(mesh_path, AttributeBase::FACETS);
            if (facet_id >= 0) {// When -1, result doesn't concern requested mesh
                std::cout << "facet id: " << facet_id << std::endl;
            }
        }

        // Proposition:
        // I'm happy
    }

};

// ------------------------------------------
// ------------------------------------------
// ---------- DEFINE CUSTOM LAYERS ----------
// ------------------------------------------
// ------------------------------------------

// ------------------------------------------
// ------------------------------------------
// ---------- DEFINE CUSTOM PANELS ----------
// ------------------------------------------
// ------------------------------------------

// ------------------------------------------
// ------------------------------------------
// ---------- DEFINE CUSTOM MODES -----------
// ------------------------------------------
// ------------------------------------------

struct TutoAPIMode : public Mode {

    InteractorTrackBallCamera camera_interactor;
    PickPointInteractor pick_point_interactor;
    PickFacetInteractor pick_facet_interactor;

    TutoAPIMode() {
        camera_interactor.ctrl_must_be_down = true;
        pick_facet_interactor.ctrl_must_be_up = true;


        pick_point_interactor.ctrl_must_be_up = true;
        pick_point_interactor.ctrl_must_be_down = true;

        interactors.push_back(&camera_interactor);
        interactors.push_back(&pick_point_interactor);
        interactors.push_back(&pick_facet_interactor);
    }

    void setup_tri(Triangles &m) {
        m.points.create_points(3);
        m.points[0] = {-0.5,0,0};
        m.points[1] = {0.5,0,0};
        m.points[2] = {0,0.5,0};
        m.create_facets(1);
        m.vert(0, 0) = 0;
        m.vert(0, 1) = 1;
        m.vert(0, 2) = 2;
    }

    // ------------------------------------------
    // ------------------------------------------
    // --------------- ATTRIBUTES ---------------
    // ------------------------------------------
    // ------------------------------------------

    void get_named_attribute(){
        // from the path
        MeshPath hex_id = root.xcf["mesh"].hexahedra[""];
        CellAttribute<int> block_id_from_root("block_id", static_cast<VolumeAttributes&>(hex_id), static_cast<Hexahedra&>(hex_id));

        // directly from god
        auto& hexattr = God::xcf["mesh"].hexahedra[""];
        CellAttribute<int> block_id_from_god("block_id", hexattr.attributes, hexattr.mesh);
    }

    // ------------------------------------------
    // ------------------------------------------
    // ------------------ XCF -------------------
    // ------------------------------------------
    // ------------------------------------------

    // Shows how to load multimesh & its default layers
    void how_to_load_mm_with_default_layers() {
        // Load a multimesh and get default pointset & tri mesh
        MultiMeshPath mm_path = God::xcf.load_multimesh("test-input/B1");
        MultiMesh &mm = mm_path;
        
        // Add group
        const std::string group_name = "B1";
        if (!God::groups.contains(group_name))
            God::groups.add(group_name);

        // Add layers
        auto &ps_layer = God::layers.add_default<PointSet>("B1_ps", group_name, mm_path.pointset);
        ps_layer.set_default_values();

        auto &pl_layer = God::layers.add_default<PolyLine>("B1_pl", group_name, mm_path.polylines[""]);
        pl_layer.set_default_values();

        auto &tri_layer = God::layers.add_default<Triangles>("B1_tri", group_name, mm_path.triangles[""]);
        tri_layer.set_default_values();

        mm.save_to_path("B1.output.mm");

        look_at_pointset(mm_path.pointset);
    }

    // Shows how to load multimesh & some custom layers
    void how_to_load_mm_with_custom_layers() {
        // Load a multimesh and get default pointset & tri mesh
        MultiMeshPath mm_path = God::xcf.load_multimesh("test-input/B1");
        MultiMesh &mm = mm_path;
        
        // Add group
        const std::string group_name = "B1";
        if (!God::groups.contains(group_name))
            God::groups.add(group_name);

        // Add layers
        auto &ps_layer = God::layers.add<PointSetLayer>("B1_ps", group_name, mm_path.pointset);
        ps_layer.set_default_values();

        auto &pl_layer = God::layers.add<PolyLineLayer>("B1_pl", group_name, mm_path.polylines[""]);
        pl_layer.set_default_values();

        auto &tri_layer = God::layers.add<TrianglesLayer>("B1_tri", group_name, mm_path.triangles[""]);
        tri_layer.set_default_values();

        mm.save_to_path("B1.output.mm");

        look_at_pointset(mm_path.pointset);
    }

    // Shows how to create a multimesh in XCF and add meshes to it
    void how_to_create_mm_from_scratch() {
        // Add multimesh
        God::xcf.add("MM");

        // Add mesh to multimesh
        MeshPath tri_path = God::xcf.add_triangles("MM", "MM_tri");

        // Add group
        const std::string group_name = "MM";
        if (!God::groups.contains(group_name))
            God::groups.add(group_name);

        // Add layers
        auto &ps_default_layer = God::layers.add_default<PointSet>("MM_ps", group_name, tri_path.parent().pointset);
        ps_default_layer.set_default_values();

        auto &tri_default_layer = God::layers.add_default<Triangles>("MM_tri", group_name, tri_path);
        tri_default_layer.set_default_values();

        // Add other custom layers...

        // Mesh setup
        Triangles &tri = tri_path;
        setup_tri(tri);

        // Update view
        tri_path.broadcast(EventTypes::UPDATED);

        // Look at mesh
        look_at_pointset(tri.points);
    }

    // Shows how to kill multimesh / mesh
    void how_to_kill_multimesh_mesh() {
        God::xcf.kill_mesh(root.xcf["MM"].triangles["MM_tri"]);
        God::xcf.kill_multimesh("MM");
    }

    // ------------------------------------------
    // ------------------------------------------
    // ------------------ MESH ------------------
    // ------------------------------------------
    // ------------------------------------------

    void how_to_update_mesh() {
        MeshPath tri_path = root.xcf["MM"].triangles["MM_tri"];
        Triangles &tri = tri_path;

        // Move points
        tri.points[0] = {0.4,1,0.2};
        tri.points[1] = {0.23,0.65,0.7};
        tri.points[2] = {0.5,1.,0.9};

        tri_path.broadcast(EventTypes::UPDATED);
    }

    // ------------------------------------------
    // ------------------------------------------
    // --------------- COLLECTIONS --------------
    // ------------------------------------------
    // ------------------------------------------

    void how_to_search_in_registries() {

        // --------- Groups ---------
        // --------------------------

        {
            // Direct access (throw exception if doesn't found)
            auto &group = God::groups["my_group"];
        }
        {
            // Find by name (no value if doesn't found)
            auto group_opt = God::groups.find_by_name("my_group");
            if (group_opt) {
                Group &group = group_opt.value();
                // ...
            }
        }

        // Find all that matches with predicate
        auto groups = God::groups.find_all([](Group &g) { return g.visible == true; });
        for (Group &group : groups) {
            // ...
        }

        {
            // Find first that matches with predicate, if not found no value
            auto group_opt = God::groups.find_first_opt([](auto &g) { return g.visible == true; });
            if (group_opt) {
                Group &group = group_opt.value();
                // ...
            }
        }

        // --------- Layers ---------
        // --------------------------

        {
            // Direct access (throw exception if doesn't found)
            auto &layer = God::layers["my_layer"];
        }

        {
            // Same for layers
            auto layers = God::layers.find_all([](auto &l) { return l.visible == true; });
            for (Layer &layer : layers) {
                // ...
            }
        }
    }

    // ------------------------------------------
    // ------------------------------------------
    // --------------- ISSUES -------------------
    // ------------------------------------------
    // ------------------------------------------

    void issue_recreate_mm() {
        // This issue is due to the event system
        // Because events are dispatched at the end of the frame

        // We have to choose if we want to pass always by event to kill something in cascade
        // or just calling function
        auto create_mm = [](){
            God::xcf.add("MM");
            MeshPath tri_path = God::xcf.add_triangles("MM", "tri");

            if (!God::groups.contains("MM"))
                God::groups.add("MM");

            // Fail here at the second call, 
            // because kill_multimesh request for layers to be killed but
            // event will only dispatch at the end of the frame
            // we trying to create a new layer that still exist
            // God::layers.add<TrianglesLayer>("tri", "MM", tri_path); 

            // Fail here, because, when add_or_replace layer
            // it kill layer, if group is empty => group deleted
            // then after event dispatch it tries to rekill layer
            // and kill group that is empty and doesn't exists anymore
            // just nimp
            God::layers.add_or_replace<TrianglesLayer>("tri", "MM", tri_path);
        };

        create_mm();
        God::xcf.kill_multimesh("MM");
        create_mm();
    }

    void f() {
        
    }


    // ------------------------------------------
    // ------------------------------------------
    // ------------------------------------------
    // ------------------------------------------
    // ------------------------------------------

    void define_gui() {

        if (ImGui::CollapsingHeader("XCF")) {
            if (ImGui::Button("create_mm_from_scratch_example")) {
                how_to_create_mm_from_scratch();
            }

            if (ImGui::Button("kill_multimesh_mesh_example")) {
                how_to_kill_multimesh_mesh();
            }

            if (ImGui::Button("how_to_load_mm_with_default_layers")) {
                how_to_load_mm_with_default_layers();
            }

            if (ImGui::Button("how_to_load_mm_with_custom_layers")) {
                how_to_load_mm_with_custom_layers();
            }

            if (ImGui::Button("how_to_search_in_registries")) {
                how_to_search_in_registries();
            }
        }



        if (ImGui::CollapsingHeader("Mesh")) {
            if (ImGui::Button("update_mesh_example")) {
                how_to_update_mesh();
            }
        }

        if (ImGui::CollapsingHeader("Issues")) {
            if (ImGui::Button("issue_recreate_mm")) {
                issue_recreate_mm();
            }
        }

    }
};