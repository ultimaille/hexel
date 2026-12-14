#pragma once

#include <core/panels.h>
#include "shared_panel_state.h"

struct MainMenu : public Panel {

    MainMenu(SharedPanelState &state) : state(state) {}

    void generate_gui() override;

    private:
    SharedPanelState &state;
};