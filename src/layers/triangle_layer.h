#pragma once 
#include "basic_renderers.h"
#include <core/layers.h>

struct TrianglesLayer : public MeshLayer {


    TrianglesLayer(MeshPath &mesh_path);
    void reset() override;
    void do_init() override;
    void render();
    void bind_attribute(AttributePath attr_path) override;
    void destroy();

    template<class T> bool update_typed();
    void update();


    AttributeBase::TYPE primitive_type() override;


    void prepare_data_without_attribute(Triangles& tri, FacetAttribute<bool>& visible_tri, CornerAttribute<float>& value_tri, FacetAttribute<int>& primitive_id);
    template<class T> void update_data_for_scalar_facet_attribute();
    template<class T> void update_data_for_scalar_corner_attribute();
    template<class T> void update_data_for_scalar_corner_glyph_attribute();
    template<class T> void update_data_for_scalar_point_attribute();
    template<class T> void update_data_for_scalar_point_attribute_as_sphere();
    void update_data_for_plain();

    enum RenderType {
        PLAIN,
        FACET,
        CORNER, CORNER_GLYPH, HALFEDGE_GLYPH,
        POINT, POINT_SPHERE
    };

    RenderType rt = PLAIN;

    TriangleRenderer tri_renderer;
    PointRenderer point_renderer;

    float shrink = 0.f;
    float corner_size = 1.f;
    
};
