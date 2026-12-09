#pragma once
#include <vector>
#include <core/panels.h>
#include <core/path.h>

struct PropertyExplorer : public Panel {
    std::vector<Path> layers;
    void generate_gui();
};
