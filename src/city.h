#pragma once
#include "monitor.h"
#include <array>
#include <random>
constexpr float PI = 3.14159265f, FOV = .427f;
float limit(float x, float a = 0, float b = 1) {
    return std::clamp(x, a, b);
}
float mix(float a, float b, float t) {
    return a + (b - a) * t;
}
float wrap(float a, float span) {
    return a - span * floorf(a / span);
}
struct V {
    float x, y, z;
    V operator+(V b) const { return {x + b.x, y + b.y, z + b.z}; }
    V operator-(V b) const { return {x - b.x, y - b.y, z - b.z}; }
    V operator*(float f) const { return {x * f, y * f, z * f}; }
    float dot(V b) const { return x * b.x + y * b.y + z * b.z; }
    float length() const { return sqrtf(dot(*this)); }
};
struct Camera {
    V eye, right, up, forward;
    float aspect;
    void set(float yaw, float pitch, float zoom, V target, float ratio) {
        float s = sinf(yaw), c = cosf(yaw), u = sinf(pitch), v = cosf(pitch);
        forward = {-s * v, -u, -c * v};
        right = {c, 0, -s};
        up = {-s * u, v, -c * u};
        eye = target - forward * zoom;
        aspect = ratio;
    }
    V project(V p, float w, float h) const {
        V a = p - eye;
        float z = forward.dot(a);
        return {w * .5f + right.dot(a) * h / (2 * FOV * z), h * .5f - up.dot(a) * h / (2 * FOV * z), z};
    }
    Camera mirror() const {
        auto c = *this;
        c.eye.y *= -1;
        c.forward.y *= -1;
        c.up.y *= -1;
        c.right.y *= -1;
        return c;
    }
};
const V ice = {.055, .92, 1.65}, rose = {1.65, .075, .33}, gold = {1.75, .49, .085},
        violet = {.64, .17, 1.67}, blue = {.08, .36, 1.7}, white = {1.12, 1.32, 1.65},
        jade = {.01, 1.47, .95};
