#pragma once
#include <array>
#include <string>
#include <vector>
#include <ultimaille/all.h>

#include <core/path.h>

struct FeedBack3D{
    MultiMeshPath::PointSet pts_id();
    MultiMeshPath::PolyLines::PolyLine pl_id();
    MultiMeshPath::Surfaces::Surface tri_id();

    FeedBack3D(std::string name = "feedback") :name(name){}
    std::string name;
    bool activated();
    void activate();
    void desactivate();
    void begin_mesh_update();
    void end_mesh_update();
    void add_polyline(std::vector<vec3>& verts,double value=0);
    void add_points(std::vector<vec3>& verts, double value=0);
    void add_tri(std::array<vec3, 3> verts, double value=0);


    bool merge_on_next_activation=true;
};

