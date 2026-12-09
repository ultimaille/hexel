#pragma once
#include <string>
#include <vector>
#include <ultimaille/all.h>
#include "path.h"

struct Picker{

    
    struct Result {
        int x, y;
        int layer_id;
        int raw_primitive_id;
        MeshPath mesh_path;
        float depth;
        std::string buffer_name;
        vec3 point();
        // in most cases, we're interested to know if the picked point is on a specific primitive/mesh pair
        int filtered_primitive_id(MeshPath requested_mesh, AttributeBase::TYPE requested_primitive_type);
    };

    struct BufferData {
        friend class Picker;

        BufferData(int width, int height, std::string buf) : w(width), h(height), buffer_name(buf) {}
        int w, h;
        std::string buffer_name;
        std::vector<unsigned char> layer_ids;
        std::vector<unsigned char> primitive_ids;
        std::vector<float> depths;

        int decode(std::vector<unsigned char> &data, int off) {
            unsigned char r = data[off];
            unsigned char g = data[off + 1];
            unsigned char b = data[off + 2];
            unsigned char a = data[off + 3];

            return a == 0 ? -1 :
                        r +
                        g * 256 +
                        b * 256 * 256;
        }
    private:
        Result at(vec2 uv);
    };

    std::vector<Result> at(vec2 uv);
    int nbuffers();
    Picker();
    void reset();
private:
    std::vector<BufferData> data;
    int w, h;
    bool need_reset = true;
    void jit_reset();
};

