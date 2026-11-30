#pragma once
#include "imgui_internal.h"
#include "core.h"
#include "registry.h"

struct Panel{
    virtual ~Panel() = default;
    virtual void generate_gui() = 0;
};

struct PanelManager : Registry<Panel> {
    template<class T> T& add(std::string str) { return emplace_back<T>(str); }

    void show_gui();
    void setup_dock_panels();
};