const V palette[] = {ice, rose, violet, gold, blue, jade, ice, rose};
enum Material { METAL, GLASS, LIT, BEACON, ROAD, RIVER, SCREEN, MOVER };
struct Instance {
    V pos, size, color;
    float type, seed, yaw, tilt;
};
struct Batch {
    vector<Instance> cubes, rounds;
    void clear() {
        cubes.clear();
        rounds.clear();
    }
    void box(V p, V d, V col = {}, int kind = METAL, float seed = 0, float yaw = 0, float tilt = 0,
             bool round = false) {
        (round ? rounds : cubes).push_back({p, d, col, float(kind), seed, yaw, tilt});
    }
    void beam(V a, V b, float width, V col, int kind = LIT, float phase = 0) {
        V l = b - a;
        float len = l.length();
        if (len > .001f)
            box((a + b) * .5f, {width, len, width}, col, kind, phase, atan2f(l.x, l.z),
                acosf(limit(l.y / len, -1, 1)));
    }
    void ring(V p, float r, V c, float width = .052f, float time = 0, int n = 40) {
        for (int i = 0; i < n; i++) {
            float a = 2 * PI * i / n + time, b = 2 * PI * (i + 1) / n + time;
            beam(p + V{cosf(a) * r, 0, sinf(a) * r}, p + V{cosf(b) * r, 0, sinf(b) * r}, width, c);
        }
    }
};
struct Site {
    float x, z, w, d, scale;
    V color;
    int style;
    float height = 0;
    App app{};
};
struct City {
    Batch base, live;
    vector<Site> sites;
    vector<Instance> roofs;
    float load = 0, heat = 0, flow = 0;
    std::mt19937 rng{2132};
    float rnd() { return (rng() >> 8) * (1.f / 16777216.f); }
    float range(float a, float b) { return mix(a, b, rnd()); }
    int coin(int n) { return int(rng() % n); }
    City() {
        sites = {{-9.4f, 0, 3.5, 3.7, 1.0, ice, 0},     {11, -10, 4.2, 4.1, 1.05, rose, 1},
                 {-17, -12, 4.4, 3.9, 1.15, violet, 2}, {16.5, 5, 3.6, 4, 1.02, ice, 3},
                 {-10, -22, 3.4, 3, .99, gold, 4},      {-9, 12, 3.2, 3.4, .7, rose, 5},
                 {9, 10, 3.3, 3.3, .72, violet, 6},     {10, -24, 3.6, 3.9, 1.12, ice, 6},
                 {-17, 4, 4, 4.6, 1.05, blue, 8},       {17, -15, 4, 3, 1.32, gold, 9},
                 {-10, -35, 4, 4, 1.3, ice, 4},         {9, 20, 3.5, 3.5, .61, ice, 7},
                 {-9, 20, 3, 3, .67, gold, 2},          {-18, 14, 3, 4, .97, ice, 1},
                 {16.8, 15, 3.6, 3.2, .85, rose, 5},    {9, -39, 3.3, 4, 1.32, violet, 0},
                 {-25, 1, 4, 3, 1.1, rose, 4},          {24, -2, 3, 3, 1.32, jade, 6},
                 {-23, -25, 3.4, 3.6, 1.46, ice, 3},    {21, -29, 4, 4, 1.5, rose, 2},
                 {-24, 15, 4, 4, 1.05, violet, 1},      {23, 14, 4, 3, 1, gold, 7},
                 {-10, 29, 3, 3, .86, blue, 6},         {9, 29, 3, 3, .74, rose, 8}};
        landscape();
        for (auto row : {&base.cubes, &base.rounds})
            for (auto& obj : *row) {
                if (obj.type == GLASS && obj.size.y > 3 && obj.pos.y < obj.size.y * .5f + .6f)
                    roofs.push_back(obj);
            }
    }
    void tower(Batch& b, float x, float z, float w, float d, float h, V c, int style, int seed, bool detail,
               bool app = false) {
        bool round = style == 1 || style == 6;
        float top = h + .46f;
        auto slab = [&](float y, float w1, float h1, float d1, V color = {}, int material = METAL,
                        bool curved = false) {
            b.box({x, y, z}, {w1, h1, d1}, color, material, seed, 0, 0, curved);
        };
        slab(.46f + h * .5f, w, h, d, c, GLASS, round);
        if (h < 1.5)
            return;
        slab(top - .08f, w + .08, .18f, d + .08, {}, METAL, round);
        if (style != 4 && style != 8)
            slab(top - .24f, w + .09, .066f, d + .09, c * 1.55, LIT, round);
        if (!detail) {
            if (style % 3 == 0)
                slab(top + h * .05f, w * .65f, h * .11f, d * .61f, c, GLASS);
            return;
        }
        float peak = top;
        if (style == 0 || style == 2 || style == 4 || style == 9) {
            int steps = style == 0 ? 3 : 2;
            for (int i = 0; i < steps; i++) {
                float s = .79f - .225f * i, hh = h * (style == 0 ? .069f : .048f);
                slab(peak + hh * .5f, w * s, hh, d * s, c, GLASS);
                peak += hh;
                slab(peak, w * s + .025, .075f, d * s + .025, c * 1.8, LIT);
            }
        } else {
            slab(top + .29f, w * .63, .6, d * .61, c * .13f, METAL, round);
            slab(top + .6f, w * .63, .055f, d * .61, c, LIT, round);
            peak += .63;
        }
        if (style % 3 == 0 || style == 4 || style == 1) {
            float height = h * (style == 0 ? .17f : .114f) + .33f;
            slab(peak + height * .45f, .085, height, .085, c * .48f, LIT);
            slab(peak + height * .17f, .235, height * .4f, .235);
            slab(peak + height, .128, .13, .128, rose * 4, BEACON);
            for (float i : {-.22f, .22f}) {
                b.box({x + w * i, top + .5f, z + d * .18f}, {.067, 1.3, .067}, {});
                b.box({x + w * i, top + 1.17f, z + d * .18f}, {.09, .09, .09}, rose * 3, BEACON,
                      seed * .3f);
            }
        }
        if (round) {
            for (float f : {.22f, .62f, .86f, .9f})
                slab(.4 + h * f, w + .056, .065, d + .056, c * 1.4, LIT, true);
            for (int k = 0; k < 6; k++) {
                float a = k * PI / 3;
                b.box({x + cosf(a) * w * .5f, h * .5f + .5f, z + sinf(a) * d * .5f}, {.105, h, .11},
                      c * .38f, METAL);
            }
        } else {
            for (int k : {-1, 1})
                for (int j : {-1, 1}) {
                    float cx = x + w * .499f * k, cz = z + d * .499f * j;
                    b.box({cx, .5f + h * .49f, cz}, {.135f, h, .135f}, c * .09f);
                    if (style == 0 || style == 3 || style == 7 || style == 8) {
                        float hh = h * (style == 0 ? .83f : .49f);
                        b.box({cx, .41f + h - hh * .5f, cz + .065f * j}, {.064, hh, .053}, c * 1.55, LIT);
                    }
                }
            if (style == 5 || style == 3 || style == 9) {
                for (int k = 1; k < 6; k++)
                    slab(.4 + h * k / 6, w + .1, .063, d + .1, c * (k == 5 ? 1.8 : .53), LIT);
            }
            if (style == 2 || style == 3 || style == 4 || style == 8) {
                for (float side : {-.29f, .29f}) {
                    b.box({x + side * w, h * .53f, z}, {.18f, h * 1.035f, d + .18f}, c * .14f);
                    b.box({x + side * w, h * .76f, z + d * .5f + .1f}, {.058f, h * .49f, .064f}, c * 1.5,
                          LIT);
                }
            }
            if (((app && (seed < 18 || seed % 3 == 0)) || seed % 7 == 2) && h > 4) {
                float sh = std::min(h * .35f, 4.2f), sw = w * .44f;
                b.box({x, top - sh * .5f - .62f, z + d * .5f + .07f}, {sw, sh, .08f}, c, SCREEN, seed);
            }
        }
        if (app) {
            slab(.86f, w + .55f, .95f, d + .55f, c, GLASS, round);
            slab(1.35f, w + .62f, .065f, d + .62f, c * 2, LIT, round);
        }
    }
    void landscape() {
        for (int side : {-1, 1}) {
            for (int j = -4; j <= 4; j++) {
                tower(base, j * 4.8f, side * 125.f, 4.6f, 5, 9 + (j * j * 7) % 12, ice, 3, 55, false);
            }
            base.box({side * 68.f, -.36, 0}, {125, 1.58, 260}, V{.008, .011, .042});
            base.box({side * 5.49f, .31f, 0}, {.06, .09, 260}, ice * 1.4f, LIT);
            for (int j = -18; j <= 18; j++) {
                base.box({side * 5.66f, .64f, j * 6.f}, {.17, .46, .19}, {});
                base.box({side * 5.66f, .89f, j * 6.f}, {.13, .08, .16}, gold * 2, LIT);
            }
            for (float x : {6.3f, 13.5f, 20.2f, 27.1f, 34.4f, 41.5f, 48.6f}) {
                base.box({side * x, .46f, 0}, {1.4, .062, 200}, ice, ROAD);
                for (int s : {-1, 1})
                    base.box({side * x + s * .694f, .51f, 0}, {.036, .044, 200}, (s > 0 ? ice : rose) * .61,
                             LIT);
            }
            for (int i = 0; i < 14; i++)
                for (int j = -17; j <= 14; j++) {
                    float x = (9.87f + i * 7) * side, z = j * 7.f + 3.1f;
                    bool near = std::abs(z) < 45 && i < 4;
                    int n = near ? 2 : 1;
                    for (int k = 0; k < n; k++)
                        for (int l = 0; l < n; l++) {
                            float a = x + (k - (n - 1) * .5f) * 2.94f + range(-.18, .18);
                            float b = z + (l - (n - 1) * .5f) * 2.92f + range(-.18, .18);
                            float w = range(1.28, 2.53) * (near ? 1 : 1.74),
                                  d = range(1.21, 2.42) * (near ? 1 : 1.82);
                            bool skip = false;
                            for (auto& p : sites)
                                if (fabs(p.x - a) < (p.w + w) / 2 + .19 &&
                                    fabs(p.z - b) < (p.d + d) / 2 + .24)
                                    skip = true;
                            for (float rz : {-30.f, -16.f, 6.f, 16.f, 25.f, 35.f})
                                if (fabs(b - rz) < d * .5 + .79)
                                    skip = true;
                            if (skip)
                                continue;
                            float h = range(1.1, 5.85);
                            if (!near)
                                h = 1.7f + powf(rnd(), 2.1) * ((fabs(a) < 13) ? 12 : 24);
                            else if (z < 8 && i >= 1)
                                h *= range(1.15, 2.8);
                            else if (z < -5)
                                h *= 1.6;
                            else if (z > 16)
                                h *= .76;
                            else if (i >= 2)
                                h *= 1.57;
                            if (fabs(z - 40) < 14 && fabs(a) < 14)
                                h = std::min(h, 3.8f);
                            V c = palette[coin(8)];
                            int style = coin(10), seed = coin(976);
                            tower(base, a, b, w, d, h, c, style, seed, near);
                        }
                }
        }
        for (float z : {-30.f, -16.f, 6.f, 16.f, 25.f, 35.f}) {
            float h = (z == 6 ? 2.7f : 1.58f);
            base.box({0, h, z}, {1.42, .34, 108}, blue, ROAD, 0, PI / 2);
            for (int j : {-1, 1}) {
                base.box({0, h + .16f, z + j * .69f}, {108, .07, .055}, (j == 1 ? rose : ice) * 1.73f, LIT);
                base.box({0, h - .14f, z + j * .69f}, {108, .05, .053}, blue * 1.3f, LIT);
                for (float x : {4.4f, 12.5f, 19.9f, 27.f, 35.f, 42.f}) {
                    base.box({x * j, h * .5f - .12f, z}, {.35, h, 1.12}, blue * .057f);
                    base.box({x * j, h * .7f, z + .565f}, {.065, h * .57f, .02}, ice * 1.6, LIT);
                }
                if (z == 6) {
                    for (int k : {-1, 1}) {
                        float x = 4.4f * j, zb = z + k * .77f;
                        base.box({x, h + 1.45f, zb}, {.13, 3.65, .13}, ice * .11f);
                        base.box({x, h + 3.23f, zb}, {.115, .115, .115}, rose * 4, BEACON);
                        for (int q = 1; q <= 6; q++)
                            base.beam({x, h + 3.f - q * .16f, zb}, {x - q * j * .64f, h + .21f, zb}, .025f,
                                      ice * 1.27);
                    }
                }
            }
        }
        base.box({0, -.031, 0}, {11.04, .06, 256}, ice, RIVER);
    }
    void assign(const Stats& s, bool reset) {
        int n = std::min(sites.size(), s.apps.size());
        vector<bool> taken(n, false);
        for (auto& site : sites) {
            bool found = false;
            if (!reset)
                for (int i = 0; i < n; i++)
                    if (s.apps[i].name == site.app.name) {
                        site.app = s.apps[i];
                        taken[i] = true;
                        found = true;
                        break;
                    }
            if (!found)
                site.app = {};
        }
        int idx = 0;
        for (int j = 0; j < n; j++)
            if (!taken[j]) {
                while (!sites[idx].app.name.empty())
                    idx++;
                sites[idx++].app = s.apps[j];
            }
    }
    void update(const Stats& s, float t, float dt, int selected, bool snap) {
        live.clear();
        float k = snap ? 1 : 1 - expf(-dt * 2.6f);
        load = mix(load, limit(s.cpu / 100), k);
        heat = mix(heat, limit((s.temp - 80) / 7), k);
        flow = mix(flow, limit(log10f(1 + std::max(0., s.down + s.up) / 1024.) / 4.75f), k);
        for (int i = 0; i < (int)sites.size(); i++) {
            Site& p = sites[i];
            bool active = !p.app.name.empty();
            float amount = log2f(1 + p.app.mib / 5.0f);
            float h = active ? 6.2f + std::min(amount * 1.34f, 14.1f) : 3.3f + (i * 31 % 8) * .57f;
            if (!active && i < 5)
                h = 11.f + 2 * (i % 3);
            h *= p.scale * (.94 + .15 * s.ram());
            p.height = mix(p.height, h, k);
            V color = (selected == i ? jade : p.color) * (1 + limit(p.app.cpu / 22) * .61);
            tower(live, p.x, p.z, p.w, p.d, p.height, color, p.style, i + 13, true, active);
            if (i == 0 || i == 1 || i == 8 || selected == i) {
                float y = p.height + 1.42f + .115f * sinf(t + i);
                live.ring({p.x, y, p.z}, p.w * .77, color * 1.65, .052, t * .1);
                live.ring({p.x, y + .19f, p.z}, p.w * .68, color * .89, .03);
            }
        }
        // Commuters stay on the roads. Air traffic follows network throughput.
        for (int i = 0; i < 264; i++) {
            int side = i % 2 * 2 - 1;
            float off = wrap(i * 73.67f + t * (2.8f + .47f * (i % 7)), 96) - 48;
            V c = (i % 3 == 0 ? gold : (side > 0 ? rose : ice)) * 2.72f;
            if (i < 144) {
                float x = (i / 2 % 2 ? 1 : -1) * (6.23f + 7.01f * (i / 4 % 4)) + .26f * side;
                live.box({x, .56f, off * side}, {.084, .065, .33}, c, MOVER);
            } else {
                float z = std::array<float, 6>{-30, -16, 6, 16, 25, 35}[i / 2 % 6];
                live.box({off * side, z == 6 ? 2.95f : 1.83f, z + .27f * side}, {.38, .074, .099}, c,
                         MOVER);
            }
        }
        float share = std::max(0., s.down) / (std::max(0., s.down) + std::max(0., s.up) + .001);
        for (int i = 0; i < int(flow * 172); i++) {
            int dir = wrap(i * .618f, 1) < share ? 1 : -1;
            float along = wrap(19.67f * i + t * (5.2f + i % 6), 126) - 63;
            float x = dir * (.36f + wrap(i * 1.768f, 4.1f));
            float y = 6.54f + wrap(i * 2.311f, 8.94f) + sinf(along * .19f + i) * .41f;
            V p = {x, y, dir * along}, v = {0, 0, float(dir)};
            if (i % 4 == 1) {
                p = {dir * along, y + 10, (i % 3 == 0 ? -16.f : 6.f)};
                v = {float(dir), 0, 0};
            }
            V c = dir > 0 ? ice : rose;
            // Dark fuselage, narrow swept wings and engine trails.
            float yaw = i % 4 == 1 ? PI / 2 : 0;
            live.box(p, {.125, .055, .245}, V{.035, .042, .11}, MOVER, 0, yaw);
            live.box(p + V{0, .035f, 0}, {.08, .024, .1}, c * .27, MOVER, 0, yaw);
            V wing{v.z, 0, -v.x};
            for (float side : {-1.f, 1.f}) {
                V tip = p + wing * (.15f * side) - v * .094f;
                live.beam(p + v * .052f, tip, .03f, c * .45f, MOVER);
                live.box(tip, {.023, .019, .04}, c * 1.8f, MOVER, 0, yaw);
            }
            live.beam(p + v * .113f, p + v * .16f, .052, white * 2.6, MOVER);
            live.beam(p - v * .126f, p - v * .46f, .039, c * 2.56, MOVER);
            live.beam(p - v * .46f, p - v * (.7f + .65f * flow), .022, c * 1.52, MOVER);
        }
    }
};
