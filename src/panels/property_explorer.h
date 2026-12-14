#pragma once
#include <vector>
#include <core/panels.h>
#include <core/path.h>
#include <layers/basic_layers.h>
#include <layers/layer_ui.h>
#include "shared_panel_state.h"

struct PropertyExplorer : public Panel {

    PropertyExplorer(SharedPanelState &state) : state(state) {}


    std::vector<Path> layers;
    void generate_gui();

    LayerUI<PointSetLayer> ps_ui;
    LayerUI<PolyLineLayer> pl_ui;
    LayerUI<TrianglesLayer> tri_ui;
    LayerUI<HexahedraLayer> hex_ui;
    LayerUI<SSAO> ssao_ui;

    private:
    SharedPanelState &state;
};
