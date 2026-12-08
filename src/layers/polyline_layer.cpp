#include "polyline_layer.h"
#include "core/layers.h"
#include "core/camera.h"
#include "core/picker.h"
#include "core/xcf.h"
#include "core/render_target.h"
#include "core/window.h"
#include "core/panels.h"
#include "core/shaders.h"
#include "core/mode.h"

#include <misc/purgatory.h>
#include <format>

PolyLineLayer::PolyLineLayer()  { point_renderer.layer_id = id; edge_renderer.layer_id = id; }

AttributeBase::TYPE PolyLineLayer::primitive_type(){
    switch (rt){
    case RenderType::PLAIN: 
    case RenderType::EDGE: 
    case RenderType::EDGE_REPEAT: 
    case RenderType::POINT: 
        return AttributeBase::TYPE::EDGES;
    case RenderType::POINT_SPHERE: 
        return AttributeBase::TYPE::POINTS;
    };
    Log::error("Primitive type does not exist");
    return AttributeBase::TYPE::GENERIC;
}


void PolyLineLayer::set_default_values() {
    auto& r = edge_renderer;
    r.color[0] = .5; r.color[1] = .5; r.color[2] = .7;
}


template<class T>
void PolyLineLayer::update_data_for_scalar_edge_attribute() {
    PolyLine& pl = mesh_path;
    PolyLineAttributes& attr = mesh_path;
    EdgeAttribute<T> value_pl(attr_path.name(), attr, pl);
    EdgeAttribute<bool> visible("visible", attr, pl, true);
    EdgeAttribute<int> primitive_id(pl);
    for (auto e : pl.iter_edges()) primitive_id[e] = e;

    PolyLine pl_render ;
    pl_render.points.create_points(2*pl.nedges());
    pl_render.create_edges(pl.nedges());

    PointAttribute<float> value(pl_render, 0);
    for (auto e : pl.iter_edges()) {
        FOR(lv,2) pl_render.vert(e, lv) = 2 * e + lv;
        pl_render.points[2 * e + 0]= e.from().pos();
        pl_render.points[2 * e + 1]= e.to().pos();
        value[2 * e + 0] = value_pl[e];
        value[2 * e + 1] = value_pl[e];
    }
    edge_renderer.update(pl_render, visible, value, primitive_id);
}
template<class T>
void PolyLineLayer::update_data_for_scalar_edge_attribute_as_repeat() {
    PolyLine& pl = mesh_path;
    PolyLineAttributes& attr = mesh_path;
    EdgeAttribute<T> value_pl(attr_path.name(), attr, pl);
    EdgeAttribute<bool> visible("visible", attr, pl, true);
    EdgeAttribute<int> primitive_id(pl);
    for (auto e : pl.iter_edges()) primitive_id[e] = e;

    PolyLine pl_render;
    pl_render.points.create_points(2 * pl.nedges());
    pl_render.create_edges(pl.nedges());

    PointAttribute<float> value(pl_render, 0);
    for (auto e : pl.iter_edges()) {
        FOR(lv, 2) pl_render.vert(e, lv) = 2 * e + lv;
        pl_render.points[2 * e + 0] = e.from().pos();
        pl_render.points[2 * e + 1] = e.to().pos();
        value[2 * e + 0] = 0;
        value[2 * e + 1] = value_pl[e];
    }
    edge_renderer.update(pl_render, visible, value, primitive_id);
}

template<class T>
void PolyLineLayer::update_data_for_scalar_point_attribute() {
    PolyLine& pl = mesh_path;
    PolyLineAttributes& attr = mesh_path;

    EdgeAttribute<bool> visible("visible", attr, pl, true);
    EdgeAttribute<int> primitive_id(pl);
    PointAttribute<T> value(attr_path.name(), attr, pl);
    PointAttribute<float> value_float(pl);
    FOR(v, pl.nverts()) value_float[v] = value[v];
    for (auto e : pl.iter_edges())
        primitive_id[e] = e;
    edge_renderer.update(pl, visible, value_float, primitive_id);
}

