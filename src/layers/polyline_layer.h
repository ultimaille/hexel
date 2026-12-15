#pragma once 
#include "basic_renderers.h"
#include <core/layers.h>


struct PolyLineLayer : public MeshLayer {
    enum RenderType {
        PLAIN,
        EDGE, EDGE_REPEAT,
        POINT, POINT_SPHERE
    };

    RenderType rt = PLAIN;

    AttributeBase::TYPE primitive_type() override;

 
    SegmentRenderer edge_renderer;
    PointRenderer point_renderer;

    PolyLineLayer(MeshPath &mesh_path);
    void set_default_values() override;
    void reset();
    void do_init() override;
    void render();
    void destroy();
    void bind_attribute(AttributePath attr_path) override;


    template<class T> bool update_typed();
    void update();

    void prepare_data_without_attribute(PolyLine& pl, EdgeAttribute<bool>& visible_pl, PointAttribute<float>& value_pl, EdgeAttribute<int>& primitive_id);
    template<class T> void update_data_for_scalar_edge_attribute();
    template<class T> void update_data_for_scalar_edge_attribute_as_repeat();
    template<class T> void update_data_for_scalar_point_attribute();
    template<class T> void update_data_for_scalar_point_attribute_as_sphere();
    void update_data_for_plain();
};
