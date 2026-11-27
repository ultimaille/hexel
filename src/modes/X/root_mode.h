#pragma once
#include "misc/purgatory.h"
#include "algo.h"
#include <core/mode.h>
#include <modes/X/abstract_mode.h>
#include <modes/X/mode_start.h>
#include <modes/X/mode_basic.h>
#include <modes/X/mode_layer_split.h>




namespace ModeX{

    struct RootMode : public Mode{

        RootMode();
        virtual std::string name(){ return "modeX"; }

        // manage sub modes
        std::vector<AbstractMode*> sub_modes;
        inline AbstractMode& sub_mode(){ return *sub_modes[active_mode_id]; }

        StartingMode sub_mode_start;
        SubModeBasic sub_mode_basic_edit;
        SubModeSplit sub_mode_split;
        Picker picker;
        int active_mode_id = 0;


        void define_gui();
        void handle(Event event);
        void update();

        Scene scene(){ return Scene(*this); }


        // share data between submodes: hex validity + serialization parameters
        enum HexState{ TOPO_OK = 1, GEOM_OK = 2, ALL_OK = 3 };
        int hex_state = TOPO_OK + GEOM_OK;

        std::string working_directory;
        std::string project_directory;
        std::string CAD_file;

        int undo_begin = -1;
        int undo_stack_size = 5;
        int undo_id = -1;
    };

};
