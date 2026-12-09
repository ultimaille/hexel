#pragma once
#include <memory>

#include <core/core.h>
#include <core/layers.h>
#include <layers/pointset_layer.h>
#include <layers/hexahedra_layer.h>
#include <layers/triangle_layer.h>
#include <layers/polyline_layer.h>

// Enable to make a default layer according to a given Mesh type
static void register_default_layers() {
    God::layers.register_default_layer(typeid(PointSet), []() {
        auto layer = std::make_unique<PointSetLayer>();
        return layer;
    });

    God::layers.register_default_layer(typeid(PolyLine), []() {
        auto layer = std::make_unique<PolyLineLayer>();
        return layer;
    });

    God::layers.register_default_layer(typeid(Triangles), []() {
        auto layer = std::make_unique<TrianglesLayer>();
        return layer;
    });

    // TODO add new mesh type, layer correspondances here !

    God::layers.register_default_layer(typeid(Hexahedra), []() {
        auto layer = std::make_unique<HexahedraLayer>();
        return layer;
    });
}