#pragma once
#include <vector>
#include <core/panels.h>
#include <core/path.h>
#include <layers/basic_layers.h>
#include <layers/layer_ui.h>

struct PropertyExplorer : public Panel {
    std::vector<Path> layers;
    void generate_gui();

    LayerUI2<PointSetLayer> ps_ui;
    LayerUI2<PolyLineLayer> pl_ui;
    LayerUI2<TrianglesLayer> tri_ui;
    LayerUI2<HexahedraLayer> hex_ui;
    LayerUI2<SSAO> ssao_ui;
};
