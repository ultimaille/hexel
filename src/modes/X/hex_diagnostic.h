#pragma once
#include "misc/purgatory.h"
#include "algo.h"
#include <core/mode.h>
namespace ModeX{

    struct RootMode;




#define CHECKPOINT(argument_name)                                            \
    public:                                                                  \
    CheckPointState argument_name = NEED_CHECK;                              \
    HexDiagnostic& skip_##argument_name(){                                   \
        argument_name = IDK;                                                 \
        return *this;                                                        \
    };                                                                       \
private:                                                                     \
    void argument_name##_test(Hexahedra& hex){                               \
        if (argument_name != NEED_CHECK)  return;                            \
        argument_name = PASS;                                                \
        argument_name##_test_impl(hex);                                      \
    }                                                                        \
    void argument_name##_test_impl(Hexahedra& hex)


    


    struct HexDiagnostic{
        enum CheckPointState{ NEED_CHECK, PASS, FAIL, IDK };

        //=> START: code to update to add/remove tests 
        CHECKPOINT(geom_corner_det_positive);
        CHECKPOINT(geom_edge_det_positive);
        CHECKPOINT(topo_hex_pair);
        CHECKPOINT(topo_no_3_connected_faces);
        CHECKPOINT(topo_edge_manifoldness);
    public:


        bool verbose = false;
        HexDiagnostic& with_report(){ verbose = true; return *this; }
        inline std::vector<CheckPointState*> all_ptr(){ 
            return {
            & geom_corner_det_positive,
            & geom_edge_det_positive,
            & topo_hex_pair,
            & topo_no_3_connected_faces,
            & topo_edge_manifoldness
            };
        };
        inline HexDiagnostic& apply(Hexahedra& hex){
            if (verbose)
                std::cerr <<"HexDiagnostic: #v = "<<hex.nverts()<<" #hex = " <<hex.ncells()<<std::endl;
            
            geom_corner_det_positive_test(hex);
            geom_edge_det_positive_test(hex);
            topo_hex_pair_test(hex);
            topo_no_3_connected_faces_test(hex);
            topo_edge_manifoldness_test(hex);
            return *this;
        }
        //=> END: code to update to add/remove tests... don't forget to implement it in the cpp :)

        
        inline bool error_detected(){ for (auto& check_point : all_ptr()) if (*check_point == FAIL) return true; return false; }
        inline HexDiagnostic& reset(){ verts.clear(); edges.clear(), tri.clear(); for (auto& check_point : all_ptr()) *check_point = NEED_CHECK; return *this; }


        std::vector<int> verts;
        std::vector<int> edges;
        std::vector<int> tri;
    };
#undef CHECKPOINT
}