template<class T> void PolyLineLayer::update_data_for_scalar_point_attribute_as_sphere(){
    PolyLine& pl = mesh_path;
    PolyLineAttributes& attr = mesh_path;
    EdgeAttribute<bool> visible_pl("visible", attr, pl, true);
    PointAttribute<T> value(attr_path.name(), attr, pl);
    PointAttribute<float> value_float(pl);
    FOR(v, pl.nverts()) value_float[v] = value[v];
    PointAttribute<bool> visible_pts(pl, false);
    for (auto e : pl.iter_edges()) if (visible_pl[e]) {
        visible_pts[e.from()] = true;
        visible_pts[e.to()] = true;
    }
    PointAttribute<int> primitive_id(pl.points);
    FOR(v, pl.points.size())primitive_id[v] = v;

    point_renderer.update(pl.points, visible_pts, value_float, primitive_id);
}

void PolyLineLayer::update_data_for_plain() {
        PolyLine& pl = mesh_path;
        PolyLineAttributes& attr = mesh_path;
        PointAttribute<float> value(pl, 0);
        for (auto v : pl.iter_vertices())
            value[v] = ((vec3)v)[0];
    
        EdgeAttribute<bool> visible("visible", attr, pl, true);
        EdgeAttribute<int> primitive_id(pl);
        for (auto e : pl.iter_edges())
            primitive_id[e] = e;
        edge_renderer.update(pl, visible, value, primitive_id);
}



template<class T>
bool PolyLineLayer::update_typed(){
            auto ptr = dynamic_cast<const AttributeContainer<T>*>((ContainerBase *)attr_path);
            if (ptr == nullptr)
                return false;

    switch (rt) {
    case EDGE: {
        update_data_for_scalar_edge_attribute<T>();
        break;
    }
    case EDGE_REPEAT: {
        update_data_for_scalar_edge_attribute_as_repeat<T>();
        break;
    }
    case POINT: {
        update_data_for_scalar_point_attribute<T>();
        break;
    }
    case POINT_SPHERE: {
        update_data_for_scalar_point_attribute_as_sphere<T>();
        break;
    }
    }
    return true;
}

void PolyLineLayer::update(){

        if (!attr_active() || rt == PLAIN) {
            update_data_for_plain();
        } else {
            bool success =
                update_typed<bool>()  ||
                update_typed<char>()  ||
                update_typed<int>()   ||
                update_typed<float>() ||
                update_typed<double>();
            if (!success)
                Log::add("Display attribute of type that isn't currently supported by PolyLineLayer");
        }
}


void PolyLineLayer::reset() {
    PolyLine& pl = mesh_path;
    PolyLineAttributes& attr = mesh_path;

    // God::shaders.create_if_needed(std::string(SHADERS_DIR), "segment_as_tube");
    // God::shaders.create_if_needed(std::string(SHADERS_DIR), "point_as_sphere");
    EdgeAttribute<bool> visible_pl("visible", attr, pl, true);

    point_renderer.color_map_prop = 0;
    edge_renderer.color_map_prop = 0;
    if (attr_active()) {
        if (rt == RenderType::POINT_SPHERE) {
            point_renderer.color_map_prop = 1;
        }
        else {
            edge_renderer.color_map_prop = 1;
        }
    }

    update();
}

void PolyLineLayer::do_init(){
    edge_renderer.init();
    point_renderer.init();
}

void PolyLineLayer::render(){
    if (!visible) return;
    if (rt == RenderType::POINT_SPHERE)
        point_renderer.render();
    else
        edge_renderer.render();
}


void PolyLineLayer::destroy() {
    edge_renderer.destroy();
    point_renderer.destroy();
}

void PolyLineLayer::bind_attribute(AttributePath p_attr_path){
    attr_path = p_attr_path;
    PolyLineAttributes& attr = mesh_path;

    if (attr_active()) {
        if (attr_path.kind() == AttributeBase::EDGES)
            rt = RenderType::EDGE;
        else if (attr_path.kind() == AttributeBase::POINTS)
            rt = RenderType::POINT;
    }
    else {
        rt = PLAIN;
    }

    reset();
};

