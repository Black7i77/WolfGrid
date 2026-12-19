#pragma once
#include "render.h"
#include "../third_party/stb_truetype.h"
#include <cstdarg>
#include <deque>
#include <ctime>
string fmt(const char* text, ...) {
    char s[320];
    va_list args;
    va_start(args, text);
    vsnprintf(s, sizeof(s), text, args);
    va_end(args);
    return s;
}
string rate(double bytes) {
    if (bytes < 0)
        return "--";
    if (bytes < 1000)
        return fmt("%.0f B/s", bytes);
    if (bytes < 1e6)
        return fmt("%.1f KB/s", bytes / 1e3);
    if (bytes < 1e9)
        return fmt("%.1f MB/s", bytes / 1e6);
    return fmt("%.2f GB/s", bytes / 1e9);
}
string rss(double mib) {
    return mib >= 1024 ? fmt("%.2f GiB", mib / 1024) : fmt("%.1f MiB", mib);
}
using Color = unsigned;
constexpr Color textC = 0xf4f7ffff, soft = 0xb5c3deff, muted = 0x96abceff, aqua = 0x5af4faff,
                mint = 0x50f3b1ff, lilac = 0xbb98ffff, pink = 0xff70acff, amber = 0xffb873ff,
                red = 0xff596eff, ink = 0x070d20f5, stroke = 0xb0caff42, slate = 0x14233eff;
