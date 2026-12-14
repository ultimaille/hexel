#pragma once
#include <string>
#include <set>

struct SharedPanelState {
    std::vector<bool> layer_pressed;
    std::set<std::string> layer_pressed2;
};