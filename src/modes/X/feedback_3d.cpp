#include <modes/X/feedback_3d.h>

#include <core/basic.h>
#include <core/core.h>
#include <core/groups.h>
#include <core/layers.h>
#include <core/xcf.h>
#include <layers/pointset_layer.h>
#include <layers/polyline_layer.h>
#include <layers/triangle_layer.h>

MultiMeshPath::PointSet FeedBack3D::pts_id(){ return root.xcf[name].pointset; }
MultiMeshPath::PolyLines::PolyLine FeedBack3D::pl_id(){ return root.xcf[name].polylines[""]; }
MultiMeshPath::Surfaces::Surface FeedBack3D::tri_id(){ return root.xcf[name].triangles[""]; }

void FeedBack3D::activate(){
    God::xcf.add(name);
    God::groups.add(name);
    MultiMesh& mm = root.xcf[name];
    mm.polylines.try_emplace("");
    mm.polylines[""].mesh.points = mm.pointset;
    mm.triangles.try_emplace("");
    mm.triangles[""].mesh.points = mm.pointset;

    PointAttribute<double> pts_value("value", mm.pointset_attributes, mm.pointset);
    EdgeAttribute<double> pl_value("value", mm.polylines[""].attributes, mm.polylines[""].mesh);
    FacetAttribute<double> tri_value("value", mm.triangles[""].attributes, mm.triangles[""].mesh);

    {// point set
        PointSetLayer& layer = God::layers.add_or_replace<PointSetLayer>(name + "_points", name);
        layer.init(pts_id());
        layer.set_default_values();
        layer.point_renderer.radius_in_pixel = 5;
        FOR(d,3) layer.point_renderer.color[d] = d==2?1.:0;
    }
    {
        PolyLineLayer& layer = God::layers.add_or_replace<PolyLineLayer>(name + "_edges", name);
        layer.init(pl_id());
        layer.set_default_values();
        FOR(d, 3) layer.edge_renderer.color[d] = d == 2 ? 1. : 0;
    }
    {
        TrianglesLayer& layer = God::layers.add_or_replace<TrianglesLayer>(name + "_triangles", name);
        layer.init(tri_id());
        //layer.tri_renderer.cull_mode = 1;
        layer.set_default_values();
        FOR(d, 3) layer.tri_renderer.color[d] = d >= 1 ? .7 : 0;
    }
    if (merge_on_next_activation)
        God::groups.find_group_ptr(name)->blend_op = Group::BlendOp::AVERAGE;

}
void FeedBack3D::desactivate(){
    if (activated()) God::xcf.kill_multimesh(name);
}
bool FeedBack3D::activated(){
    return God::xcf.contains(name);
}


void FeedBack3D::begin_mesh_update(){
    um_assert(activated());
    PolyLine& pl = pl_id();
    std::vector<bool> edges_to_kill(pl.nedges(), true);
    pl.disconnect();
    pl.delete_edges(edges_to_kill);
    
    Triangles& tri = tri_id();
    std::vector<bool> triangles_to_kill(tri.nfacets(), true);
    tri.disconnect();
    tri.delete_facets(triangles_to_kill);

    PointSet& pts = pts_id();
    std::vector<bool> points_to_kill(pts.size(), true);
    pts.delete_points(points_to_kill);
}

void FeedBack3D::add_polyline(std::vector<vec3>& verts, double value){
    um_assert(activated());
    MultiMeshPath mm_id = root.xcf[name];
    if (!mm_id.valid()) activate();
    MultiMesh& mm = God::xcf[name];
    PointAttribute<double> pts_value("value", mm.pointset_attributes, mm.pointset);
    EdgeAttribute<double> pl_value("value", mm.polylines[""].attributes, mm.polylines[""].mesh);


    int offset_v = mm.pointset.create_points(verts.size());
    FOR(lv, verts.size()) {
        mm.pointset[offset_v + lv] = verts[lv];
        pts_value[offset_v + lv] = value;
    }
    if (verts.size() > 1){
        PolyLine& pl = pl_id();
        pl.disconnect();
        int offset_e = pl.create_edges(verts.size() - 1);
        FOR(le, verts.size() - 1) {
            FOR(lv, 2) pl.vert(offset_e + le, lv) = offset_v + le + lv;
            pl_value[offset_e + le] = value;
        }
        pl.connect();
    }
}

void FeedBack3D::add_tri(std::array<vec3,3> verts, double value){
    um_assert(activated());
    MultiMeshPath mm_id = root.xcf[name];
    if (!mm_id.valid()) activate();
    MultiMesh& mm = God::xcf[name];
    PointAttribute<double> pts_value("value", mm.pointset_attributes, mm.pointset);
    FacetAttribute<double> tri_value("value", mm.triangles[""].attributes, mm.triangles[""].mesh);


    int offset_v = mm.pointset.create_points(3);
    FOR(lv, 3) {
        mm.pointset[offset_v + lv] = verts[lv];
        pts_value[offset_v + lv] = value;
    }
    Triangles& tri = mm.triangles[""].mesh;
    tri.disconnect();
    int f = tri.create_facets(1);
    tri_value[f] = value;
    FOR(lv,3)
        tri.vert(f, lv) = offset_v + lv;
}

void FeedBack3D::add_points(std::vector<vec3>& verts, double value){
    um_assert(activated());
    MultiMeshPath mm_id = root.xcf[name];
    if (!mm_id.valid()) activate();
    MultiMesh& mm = God::xcf[name];
    PointAttribute<double> pts_value("value", mm.pointset_attributes, mm.pointset);

    int offset_v = mm.pointset.create_points(verts.size());
    FOR(lv, verts.size()) {
        mm.pointset[offset_v + lv] = verts[lv];
        pts_value[offset_v + lv]=value;
    }
}

void FeedBack3D::end_mesh_update(){
    um_assert(activated());
    root.xcf[name].pointset.broadcast(Event::UPDATED);
    root.xcf[name].polylines[""].broadcast(Event::UPDATED);
    root.xcf[name].triangles[""].broadcast(Event::UPDATED);
}
