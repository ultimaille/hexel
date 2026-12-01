#pragma once
#include "misc/purgatory.h"
//#include <layers/ssao.h>
//#include <layers/basic_layers.h>
#include "algo.h"
//#include <algo/pillowing.h>
//#include <algo/raster_iterator.h>
//#include <modes/X/generic_mouse_reacts.h>
//#include <modes/X/inspect.h>
#include <core/mode.h>
#include <modes/X/hex_diagnostic.h>
namespace ModeX{

    struct RootMode;



    // access to xcf objects
    MeshPath mesh_hex_id();
    MeshPath mesh_pl_id();
    PointSetPath mesh_pts_id();
    MeshPath geom_tri_id();
    MeshPath geom_edge_id();
    PointSetPath geom_pts_id();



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