Color alpha(Color c, int a) {
    return (c & 0xffffff00) | a;
}
Color rgb(V v) {
    return (int(limit(v.x) * 255) << 24) | (int(limit(v.y) * 255) << 16) | (int(limit(v.z) * 255) << 8) |
           255;
}
struct Pt {
    float x, y;
};
struct Hit {
    float x, y, w, h;
    int id;
    string hint;
    bool contains(float a, float b) const { return a >= x && a <= x + w && b >= y && b <= y + h; }
};
enum Action {
    NONE,
    SKY,
    AERIAL,
    TOUR,
    MODE,
    PAUSE,
    EXPAND,
    HELP,
    LIST,
    TAGS,
    DISMISS,
    UNSELECT,
    UP,
    DOWN,
    BLANK,
    HIDE,
    QUALITY,
    SELECT = 64
};
struct Paint {
    struct Vertex {
        float x, y, u, v;
        unsigned char r, g, b, a;
    };
    static constexpr float T = 2048;
    vector<Vertex> vertices;
    stbtt_packedchar glyphs[2][96];
    Program shader;
    GLuint vao, buf, tex;
    float w = 0, h = 0, scale = 1, mx = -1, my = -1;
    vector<Hit> actions;
    void init() {
        shader.load("hud.vert", "hud.frag");
        vector<unsigned char> pixels(int(T * T));
        stbtt_pack_context ctx;
        stbtt_PackBegin(&ctx, pixels.data(), T, T, 0, 2, nullptr);
        for (int i = 0; i < 2; i++) {
            string bits = readFile(i ? "mono.ttf" : "display.ttf");
            if (!stbtt_PackFontRange(&ctx, (unsigned char*)bits.data(), 0, STBTT_POINT_SIZE(56), 32, 96,
                                     glyphs[i]))
                throw fail("Font packing failed");
        }
        stbtt_PackEnd(&ctx);
        for (int y = 0; y < 5; y++)
            for (int x = 0; x < 5; x++)
                pixels[y * int(T) + x] = 255;
        glGenTextures(1, &tex);
        glBindTexture(GL_TEXTURE_2D, tex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, T, T, 0, GL_RED, GL_UNSIGNED_BYTE, pixels.data());
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glGenerateMipmap(GL_TEXTURE_2D);
        glGenBuffers(1, &buf);
        glGenVertexArrays(1, &vao);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, buf);
        for (int i = 0; i < 3; i++) {
            glEnableVertexAttribArray(i);
            glVertexAttribPointer(i, i == 2 ? 4 : 2, i == 2 ? GL_UNSIGNED_BYTE : GL_FLOAT, i == 2,
                                  sizeof(Vertex), (void*)(size_t(i) * 8));
        }
    }
    void begin(int width, int height, float mouseX, float mouseY) {
        float fit = std::min(width / 1430.f, height / 855.f);
        scale = std::min(std::min(width / 1030.f, height / 565.f), std::max(1.f, fit));
        w = width / scale;
        h = height / scale;
        mx = mouseX / scale;
        my = mouseY / scale;
        actions.clear();
        vertices.clear();
    }
    void finish() {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        shader.use();
        shader.tex("atlas", 0, tex);
        glUniform2f(shader.loc("size"), w, h);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, buf);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STREAM_DRAW);
        glDrawArrays(GL_TRIANGLES, 0, vertices.size());
        glDisable(GL_BLEND);
    }
    void vtx(float x, float y, Color c, float u = 2.5f / T, float v = 2.5f / T) {
        vertices.push_back({x, y, u, v, (unsigned char)(c >> 24), (unsigned char)(c >> 16),
                            (unsigned char)(c >> 8), (unsigned char)c});
    }
    void tri(Pt a, Pt b, Pt d, Color c) {
        vtx(a.x, a.y, c);
        vtx(b.x, b.y, c);
        vtx(d.x, d.y, c);
    }
    void rect(float x, float y, float width, float height, Color c, Color bottom = 0) {
        if (!bottom)
            bottom = c;
        vtx(x, y, c);
        vtx(x + width, y, c);
        vtx(x, y + height, bottom);
        vtx(x + width, y, c);
        vtx(x + width, y + height, bottom);
        vtx(x, y + height, bottom);
    }
    void line(float x, float y, float u, float v, Color c, float thickness = 1.5f) {
        float k = thickness * .5f / std::max(.001f, hypotf(u - x, v - y));
        float dx = (v - y) * k, dy = (x - u) * k;
        Pt a{x - dx, y - dy}, b{x + dx, y + dy}, d{u - dx, v - dy}, e{u + dx, v + dy};
        tri(a, b, d, c);
        tri(b, d, e, c);
    }
    void disk(float x, float y, float r, Color c) {
        int n = r > 5 ? 32 : 16;
        for (int k = 0; k < n; k++) {
            float t = k * (2 * PI / n), s = (k + 1) * (2 * PI / n);
            tri({x, y}, {x + r * cosf(t), y + r * sinf(t)}, {x + r * cosf(s), y + r * sinf(s)}, c);
        }
    }
    void round(float x, float y, float width, float height, float r, Color c) {
        rect(x + r, y, width - 2 * r, height, c);
        rect(x, y + r, r, height - 2 * r, c);
        rect(x + width - r, y + r, r, height - 2 * r, c);
        for (int q = 0; q < 4; q++) {
            float a = x + (q == 0 || q == 3 ? width - r : r), b = y + (q < 2 ? height - r : r);
            for (int j = 0; j < 8; j++) {
                float t = q * PI / 2 + j * PI / 16, u = t + PI / 16;
                tri({a, b}, {a + r * cosf(t), b + r * sinf(t)}, {a + r * cosf(u), b + r * sinf(u)}, c);
            }
        }
    }
    void panel(float x, float y, float width, float height, float r = 12, Color bg = ink,
               Color edge = stroke) {
        round(x, y + 4, width, height, r, 0x03051a45);
        round(x, y, width, height, r, edge);
        round(x + 1, y + 1, width - 2, height - 2, r - 1, bg);
    }
    float measure(string s, float size, bool mono = false, float tracking = 0) {
        float len = 0;
        for (unsigned char ch : s)
            len += glyphs[mono][(ch >= 32 && ch < 127 ? ch : '?') - 32].xadvance * size / 56 + tracking;
        return len - tracking;
    }
    float label(string s, float x, float mid, float size, Color col = textC, bool mono = false,
                float tracking = 0, float align = 0) {
        x -= measure(s, size, mono, tracking) * align;
        float baseline = roundf((mid + size * .35f) * scale) / scale;
        float k = size / 56;
        for (unsigned char ch : s) {
            auto g = glyphs[mono][(ch >= 32 && ch < 127 ? ch : '?') - 32];
            float u = x + g.xoff * k, v = baseline + g.yoff * k, a = x + g.xoff2 * k,
                  b = baseline + g.yoff2 * k;
            vtx(u, v, col, g.x0 / T, g.y0 / T);
            vtx(a, v, col, g.x1 / T, g.y0 / T);
            vtx(u, b, col, g.x0 / T, g.y1 / T);
            vtx(a, v, col, g.x1 / T, g.y0 / T);
            vtx(u, b, col, g.x0 / T, g.y1 / T);
            vtx(a, b, col, g.x1 / T, g.y1 / T);
            x += g.xadvance * k + tracking;
        }
        return x;
    }
    bool hit(float x, float y, float width, float height, int id, string hint = "") {
        actions.push_back({x, y, width, height, id, hint});
        return actions.back().contains(mx, my);
    }
    int at(float px, float py) const {
        for (auto it = actions.rbegin(); it != actions.rend(); ++it)
            if (it->contains(px / scale, py / scale))
                return it->id;
        return NONE;
    }
    void logo(float x, float y, float size) {
        auto p = [&](float u, float v) { return Pt{x + size * u / 40, y + size * v / 40}; };
        for (float d : {-1.f, 1.f}) {
            auto m = [&](float u, float v) { return p(20 + u * d, v); };
            tri(m(19, 2), m(15, 18), m(6, 12), aqua);
            tri(m(19, 2), m(10, 12), m(14, 14), 0x99ffffff);
            tri(m(17, 20), m(5, 13), m(2, 33), 0x45c9f3ff);
            tri(m(5, 13), m(0, 10), m(2, 33), aqua);
            tri(m(15, 24), m(4, 32), m(1, 38), aqua);
            tri(m(12, 19), m(5, 21), m(4, 26), ink);
        }
        tri(p(15, 13), p(25, 13), p(20, 28), 0xb1ffffff);
        tri(p(16, 29), p(24, 29), p(20, 34), textC);
    }
    void icon(int id, float x, float y, Color c, float size = 1) {
        auto L = [&](float a, float b, float d, float e, float t = 1.65f) {
            line(x + a * size, y + b * size, x + d * size, y + e * size, c, t * size);
        };
        switch (id) {
        case SKY:
            L(-9, 7, -9, -2);
            L(-9, -2, -4, -2);
            L(-4, 7, -4, -8);
            L(-4, -8, 2, -8);
            L(2, -8, 2, 7);
            L(2, -4, 8, -4);
            L(8, -4, 8, 7);
            L(-10, 7, 10, 7);
            break;
        case AERIAL:
            for (int i : {-1, 1})
                for (int j : {-1, 1}) {
                    L(2 * i, 2 * j, 8 * i, 2 * j);
                    L(2 * i, 2 * j, 2 * i, 8 * j);
                    L(8 * i, 8 * j, 8 * i, 2 * j);
                    L(8 * i, 8 * j, 2 * i, 8 * j);
                }
            break;
        case TOUR:
            L(-8, -2, 9, -8);
            L(9, -8, 2, 9);
            L(2, 9, -.5, 1);
            L(-.5, 1, -8, -2);
            L(-.5, 1, 9, -8);
            break;
        case EXPAND:
            for (int i : {-1, 1})
                for (int j : {-1, 1}) {
                    L(8 * i, 8 * j, 8 * i, 3 * j);
                    L(8 * i, 8 * j, 3 * i, 8 * j);
                }
            break;
        case PAUSE:
            L(-3, -7, -3, 7, 3.3);
            L(3, -7, 3, 7, 3.3);
            break;
        case -PAUSE:
            tri({x - 5, y - 8}, {x - 5, y + 8}, {x + 7, y}, c);
            break;
        case HELP:
            disk(x, y, 9, c);
            disk(x, y, 7.4, ink);
            label("?", x, y, 13, c, false, 0, .5);
            break;
        case TAGS:
            L(-9, -8, 1, -8);
            L(-9, -8, -9, 1);
            L(-9, 1, 0, 9);
            L(0, 9, 9, 0);
            L(9, 0, 1, -8);
            disk(x - 4, y - 3, 1.65, c);
            break;
        case DISMISS:
            L(-6, -6, 6, 6);
            L(-6, 6, 6, -6);
            break;
        case LIST:
            for (int j : {-5, 0, 5}) {
                L(-4, j, 8, j);
                L(-9, j, -7, j, 2);
            }
            break;
        case UP:
            L(-5, 2, 0, -3);
            L(0, -3, 5, 2);
            break;
        case DOWN:
            L(-5, -2, 0, 3);
            L(0, 3, 5, -2);
            break;
        case 30:
            for (int d : {-1, 1}) {
                L(-6, 6 * d, 6, 6 * d);
                L(6 * d, -6, 6 * d, 6);
                for (int j : {-3, 0, 3}) {
                    L(j, 6 * d, j, 9 * d);
                    L(6 * d, j, 9 * d, j);
                }
            }
            rect(x - 2, y - 2, 4, 4, c);
            break;
        case 31:
            L(-9, -5, 9, -5);
            L(-9, -5, -9, 5);
            L(9, -5, 9, 5);
            L(-9, 5, 9, 5);
            for (int j : {-5, 0, 5})
                L(j, -2, j, 2, 2.3);
            break;
        case 32:
        case 33: {
            float d = id == 32 ? 1 : -1;
            L(0, -7, 0, 7);
            L(-5, 2 * d, 0, 7 * d);
            L(5, 2 * d, 0, 7 * d);
            break;
        }
        case 34:
            disk(x, y + 4, 4.4, c);
            disk(x, y + 4, 2.6, ink);
            L(-2, 2, -2, -7);
            L(2, 2, 2, -7);
            L(-2, -7, 2, -7);
            L(5, -5, 9, -5);
            L(5, -1, 8, -1);
            break;
        }
    }
};
