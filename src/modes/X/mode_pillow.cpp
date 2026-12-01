#include <modes/X/cmd.h>
#include <modes/X/mode_pillow.h>
#include <modes/X/root_mode.h>
#include <modes/X/toolbox.h>

namespace ModeX{






    InteractorPillow::InteractorPillow(SubModePillow& mode) :mode(mode),XCFview(mode.root_mode){}
    void InteractorPillow::reset(){
        seed_hex_facets.clear();
        feedback.desactivate();
    }
    void InteractorPillow::handle(Event event){
        if (event.who == root.xcf["mesh"].hexahedra[""] && event.what_happened == Event::UPDATED) reset();
        Interactor::handle(event);
    }

    void InteractorPillow::update_feedback(){
        Hexahedra & hex= mode.hex_id();
        if (seed_hex_facets.empty()) {
            feedback.desactivate();
            return;
        }
        if (!feedback.activated()) feedback.activate();
        feedback.begin_mesh_update();
        for (int fid : seed_hex_facets){
            auto f = hex.facet(fid);
            std::vector<vec3> verts = { f.vertex(0).pos(), f.vertex(1).pos(), f.vertex(2).pos(), f.vertex(3).pos() , f.vertex(0).pos() };
            feedback.add_polyline(verts);
        }
        feedback.end_mesh_update();
    }

    void InteractorPillow::on_click(int button, vec2 p) {
        if (!key_state_is_OK()) return;
        if (button == 1) { reset(); return; }

        // create an hex from a picked facet... may not be always avalaible (e.g. check group merge fct) 
        for (auto result : picker().at(p)){
            int picked_facet = result.filtered_primitive_id(mode.hex_id(), AttributeBase::TYPE::CELLFACETS);
            if (picked_facet != -1)
                seed_hex_facets.push_back(picked_facet);
        }
        update_feedback();
    }
    void InteractorPillow::generate_gui(){
        std::string msg = "Seed facets id: ";
        for (int seed : seed_hex_facets)
            msg += std::to_string(seed) + " , ";
        ImGui::Text(msg.c_str());

        //if (pts.empty()) return;

        //std::string msg = "InteractorCreateHex\nSelected vertices:\n";
        //for (auto v : pts) msg += "(" + std::to_string(v.x) + "," + std::to_string(v.y) + "," + std::to_string(v.z) + ")\n";
        //ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f), msg.c_str());
    }






    SubModePillow::SubModePillow(RootMode& mode): AbstractMode(mode), interactor_pillow(*this){
        interactor_camera.ctrl_must_be_down = true;
        interactor_layer_selection.ctrl_must_be_down = true;
        interactor_pillow.ctrl_must_be_up = true;
        interactors.push_back(&interactor_pillow);
    }
    void SubModePillow::handle(Event event) {
        AbstractMode::handle(event);
        Mode::handle(event);
    }
    void SubModePillow::define_gui() {

        ImGui::Text("Pillow GUI");
        generate_interactor_gui();
    }

};
