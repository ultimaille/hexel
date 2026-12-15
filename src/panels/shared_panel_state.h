#pragma once
#include <string>
#include <map>
#include <core/core.h>
#include <core/layers.h>

struct SharedPanelState {

    bool is_all_layer_pressed(const std::string &group_name) {
        bool all_pressed = true;
        for (auto &[layer_name, layer_ptr] : God::layers) {
            Layer &layer = *layer_ptr;
            if (layer.group_name == group_name) {
                all_pressed &= layer_pressed2[layer_name];
            }
        }
        return all_pressed;
    }

    void set_layer_pressed(const std::string &group_name, bool val) {
        for (auto &[layer_name, layer_ptr] : God::layers) {
            Layer &layer = *layer_ptr;
            if (layer.group_name == group_name) {
                layer_pressed2[layer_name] = val;
            }
        }
    }

    std::map<std::string, bool> layer_pressed2;

};