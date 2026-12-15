#pragma once 
#include "basic_renderers.h"
#include <core/layers.h>

struct PointSetLayer : public MeshLayer {

    PointSetLayer(MeshPath &mesh_path);

    AttributeBase::TYPE primitive_type() override;
    void set_default_values() override;
    void reset() override;
    void do_init() override;
    void render();
    void bind_attribute(AttributePath attr_path) override;
    void destroy();


    template<class T> bool update_typed();
    void update();

    // void prepare_data_without_attribute(Triangles& tri, FacetAttribute<bool>& visible_tri, CornerAttribute<float>& value_tri, FacetAttribute<int>& primitive_id);
    template<class T> void update_data_for_scalar_point_attribute_as_sphere();
    void update_data_for_plain();

    enum RenderType {
        PLAIN,
        ATTRIBUTE_SPHERE
    };
    bool mask = false;
    int skip_value = -1;

    RenderType rt = PLAIN;

    PointRenderer point_renderer;
};
