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



#define WORKING_DIR std::string("C:\\NICOTMP\\tmp\\")

std::string ModeX::RootMode::default_working_directory("C:\\NICOTMP\\tmp\\");
std::string ModeX::RootMode::default_project_directory("C:\\NICOTMP\\tmp\\");
std::string ModeX::RootMode::default_CAD_file = std::string(TEST_INPUT_DIR) + "B1.geogram";


namespace ModeX{


    void RootMode::import_new_project_from_CAD(std::string filename){
        const std::filesystem::path project_dir{ project_directory };
        std::filesystem::create_directory(project_dir);

        BBox3 bbox;
        {   // import the CAD
            MultiMesh mm;
            mm.load_geogram(filename, false);
            FOR(v, mm.pointset.size()) bbox.add(mm.pointset[v]);

            PointAttribute<int> touch_lock("anchor", mm.pointset_attributes, mm.pointset, 0);


            if (mm.polylines.empty()) mm.polylines.try_emplace("");
            auto& pl = mm.polylines[""];
            pl.attributes.points.clear();


            std::vector<int> gmsh_import_feature(pl.mesh.nedges());
            {
                EdgeAttribute<int> region("region", pl.attributes, pl.mesh);
                for (auto e : pl.mesh.iter_edges()) gmsh_import_feature[e] = region[e];
            }
            pl.attributes.edges.clear();
            EdgeAttribute<int> feat_id("feature_id", pl.attributes, pl.mesh);
            for (auto e : pl.mesh.iter_edges()) feat_id[e] = gmsh_import_feature[e];

            {// create opposite edges
                pl.mesh.disconnect();
                int nedges = pl.mesh.nedges();
                pl.mesh.create_edges(pl.mesh.nedges());
                FOR(e, nedges){
                    FOR(lv, 2)pl.mesh.vert(e + nedges, lv) = pl.mesh.vert(e, 1 - lv);
                    feat_id[e + nedges] = feat_id[e];
                }
            }
            pl.mesh.connect();
            for (auto v : pl.mesh.iter_vertices()) for (auto e0 : v.iter_edges())for (auto e1 : v.iter_edges())
                if (feat_id[e0] != feat_id[e1]) touch_lock[v] = 1;


            if (mm.triangles.empty()) mm.triangles.try_emplace("");
            auto& tri = mm.triangles[""];
            tri.attributes.points.clear();
            tri.attributes.corners.clear();
            tri.attributes.facets.clear();
            FacetAttribute<int> region("region_id", tri.attributes, tri.mesh);
            for (auto f : tri.mesh.iter_facets()) region[f] = f;

            mm.quads.clear(); mm.polygons.clear(); mm.hexahedra.clear(); mm.pyramids.clear(); mm.wedges.clear();
            mm.save_to_path((project_dir / "geom").string(), true);
        }

        { // create an empty mesh
            MultiMesh mm;
            mm.hexahedra.try_emplace("");
            CellAttribute<int> block_id("block", mm.hexahedra[""].attributes, mm.hexahedra[""].mesh);

            Hexahedra& hex = mm.hexahedra[""].mesh;
            mm.pointset.create_points(12);
            hex.create_cells(2);
            FOR(k, 3)FOR(j, 2)FOR(i, 2)
                mm.pointset[i + 2 * j + 4 * k] = bbox.min + vec3(i * bbox.size()[0], j * bbox.size()[1], k * bbox.size()[2] / 2.);
            FOR(v, 8) hex.vert(0, v) = v;
            FOR(v, 8) hex.vert(1, v) = 4 + v;
            FOR(c, 2) block_id[c] = c;

            mm.save_to_path((project_dir / "mesh").string(), true);
        }
    }

