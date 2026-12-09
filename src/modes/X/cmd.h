#pragma once
#include <vector>
#include <ultimaille/all.h>

#include <core/enum.h>
#include <modes/X/abstract_mode.h>
#include <modes/X/feedback_3d.h>
#include <modes/X/hex_diagnostic.h>

namespace ModeX{




    ENUM(QuadToHexGeomStrategy, OFFSET_PROP_TO_QUAD, RAY_TRACE, FRAME_FIELD);
    ENUM(QuadToHexTopoStrategy, AUTO_MERGE, NO_MERGE);

    // algorithms that are ready to call from UI
    struct Commands {

        Commands(AbstractMode& mode, bool backup = true);
        static FeedBack3D feedback;

        ~Commands();
        AbstractMode& mode;

        void merge_vertices(int source, int target);
        void move_vertex(int moving_vertex, vec3 new_pos);

        void pillow(Hexahedra& hex, CellFacetAttribute<int>& pillow, double c = .5);

        enum Quad2HexTopoStrategy { AUTO_MERGE, NO_MERGE };
        void create_hex_from_quad(std::vector<vec3>& pts, QuadToHexGeomStrategy geom_strat, QuadToHexTopoStrategy topo_strat);
        void extend_mesh_from_face(int f_id);

        void remove_hex_layer(Hexahedra& hex, CellFacetAttribute<bool>& kill_layer);

        void kill_hexes(std::vector<bool>& to_kill);

    private:
        // Why this function ?!?
        // disable some useless tests/heavy tests in specific functions:
        // e.g topo test after a geom modif diagnostic().skip_topowhatever();
        HexDiagnostic& diagnostic();
    };
};
