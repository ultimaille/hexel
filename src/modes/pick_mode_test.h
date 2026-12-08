#pragma once
#include <iostream>
#include <ultimaille/all.h>

#include <core/mode.h>
#include <core/picker.h>

struct TestPickFacetInteractor : public Interactor {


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

struct PickModeTest : public Mode {

    InteractorTrackBallCamera camera_interactor;
    TestPickFacetInteractor pick_facet_interactor;

    PickModeTest() {
        camera_interactor.ctrl_must_be_down = true;
        pick_facet_interactor.ctrl_must_be_up = true;
        interactors.push_back(&camera_interactor);
        interactors.push_back(&pick_facet_interactor);
    }

    void define_gui() {

    }
};