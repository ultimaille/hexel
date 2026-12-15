#pragma once
#include <memory>

#include <core/layers.h>
#include <layers/pointset_layer.h>
#include <layers/hexahedra_layer.h>
#include <layers/triangle_layer.h>
#include <layers/polyline_layer.h>

// Enable to make a default layer according to a given Mesh type
static void register_default_layers() {
    register_default_layer(typeid(PointSet), [](MeshPath &mesh_path) {
        auto layer = std::make_unique<PointSetLayer>(mesh_path);
        return layer;
    });

    register_default_layer(typeid(PolyLine), [](MeshPath &mesh_path) {
        auto layer = std::make_unique<PolyLineLayer>(mesh_path);
        return layer;
    });

    register_default_layer(typeid(Triangles), [](MeshPath &mesh_path) {
        auto layer = std::make_unique<TrianglesLayer>(mesh_path);
        return layer;
    });

    // TODO add new mesh type, layer correspondances here !

    register_default_layer(typeid(Hexahedra), [](MeshPath &mesh_path) {
        auto layer = std::make_unique<HexahedraLayer>(mesh_path);
        return layer;
    });
}