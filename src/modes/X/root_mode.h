#pragma once
#include <string>
#include <vector>

#include <core/mode.h>
#include <core/picker.h>
#include <modes/X/abstract_mode.h>
#include <modes/X/hex_diagnostic.h>
#include <modes/X/scene.h>
#include <modes/X/mode_start.h>
#include <modes/X/mode_basic.h>
#include <modes/X/mode_pillow.h>
#include <modes/X/mode_layer_split.h>
#include <modes/X/mode_feature.h>

namespace ModeX{

    struct RootMode : public Mode{
        static std::string default_working_directory;
        static std::string default_project_directory;
        static std::string default_CAD_file;

        RootMode();
        virtual std::string name(){ return "modeX"; }

        // manage sub modes
        std::vector<AbstractMode*> sub_modes;
        inline AbstractMode& sub_mode(){ return *sub_modes[active_mode_id]; }

        StartingMode sub_mode_start;
        SubModeBasic sub_mode_basic_edit;
        SubModeSplit sub_mode_split;
        SubModePillow sub_mode_pillow;
        SubModeFeature sub_mode_feature;
        Picker picker;
        int active_mode_id = 0;


        void define_gui();
        void handle(Event event);
        void update();
        void import_new_project_from_CAD(std::string filename);


        Scene scene(){ return Scene(*this); }


        HexDiagnostic hex_diagnostic ;

        std::string working_directory;
        std::string project_directory;
        std::string CAD_file;

        int undo_begin = -1;
        int undo_stack_size = 5;
        int undo_id = -1;
    };

};
