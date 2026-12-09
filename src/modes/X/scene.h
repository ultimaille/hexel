#pragma once
#include <string>
#include <ultimaille/all.h>

#include <core/path.h>
#include <core/picker.h>
#include <layers/hexahedra_layer.h>
#include <layers/pointset_layer.h>
#include <layers/polyline_layer.h>
#include <layers/triangle_layer.h>

namespace ModeX{

    struct RootMode;


    extern MultiMeshPath::Volumes::Volume mesh_hexahedra_id ;
    extern MultiMeshPath::PolyLines::PolyLine mesh_polyline_id;
    extern PointSetPath mesh_points_id ;

    extern MultiMeshPath::Surfaces::Surface geom_triangles_id ;
    extern MultiMeshPath::PolyLines::PolyLine geom_polyline_id;
    extern PointSetPath geom_points_id ;



    extern MultiMeshPath mm_mesh_id;
    extern MultiMeshPath mm_geom_id;



    inline CellAttribute<int> attr_block() {
        return CellAttribute<int>("block", static_cast<VolumeAttributes&>(mesh_hexahedra_id), static_cast<Hexahedra&>(mesh_hexahedra_id),-1);
    }
    inline PointAttribute<bool> attr_lock() {
        return PointAttribute<bool>("lock", static_cast<VolumeAttributes&>(mesh_hexahedra_id), static_cast<Hexahedra&>(mesh_hexahedra_id),false);
    }
    inline CellAttribute<bool> attr_visible_cell(){
        return CellAttribute<bool>("visible", static_cast<VolumeAttributes&>(mesh_hexahedra_id), static_cast<Hexahedra&>(mesh_hexahedra_id),true); 
    }
    inline EdgeAttribute<bool> attr_visible_edge(){
        return EdgeAttribute<bool>("visible", static_cast<PolyLineAttributes&>(mesh_polyline_id), static_cast<PolyLine&>(mesh_polyline_id), true);
    }
    inline PointAttribute<bool> attr_visible_points(){
        return PointAttribute<bool>("visible", static_cast<PointSetAttributes&>(mesh_points_id), static_cast<PointSet&>(mesh_points_id), true);
    }
    inline PointAttribute<int> attr_emb_dim(){
        return PointAttribute<int>("emb_dim", static_cast<PointSetAttributes&>(mesh_points_id), static_cast<PointSet&>(mesh_points_id), -1);
    }
    inline PointAttribute<bool> attr_anchor(){
        return PointAttribute<bool>("anchor", static_cast<PointSetAttributes&>(geom_points_id), static_cast<PointSet&>(geom_points_id), false);
    }

    inline EdgeAttribute<int> attr_feature_id(){
        return EdgeAttribute<int>("feature_id", static_cast<PolyLineAttributes&>(geom_polyline_id), static_cast<PolyLine&>(geom_polyline_id), -1);
    }



    namespace Layers{
        PointSetLayer& geom_points();
        PointSetLayer& geom_anchor();
        PolyLineLayer& geom_feature();
        TrianglesLayer& geom_surface();

        PointSetLayer& mesh_emb();
        HexahedraLayer& mesh_lock();
        HexahedraLayer& mesh_block();
        PolyLineLayer& mesh_edges();


        PointSetLayer& interactor_points();
        PolyLineLayer& interactor_edges();
        TrianglesLayer& interactor_triangles();

        PointSetLayer& panic_points();
        PolyLineLayer& panic_edges();
        TrianglesLayer& panic_triangles();

    };



    struct XCFview{
        XCFview(RootMode& mode) :root_mode(mode){}
        Picker& picker();
        RootMode& root_mode;
    };


    struct Scene : public XCFview{
        Scene(RootMode& mode) : XCFview(mode){}

        // manage import/load/write of project
        void reset_xcf();
        void load_project(std::string directory);
        void save_project(std::string directory);
        bool xcf_is_valid_for_editing();

        // manage undo
        void backup();
        void forget_last_backup();
        void undo();

        void restore_default_scene_rendering();

        Volume::Halfedge hex_halfedge_from_pl_edge_SLOW(int eid); // SLOW => call it at most once per command

        // update coherence constraints
        bool update_hex();
    };
}

