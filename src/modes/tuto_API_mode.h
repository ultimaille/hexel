#pragma once
#include <iostream>
#include <ultimaille/all.h>

#include <core/core.h>
#include <core/mode.h>
#include <core/picker.h>
#include <core/xcf.h>

struct PickFacetInteractor : public Interactor {


    void on_press(int button, vec2 p) override {
        // Note: here possible to use delegate pattern in order to check key_state_is_ok on Interator
        if (button != 0 || !key_state_is_OK()) return;

		std::cout << "--------" << std::endl;

		Picker picker;
        auto results = picker.at(p);
		for (auto &r : results) {
			std::cout << "buffer: " << r.buffer_name << std::endl;
			std::cout << "raw prim: " << r.raw_primitive_id << std::endl;
		}
        
    }

};

struct TutoAPIMode : public Mode {

    InteractorTrackBallCamera camera_interactor;
    PickFacetInteractor pick_facet_interactor;

    TutoAPIMode() {
        camera_interactor.ctrl_must_be_down = true;
        pick_facet_interactor.ctrl_must_be_up = true;
        interactors.push_back(&camera_interactor);
        interactors.push_back(&pick_facet_interactor);
    }

    void get_named_attribute(){
        // from the path
        MeshPath hex_id = root.xcf["mesh"].hexahedra[""];
        CellAttribute<int> block_id_from_root("block_id", static_cast<VolumeAttributes&>(hex_id), static_cast<Hexahedra&>(hex_id));

        // directly from god
        auto& hexattr = God::xcf["mesh"].hexahedra[""];
        CellAttribute<int> block_id_from_god("block_id", hexattr.attributes, hexattr.mesh);
    }

    void define_gui() {

    }
};