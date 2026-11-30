#pragma once
#include <core/core.h>
#include <layers/pointset_layer.h>
#include <layers/hexahedra_layer.h>
#include <layers/triangle_layer.h>
#include <layers/polyline_layer.h>

static void register_default_layers() {
    God::layers.register_default_layer(typeid(PointSet), []() {
        auto layer = std::make_unique<PointSetLayer>();
        return layer;
    });
}