    void RootMode::update(){
        //static auto t = std::chrono::high_resolution_clock::now();
        //auto nt = std::chrono::high_resolution_clock::now();
        //if (hex_state == RootMode::ALL_OK)
        //    God::context.render_target.background_color = vec4(0, 0, 0, 1.);
        //else {
        //    double oscillation = 1.2 + std::cos(double(duration_cast<std::chrono::milliseconds>(nt - t).count()) / 50.);
        //    oscillation *= .3;
        //    if (hex_state == RootMode::TOPO_OK)
        //        God::context.render_target.background_color = .4 * vec4(.5 * oscillation, .5 * oscillation, 0, 1);
        //    else if (hex_state == RootMode::GEOM_OK)
        //        God::context.render_target.background_color = .4 * vec4(.5 * oscillation, .1 * oscillation, 0, 1);
        //    else
        //        God::context.render_target.background_color = .4 * vec4(oscillation, 0, 0, 1);
        //}
        God::context.render_target.background_color = vec4(0, 0, 0, 1.);
        sub_mode().update();
    }

    void RootMode::define_gui(){

        ImGui::Begin("ModeX", nullptr);
        if (ImGui::Button("UNDO")) scene().undo();
        ImGui::SameLine();
        if (ImGui::Button("SAVE"))  scene().save_project(project_directory+"/");
        ImGui::SameLine();


        if (ImGui::Button("Load/Import From CAD")) ImGui::OpenPopup("load_CAD_file");
        if (FilePopup("load_CAD_file", std::filesystem::path(CAD_file).parent_path().string(), CAD_file, { ".geogram",".meshb",".mesh" }))
            if (!CAD_file.empty()) {
                //scene().reset_xcf();
                project_directory = working_directory + std::filesystem::path(CAD_file).stem().string();
                if (!std::filesystem::exists(project_directory)){
                    Log::info(project_directory + " doesn't exist, need to import file " + CAD_file);
                    std::filesystem::create_directory(project_directory);
                    import_new_project_from_CAD(CAD_file);
                }
                Log::info("Loading project " + CAD_file);
                scene().load_project(project_directory);


                desactivate();
                active_mode_id = 1;
                sub_mode_basic_edit.activate();
            }

        ImGui::Separator();






        const int nmaxsubmode = 10;
        static std::vector<std::string> mode_names;
        if (mode_names.empty()) for (auto m : sub_modes)mode_names.push_back(m->name());
        um_assert(mode_names.size() < nmaxsubmode);
        const char* str[nmaxsubmode] = { NULL };
        FOR(i, mode_names.size())str[i] = mode_names[i].c_str();

        int nv_active_mode_id = active_mode_id;
        if (ImGui::Combo("SubMode", &nv_active_mode_id, str, mode_names.size())){
            sub_mode().desactivate();
            active_mode_id = nv_active_mode_id;
            scene().restore_default_scene_rendering();
            sub_mode().activate();
        }
        ImGui_help("Choose the current submode\n" "hopefully you can go there");
        sub_mode().define_gui();
        ImGui::End();
    }

    void RootMode::handle(Event event) {
        Mode::handle(event);
        sub_mode().handle(event);                                                  
    };
    
    RootMode::RootMode() :sub_mode_start(*this), sub_mode_basic_edit(*this), sub_mode_split(*this), sub_mode_pillow(*this), sub_mode_feature(*this) {
        working_directory = default_working_directory;
        project_directory = default_project_directory;
        CAD_file = default_CAD_file;
        undo_stack_size = 5;
        active_mode_id = 0;
        picker.reset();
        sub_modes.push_back(&sub_mode_start);
        sub_modes.push_back(&sub_mode_basic_edit);
        sub_modes.push_back(&sub_mode_split);
        sub_modes.push_back(&sub_mode_pillow);
        sub_modes.push_back(&sub_mode_feature);

        if (1){
            project_directory = WORKING_DIR + "B0.step";
            active_mode_id = 1;
            scene().load_project(project_directory);
            sub_mode().activate();
        }
        else
            active_mode_id = 0;
    }
}