#pragma once
#define GL_GLEXT_PROTOTYPES
#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>
#include <stdexcept>
#include "city.h"
string assets;
std::runtime_error fail(const string& s) {
    return std::runtime_error(s);
}
string readFile(const string& path) {
    std::ifstream in(assets + path, std::ios::binary);
    if (!in)
        throw fail("Missing asset " + path);
    std::ostringstream out;
    out << in.rdbuf();
    return out.str();
}
struct Program {
    GLuint id = 0;
    void load(string vert, string frag) {
        id = glCreateProgram();
        char msg[4096];
        int ok = 0;
        for (auto& file : {vert, frag}) {
            auto shader = glCreateShader(file == vert ? GL_VERTEX_SHADER : GL_FRAGMENT_SHADER);
            string src = readFile("shaders/" + file);
            auto raw = src.c_str();
            glShaderSource(shader, 1, &raw, nullptr);
            glCompileShader(shader);
            glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
            if (!ok) {
                glGetShaderInfoLog(shader, sizeof(msg), nullptr, msg);
                throw fail(file + "\n" + msg);
            }
            glAttachShader(id, shader);
            glDeleteShader(shader);
        }
        glLinkProgram(id);
        glGetProgramiv(id, GL_LINK_STATUS, &ok);
        if (!ok) {
            glGetProgramInfoLog(id, sizeof(msg), nullptr, msg);
            throw fail(msg);
        }
    }
    void use() { glUseProgram(id); }
    GLint loc(const char* key) { return glGetUniformLocation(id, key); }
    void val(const char* k, float x) { glUniform1f(loc(k), x); }
    void vec(const char* k, V p) { glUniform3f(loc(k), p.x, p.y, p.z); }
    void tex(const char* k, int slot, GLuint tex) {
        glActiveTexture(GL_TEXTURE0 + slot);
        glBindTexture(GL_TEXTURE_2D, tex);
        glUniform1i(loc(k), slot);
    }
    void view(Camera cam, float time) {
        use();
        vec("eye", cam.eye);
        vec("rightV", cam.right);
        vec("upV", cam.up);
        vec("forwardV", cam.forward);
        val("aspect", cam.aspect);
        val("clockS", time);
    }
};
struct Target {
    GLuint fb = 0, tex = 0, depth = 0;
    int w = 0, h = 0;
    void init(int width, int height, bool scene = false) {
        if (!fb) {
            glGenFramebuffers(1, &fb);
            glGenTextures(1, &tex);
        }
        w = std::max(1, width);
        h = std::max(1, height);
        glBindFramebuffer(GL_FRAMEBUFFER, fb);
        glBindTexture(GL_TEXTURE_2D, tex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, w, h, 0, GL_RGBA, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
        if (scene) {
            if (!depth)
                glGenRenderbuffers(1, &depth);
            glBindRenderbuffer(GL_RENDERBUFFER, depth);
            glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, w, h);
            glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depth);
        }
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
            throw fail("Missing OpenGL framebuffer support");
    }
    void bind() {
        glBindFramebuffer(GL_FRAMEBUFFER, fb);
        glViewport(0, 0, w, h);
    }
};
struct Mesh {
    struct Vertex {
        V p, n;
        float u, v;
    };
    GLuint vao, mesh, inst;
    int count = 0;
    void init(bool round) {
        vector<Vertex> verts;
        auto quad = [&](V a, V b, V c, V d, V n, float u = 0, float end = 1) {
            verts.insert(
                verts.end(),
                {{a, n, u, 0}, {b, n, end, 0}, {c, n, end, 1}, {c, n, end, 1}, {d, n, u, 1}, {a, n, u, 0}});
        };
        V y{0, 1, 0};
        if (!round) {
            V x{1, 0, 0}, z{0, 0, 1};
            for (float d : {-1.f, 1.f}) {
                V a = {-.5f * d, -.5f, .5f * d};
                quad(a, a + x * d, a + x * d + y, a + y, z * d);
                a = {.5f * d, -.5f, .5f * d};
                quad(a, a - z * d, a - z * d + y, a + y, x * d);
                a = {-.5f, .5f * d, .5f * d};
                quad(a, a + x, a + x - z * d, a - z * d, y * d);
            }
        } else {
            constexpr int k = 20;
            for (int i = 0; i < k; i++) {
                float t = 2 * PI * i / k, u = 2 * PI * (i + 1) / k;
                V a = {.5f * sinf(t), -.5f, .5f * cosf(t)}, b = {.5f * sinf(u), -.5f, .5f * cosf(u)};
                quad(a, b, b + y, a + y, {sinf((t + u) / 2), 0, cosf((t + u) / 2)}, 3.14f * i / k,
                     3.14f * (i + 1) / k);
                verts.insert(verts.end(), {{a + y, y, .5f + a.x, .5f + a.z},
                                           {b + y, y, .5f + b.x, .5f + b.z},
                                           {y * .5f, y, .5, .5},
                                           {b, y * -1, 0, 0},
                                           {a, y * -1, 0, 0},
                                           {y * -.5f, y * -1, 0, 0}});
            }
        }
        count = verts.size();
        glGenVertexArrays(1, &vao);
        glBindVertexArray(vao);
        glGenBuffers(1, &mesh);
        glBindBuffer(GL_ARRAY_BUFFER, mesh);
        glBufferData(GL_ARRAY_BUFFER, count * sizeof(Vertex), verts.data(), GL_STATIC_DRAW);
        glGenBuffers(1, &inst);
        for (int i = 0; i < 7; i++) {
            if (i == 3)
                glBindBuffer(GL_ARRAY_BUFFER, inst);
            glEnableVertexAttribArray(i);
            glVertexAttribPointer(i,
                                  i == 2   ? 2
                                  : i == 6 ? 4
                                           : 3,
                                  GL_FLOAT, GL_FALSE, i < 3 ? sizeof(Vertex) : sizeof(Instance),
                                  (void*)(size_t(3 * (i % 3 + (i == 6 ? 3 : 0))) * sizeof(float)));
            if (i >= 3)
                glVertexAttribDivisor(i, 1);
        }
    }
    int instances = 0;
    void upload(const vector<Instance>& data, bool moving) {
        instances = (int)data.size();
        glBindBuffer(GL_ARRAY_BUFFER, inst);
        glBufferData(GL_ARRAY_BUFFER, instances * sizeof(Instance), data.data(),
                     moving ? GL_STREAM_DRAW : GL_STATIC_DRAW);
    }
    void draw(int skip = 0) {
        glBindVertexArray(vao);
        glDrawArraysInstanced(GL_TRIANGLES, 0, count, instances - skip);
    }
};
struct Renderer {
    Program sky, buildings, down, finish;
    Target frame, reflection, bloom[5];
    Mesh statics, curves, dynamic, rounds;
    GLuint vao;
    void init(City& city) {
        sky.load("base.vert", "sky.frag");
        buildings.load("city.vert", "city.frag");
        down.load("base.vert", "down.frag");
        finish.load("base.vert", "finish.frag");
        glGenVertexArrays(1, &vao);
        statics.init(false);
        statics.upload(city.base.cubes, false);
        curves.init(true);
        curves.upload(city.base.rounds, false);
        dynamic.init(false);
        rounds.init(true);
    }
    void render(City& city, Camera cam, int w, int h, float time, float quality = 1.f) {
        int width = int(w * quality), height = int(h * quality);
        if (frame.w != width || frame.h != height) {
            frame.init(width, height, true);
            reflection.init(width / 2, height / 2, true);
            for (int i = 0; i < 5; i++)
                bloom[i].init(width >> (i + 1), height >> (i + 1));
        }
        dynamic.upload(city.live.cubes, true);
        rounds.upload(city.live.rounds, true);
        for (bool mirror : {true, false}) {
            Target& cur = mirror ? reflection : frame;
            auto camera = mirror ? cam.mirror() : cam;
            cur.bind();
            glDisable(GL_BLEND);
            glDisable(GL_DEPTH_TEST);
            glDisable(GL_CULL_FACE);
            glClear(GL_DEPTH_BUFFER_BIT);
            sky.view(camera, time);
            glBindVertexArray(vao);
            glDrawArrays(GL_TRIANGLES, 0, 3);
            glEnable(GL_DEPTH_TEST);
            glEnable(GL_CULL_FACE);
            glFrontFace(mirror ? GL_CW : GL_CCW);
            buildings.view(camera, time);
            buildings.val("power", city.load);
            buildings.val("heat", city.heat);
            glUniform2f(buildings.loc("screen"), cur.w, cur.h);
            buildings.tex("reflection", 0, mirror ? 0 : reflection.tex);
            statics.draw(mirror ? 1 : 0);
            curves.draw();
            dynamic.draw();
            rounds.draw();
        }
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_CULL_FACE);
        glBindVertexArray(vao);
        down.use();
        for (int i = 0; i < 5; i++) {
            bloom[i].bind();
            down.tex("src", 0, i ? bloom[i - 1].tex : frame.tex);
            glUniform1i(down.loc("first"), !i);
            glDrawArrays(GL_TRIANGLES, 0, 3);
        }
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, w, h);
        finish.use();
        finish.tex("src", 0, frame.tex);
        for (int i = 0; i < 5; i++) {
            char k[] = "b1";
            k[1] += i;
            finish.tex(k, i + 1, bloom[i].tex);
        }
        finish.val("heat", city.heat);
        glDrawArrays(GL_TRIANGLES, 0, 3);
    }
};
