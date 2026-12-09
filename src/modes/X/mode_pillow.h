#pragma once
#include <string>
#include <vector>

#include <modes/X/abstract_mode.h>
#include <modes/X/feedback_3d.h>

namespace ModeX{
    struct RootMode;
    struct SubModePillow;



    struct InteractorPillow: public Interactor, public XCFview{
        InteractorPillow(SubModePillow& mode);
        void on_click(int button, vec2 p);
        void handle(Event event);
        void reset();
        void generate_gui();
        void update_feedback();

        FeedBack3D  feedback;
        std::vector<int> seed_hex_facets;
        
        SubModePillow& mode;
    };




    struct SubModePillow : public AbstractMode {
        virtual std::string name(){ return "Pillow"; }

        SubModePillow(RootMode& mode);
        void handle(Event event);
        void activate();
        void define_gui();

        InteractorPillow interactor_pillow;
    };

}