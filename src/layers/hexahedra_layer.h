#pragma once 
#include "basic_renderers.h"
#include <core/layers.h>


struct HexahedraLayer : public MeshLayer {
    enum RenderType {
        PLAIN,
        CELL,
        FACET,
        CORNER, CORNER_GLYPH,
        POINT, POINT_SPHERE
    };

    RenderType rt = PLAIN;

    AttributeBase::TYPE primitive_type() override;
    virtual int convert_primitive_id(int raw_primitive_id, AttributeBase::TYPE requested_primitive_type);

    float shrink = .1;
    bool mask = false;
    int skip_value = -1;



    TriangleRenderer tri_renderer;
    PointRenderer point_renderer;

    HexahedraLayer(MeshPath &mesh_path);
    void reset();
    void do_init() override;
    void render();
    void destroy();
    void bind_attribute(AttributePath attr_path) override;


    template<class T> bool update_typed();
    void update();

    void prepare_data_without_attribute(Triangles& tri, FacetAttribute<bool>& visible_tri, CornerAttribute<float>& value_tri, FacetAttribute<int>& primitive_id);
    template<class T> void update_data_for_scalar_cell_attribute();
    template<class T> void update_data_for_scalar_facet_attribute();
    template<class T> void update_data_for_scalar_corner_attribute();
    template<class T> void update_data_for_scalar_corner_glyph_attribute();
    template<class T> void update_data_for_scalar_point_attribute();
    template<class T> void update_data_for_scalar_point_attribute_as_sphere();
    void update_data_for_plain();
};








