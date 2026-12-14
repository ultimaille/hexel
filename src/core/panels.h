#pragma once
#include <string>
#include "registry.h"

struct Panel {

    virtual ~Panel() = default;
    virtual void generate_gui() = 0;

};

struct PanelManager : Registry<Panel> {
    
    template<class T, class... Args>
    T& add(std::string name, Args&&... args) {
        return emplace_back<T>(
            std::move(name),
            std::forward<Args>(args)...
        );
    }

    void show_gui();
    void setup_dock_panels();
};
