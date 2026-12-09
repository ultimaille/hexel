#pragma once
#include <string>

#include <modes/X/abstract_mode.h>

namespace ModeX{
    struct RootMode;
    struct SubModeSplit;


    struct InteractorSplitLayer : public InteractorMultiSelector {
        InteractorSplitLayer(SubModeSplit& mode) ;
        void exploit_results(int button);
        SubModeSplit& mode;
    };


    struct SubModeSplit : public AbstractMode{
        InteractorSplitLayer interactor_split;
        virtual std::string name(){ return "Split"; }

        void activate(){}

        SubModeSplit(RootMode& mode);

        //bool remove_hex_layer(Hexahedra& hex, CellFacetAttribute<bool>& kill_layer);

        void handle(Event event);

        void define_gui();
    };

}