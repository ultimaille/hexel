#pragma once
#include <vector>
#include <glad/gl.h>
#include <ultimaille/all.h>

using namespace UM;

struct RenderTarget {
    GLuint framebuffer = 0;
    GLuint color = 0;
    GLuint depth = 0;
    GLuint layer = 0;
    GLuint primitive = 0;

    int width  = 0;
    int height = 0;

    bool ids_enabled = false;

    RenderTarget() = default;
//  RenderTarget(RenderTarget&&) = default; // WHY? It copies the GL handles without zeroing the source, so moving one would delete the same textures twice!
    RenderTarget(const RenderTarget&) = delete;
    RenderTarget& operator=(const RenderTarget&) = delete;

    ~RenderTarget();
    bool valid() const;

    void init(int w, int h);

    void resize(int w, int h);

    void bind() const;

    static void bind_default(int w, int h);

    void clear(float r , float g , float b , float a ) const;

    void draw_ids(bool on);

    void destroy();

    void allocate(int w, int h);

    vec2 get_ndc(int x, int y);
    void read_framebuffer(std::vector<unsigned char>& data, int x, int y, int w, int h, int attachment);
    void read_depth(std::vector<float>& data, int x, int y, int w, int h);

    void copy_to(const RenderTarget& destination);

};

