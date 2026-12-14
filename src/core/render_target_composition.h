#pragma once
#include <map>
#include <string>
#include <vector>
#include <glad/gl.h>
#include <ultimaille/all.h>

#include <core/groups.h>
#include <core/layers.h>
#include <core/render_target.h>

struct RenderTargetComposition {

    RenderTargetComposition() {
    }

    ~RenderTargetComposition() {
        destroy();
    }

    void init(int w, int h);

    void resize(int w, int h) {      
        width = w;
        height = h;  
        composite.resize(w, h);
    }

    void blend(GLuint a, GLuint b, Group::BlendOp blend_op);

    void begin();
    void end();

    void bind(const std::string &group_name);

    // Draw all layer groups into their render targets (color + depth only)
    void render_groups();

    // Re-render all groups with the layer/primitive ID attachments enabled (for picking)
    void render_ids();

    void clear(float r, float g, float b, float a) {
        composite.clear(r, g, b, a);
    }

    bool valid() {
        return composite.valid();
    }

    // ids of the groups that own a render target this frame (including the direct group), sorted
    std::vector<std::string> buffer_names() {
        std::vector<std::string> result;
        if (!direct_group.empty()) result.push_back(direct_group);
        for (auto &[buffer_name, _] : targets) {
            result.push_back(buffer_name);
        }
        return result;
    }

    // render target a group owns: always go through this, never index `targets` directly
    RenderTarget& target(const std::string group_name) {
        return group_name == direct_group ? composite : targets.at(group_name);
    }

    void destroy();

    RenderTarget& get_binded_target() {
        return target(cur_target);
    }

    GLuint quad_vao = 0;
    GLuint quad_vbo = 0;
    int width, height;
    RenderTarget composite;
    std::map<std::string, RenderTarget> targets;
    vec4 background_color = { 0,0,0,1 };

    // group whose chain is drawn straight into `composite`: the first group with something visible, whatever its blend op ("" when nothing is visible)
    std::string direct_group = "";

private:

    std::string cur_target = "";

    void initialize_quad() {
        constexpr float vertices[] = {
            // position    // texcoord
            -1, -1,        0, 0,
             1, -1,        1, 0,
             1,  1,        1, 1,
            -1,  1,        0, 1
        };

        glGenVertexArrays(1, &quad_vao);
        glGenBuffers(1, &quad_vbo);
        glBindVertexArray(quad_vao);

        glBindBuffer(GL_ARRAY_BUFFER, quad_vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);

        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
        glEnableVertexAttribArray(1);
    }

    void draw_quad() {
        glBindVertexArray(quad_vao);
        glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
    }

};

