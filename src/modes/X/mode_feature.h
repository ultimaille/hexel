#pragma once
#include <modes/X/abstract_mode.h>
#include <modes/X/feedback_3d.h>
#include <modes/X/cmd.h>


namespace ModeX{
    struct RootMode;
    struct SubModeFeature;


    struct InteractorFeatureMergeKill : public InteractorMultiSelector {
        InteractorFeatureMergeKill(SubModeFeature& mode);
        void exploit_results(int button);
        SubModeFeature& mode;
    };


    struct InteractorSplitAddFeature : public Interactor {
        InteractorSplitAddFeature(SubModeFeature& mode);
        SubModeFeature& mode;
        int org_vertex=-1;
        void init(MeshPath p_pl, MeshPath p_pts);
        void on_click(int button, vec2 p);
        void define_gui();
    };



    struct SubModeFeature : public AbstractMode{
        InteractorFeatureMergeKill interactor_merge;
        InteractorSplitAddFeature interactor_split;
        virtual std::string name(){ return "GeomFeats"; }

        void activate();

        SubModeFeature(RootMode& mode);

        void handle(Event event);

        void define_gui();
    };

}
