#pragma once
#include "ui.h"
struct Control {
    City city;
    Camera cam{};
    Stats stats;
    Monitor monitor;
    std::deque<Stats> history;
    int mode = SKY, selected = -1, hover = -1, scroll = 0;
    bool demo = false, paused = false, tags = true, help = false, list = false, hidden = false, eco = false,
         dragging = false;
    float yaw = .128f, pitch = .117f, distance = 42, tYaw = yaw, tPitch = pitch, tDistance = distance;
    V origin = {0, 9.4, 0}, target = origin;
    float t = 0, tourStart = 0;
    double last = -2;
    bool first = true;
    void sample(double now) {
        if (!first && (paused || now - last < 1))
            return;
        string keep = selected < 0 ? "" : city.sites[selected].app.name;
        stats = demo ? simulated(t) : monitor.sample(now);
        if (first) {
            history.clear();
            if (demo)
                for (int j = 44; j > 0; j--)
                    history.push_back(simulated(t - j));
        }
        history.push_back(stats);
        if (history.size() > 45)
            history.pop_front();
        city.assign(stats, first);
        if (selected >= 0 && city.sites[selected].app.name != keep) {
            selected = -1;
            home(SKY);
        }
        last = now;
    }
    void home(int m) {
        mode = m;
        selected = -1;
        target = {0, 9.4, 0};
        tYaw = yaw + wrap(.128f - yaw + PI, 2 * PI) - PI;
        if (m == AERIAL) {
            tPitch = 1.19;
            tDistance = 58;
            target.y = 3.3;
            tYaw = yaw + wrap(-yaw + PI, 2 * PI) - PI;
        } else {
            tPitch = .117;
            tDistance = 42;
        }
        tourStart = t;
    }
    void focus(int i) {
        if (i < 0 || i >= int(city.sites.size()) || city.sites[i].app.name.empty())
            return;
        selected = i;
        list = false;
        mode = 0;
        Site& s = city.sites[i];
        target = {s.x, s.height * .66f, s.z};
        float turn = s.x > 0 ? -.65f : .65f;
        tYaw = yaw + wrap(turn - yaw + PI, 2 * PI) - PI;
        tPitch = .34f;
        tDistance = std::max(19.f, s.height * 1.79f);
    }
    void resetData(bool isDemo) {
        demo = isDemo;
        paused = false;
        last = -2;
        first = true;
        scroll = 0;
        monitor = Monitor();
        home(SKY);
    }
    void update(double now, float dt, float aspect) {
        if (!paused)
            t += dt;
        sample(now);
        city.update(stats, t, paused ? 0 : dt, selected, first);
        first = false;
        if (mode == TOUR) {
            float p = t - tourStart;
            tYaw = yaw + wrap(.128f + sin(p * .126f) * .74f - yaw + PI, 2 * PI) - PI;
            tPitch = .27f - .144f * cos(p * .215f);
            tDistance = 42 + 6.3f * sinf(.18f * p);
        }
        if (selected >= 0)
            target.y = city.sites[selected].height * .66f;
        float k = 1 - expf(-dt * (dragging ? 26 : 5.9));
        yaw = mix(yaw, tYaw, k);
        pitch = mix(pitch, tPitch, k);
        distance = mix(distance, tDistance, k);
        origin = origin + (target - origin) * k;
        cam.set(yaw, pitch, distance, origin, aspect);
        // Keep the camera above the foreground, including during an orbit.
        // The extra margin falls off smoothly near the edge of each roof.
        float roof = 3;
        auto checkRoof = [&](float x, float z, float radius, float height) {
            float dx = fabsf(cam.eye.x - x), dz = fabsf(cam.eye.z - z);
            if (dx > radius + 6 || dz > radius + 6)
                return;
            float u = limit((std::max(dx, dz) - radius) / 6);
            roof = std::max(roof, mix(height, 3.f, u * u * (3 - 2 * u)));
        };
        for (auto& p : city.sites)
            checkRoof(p.x, p.z, std::max(p.w, p.d) * .5f + .7f, p.height * 1.24f + 1.5f);
        for (auto& row : city.roofs)
            checkRoof(row.pos.x, row.pos.z, std::max(row.size.x, row.size.z) * .5f,
                      1.14f * row.size.y + 1.8f);
        if (cam.eye.y < roof) {
            V newEye = cam.eye;
            newEye.y = roof;
            cam.set(yaw, atan2f(roof - origin.y, distance * cosf(pitch)), (newEye - origin).length(),
                    origin, aspect);
        }
    }
    void orbit(float dx, float dy) {
        if (mode == TOUR) {
            tYaw = yaw;
            tPitch = pitch;
        }
        mode = 0;
        tYaw -= dx * .0047f;
        tPitch = limit(tPitch + dy * .0047f, .05, 1.5);
    }
    void zoom(float wheel) {
        mode = 0;
        tDistance = limit(tDistance * expf(-wheel * .105f), selected < 0 ? 21.f : 12.f, 87.f);
    }
    vector<int> ordered() const {
        vector<int> indices;
        for (int i = 0; i < int(city.sites.size()); i++)
            if (!city.sites[i].app.name.empty())
                indices.push_back(i);
        std::sort(indices.begin(), indices.end(),
                  [&](int a, int b) { return city.sites[a].app.mib > city.sites[b].app.mib; });
        return indices;
    }
    int pick(float mx, float my, float w, float h) const {
        V ray = cam.forward + cam.right * ((mx * 2 - w) / h * FOV) + cam.up * ((1 - 2 * my / h) * FOV);
        float best = 999;
        int idx = -1;
        for (int i = 0; i < (int)city.sites.size(); i++) {
            auto& p = city.sites[i];
            if (p.app.name.empty())
                continue;
            float a = .1, b = best;
            auto axis = [&](float eye, float d, float center, float half) {
                if (fabs(d) < 1e-6f) {
                    if (fabs(eye - center) > half)
                        b = -1;
                    return;
                }
                float u = (center - eye - half) / d, v = (center - eye + half) / d;
                a = std::max(a, std::min(u, v));
                b = std::min(b, std::max(u, v));
            };
            axis(cam.eye.x, ray.x, p.x, p.w * .51f);
            axis(cam.eye.z, ray.z, p.z, p.d * .51f);
            axis(cam.eye.y, ray.y, p.height * .54f, p.height * .54f);
            if (a < b) {
                best = a;
                idx = i;
            }
        }
        return idx;
    }
    void perform(int id, SDL_Window* win) {
        if (id >= SELECT) {
            focus(id - SELECT);
            return;
        }
        switch (id) {
        case SKY:
        case AERIAL:
        case TOUR:
            home(id);
            break;
        case MODE:
            resetData(!demo);
            break;
        case PAUSE:
            paused = !paused;
            break;
        case EXPAND:
            if (win)
                SDL_SetWindowFullscreen(win, (SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN)
                                                 ? 0
                                                 : SDL_WINDOW_FULLSCREEN_DESKTOP);
            break;
        case HELP:
            help = !help;
            list = false;
            break;
        case LIST:
            list = !list;
            help = false;
            scroll = 0;
            break;
        case TAGS:
            tags = !tags;
            break;
        case DISMISS:
            list = help = false;
            break;
        case UNSELECT:
            home(SKY);
            break;
        case UP:
            scroll = std::max(0, scroll - 4);
            break;
        case DOWN:
            scroll += 4;
            break;
        case QUALITY:
            eco = !eco;
            break;
        case HIDE:
            hidden = !hidden;
            help = list = false;
            break;
        case NONE:
            if (help || list)
                help = list = false;
            else if (selected >= 0)
                home(SKY);
            break;
        }
    }
};
struct Hud : Paint {
    void graph(float x, float y, float width, float height, const std::deque<Stats>& history, int metric,
               Color c) {
        float prev = 0, px = 0;
        for (int i = 0; i < 3; i++)
            rect(x, y + i * height * .5f, width, 1, 0x9ebadd1a);
        for (int j = 0; j < int(history.size()); j++) {
            auto& s = history[j];
            float f = metric == 0 ? s.cpu / 100 : s.ram();
            if (f < 0)
                continue;
            float xx = x + width * (1 - (history.size() - 1 - j) / 44.f), yy = y + height * (1 - limit(f));
            if (px > 0) {
                float base = y + height;
                tri({px, prev}, {px, base}, {xx, base}, alpha(c, 29));
                tri({px, prev}, {xx, yy}, {xx, base}, alpha(c, 29));
                line(px, prev, xx, yy, c, 1.7);
            }
            px = xx;
            prev = yy;
        }
        if (px) {
            disk(px, prev, 4, alpha(c, 56));
            disk(px, prev, 2.3, c);
        }
    }
    void button(float x, float y, int id, string hint, bool active = false, int glyph = 0) {
        bool hot = hit(x - 18, y - 18, 36, 36, id, hint);
        if (hot || active)
            round(x - 17, y - 17, 34, 34, 7, hot ? 0x345373cc : 0x144057ff);
        icon(glyph ? glyph : id, x, y, hot || active ? aqua : textC);
    }
    void top(const Control& a) {
        rect(0, 0, w, 137, 0x04071add, 0x05091a00);
        float mid = 42;
        logo(28, mid - 20, 41);
        float end = label("WOLF", 80, mid, 24, textC, false, 1.7);
        label("GRID", end, mid, 24, aqua, false, 1.7);
        float x = w / 2 - 167;
        panel(x, mid - 21, 334, 42, 11, 0x070e21e9);
        const char* titles[] = {"Skyline", "Aerial", "Tour"};
        for (int i = 0; i < 3; i++) {
            float xx = x + 4 + 110 * i;
            bool hot = hit(xx, mid - 18, 106, 36, SKY + i, fmt("%d   %s view", i + 1, titles[i]));
            bool on = a.mode == i + SKY;
            Color c = on ? aqua : hot ? textC : soft;
            if (hot || on)
                round(xx, mid - 17, 106, 34, 8, on ? 0x144359ff : slate);
            float center = xx + 53, tw = measure(titles[i], 15);
            icon(SKY + i, center - tw / 2 - 4, mid, c, .88);
            label(titles[i], center + 13, mid, 15, c, false, 0, .5);
        }
        panel(w - 197, mid - 21, 170, 42, 11, 0x070e21e9);
        button(w - 174, mid, TAGS, "Tower labels  [L]", a.tags);
        button(w - 133, mid, PAUSE, a.paused ? "Resume  [Space]" : "Pause  [Space]", a.paused,
               a.paused ? -PAUSE : PAUSE);
        button(w - 92, mid, EXPAND, "Fullscreen  [F]");
        button(w - 51, mid, HELP, "Controls & display  [?]", a.help);
        Color c = a.paused ? amber : a.demo ? amber : mint;
        string title = a.paused ? (a.demo ? "DEMO II" : "PAUSED") : a.demo ? "DEMO" : "LIVE";
        float width = measure(title, 13, true, 1.35) + 36;
        x = w - 210 - width;
        bool hot = hit(x, mid - 17, width, 34, MODE,
                       a.demo ? "Switch to live data  [D]" : "Try simulated data  [D]");
        panel(x, mid - 15, width, 30, 15, hot ? slate : ink, alpha(c, 100));
        disk(x + 15, mid, 6, alpha(c, 33));
        disk(x + 15, mid, 3.4, c);
        label(title, x + 26, mid, 13, c, true, 1.35);
    }
    void dock(const Control& a) {
        rect(0, h - 170, w, 170, 0x03061600, 0x030616ca);
        const auto& s = a.stats;
        float bar = std::min(1220.f, w - 54), x = (w - bar) * .5f, y = h - 110;
        panel(x, y, bar, 86, 15, 0x070d20f5, 0xb6ccff54);
        float row = y + 25, mid = y + 55;
        float start = x;
        for (float f : {.195f, .418f, .689f, .842f})
            rect(x + bar * f, y + 18, 1, 50, stroke);
        x += 23;
        icon(30, x + 8, row, aqua, .91);
        label("CPU", x + 27, row, 13, soft, true, 1.4);
        float end = label(s.cpu < 0 ? "--" : fmt("%.0f", s.cpu), x, mid, 27);
        label("%", end + 4, mid + 2, 16, aqua);
        graph(start + bar * .195f - 96, row + 1, 74, 31, a.history, 0, aqua);
        x = start + bar * .195f + 22;
        icon(31, x + 9, row, lilac);
        label("MEMORY", x + 28, row, 13, soft, true, 1.4);
        end = label(s.total > 0 ? fmt("%.1f", s.used) : "--", x, mid, 26);
        string total = fmt("/ %.1f GiB", s.total);
        end = label(total, end + 6, mid + 3, 13, soft, true);
        float free = start + bar * .418 - end - 18;
        if (free > 38)
            graph(end + 12, row + 1, free - 12, 31, a.history, 1, lilac);
        x = start + bar * .418 + 22;
        for (int i = 0; i < 2; i++) {
            Color c = i ? pink : mint;
            icon(i ? 33 : 32, x + 6, row, c);
            label(i ? "UPLOAD" : "DOWNLOAD", x + 20, row, 12, soft, true, 1.05);
            auto speed = rate(i ? s.up : s.down);
            auto split = speed.find(' ');
            end = label(speed.substr(0, split), x, mid, bar < 1070 ? 20 : 23);
            if (split != string::npos)
                label(speed.substr(split + 1), end + 6, mid + 2, 13, c, true);
            x += bar * .132f;
        }
        x = start + bar * .689f + 22;
        Color heat = s.temp >= 80 ? red : amber;
        icon(34, x + 6, row, heat);
        label("CPU TEMP", x + 24, row, 12, soft, true, 1.1);
        if (s.temp > 0) {
            end = label(fmt("%.0f", s.temp), x, mid, 27, heat == red ? red : textC);
            disk(end + 8, mid - 6, 3.3, heat);
            disk(end + 8, mid - 6, 1.8, ink);
            label("C", end + 14, mid, 20, heat);
        } else
            label("No sensor", x, mid, 17, soft);
        x = start + bar * .842f + 14;
        float width = start + bar - 14 - x;
        bool hot = hit(x, y + 13, width, 60, LIST, "Inspect process groups  [T]");
        round(x, y + 13, width, 60, 10, hot || a.list ? 0x204860ff : 0x152944ff);
        icon(LIST, x + 23, y + 43, aqua, .9);
        label("Towers", x + 42, y + 33, 16);
        label(fmt("%d mapped", int(a.ordered().size())), x + 42, y + 54, 12, soft, true);
        icon(a.list ? DOWN : UP, x + width - 17, y + 43, soft, .87);
    }
    void markers(const Control& a) {
        auto& sites = a.city.sites;
        vector<Hit> tags;
        vector<int> ids;
        if (a.selected >= 0)
            ids.push_back(a.selected);
        if (a.hover >= 0 && a.hover != a.selected)
            ids.push_back(a.hover);
        if (a.tags && a.selected < 0)
            for (int i : a.ordered())
                if (i != a.hover)
                    ids.push_back(i);
        for (int i : ids) {
            const auto& p = sites[i];
            bool focus = i == a.hover || i == a.selected;
            if (tags.size() >= 3 && !focus)
                break;
            V pt = a.cam.project({p.x, p.height + .79f, p.z}, w, h);
            if (pt.z < 1 || pt.x < 20 || pt.x > w - 20 || pt.y < 72 || pt.y > h - 130)
                continue;
            if (a.list && pt.x > w - 410)
                continue;
            float wide = measure(p.app.name, 14, true) + 34;
            float dx = pt.x < w / 2 ? -1 : 1;
            float xx = pt.x + dx * 31 - (dx < 0 ? wide : 0), yy = pt.y - 52;
            if (yy < 80)
                yy = pt.y + 14;
            if (a.stats.temp >= 80 && yy < 124 && xx < w * .5f + 160 && xx + wide > w * .5f - 160)
                yy = 125;
            if (xx < 18 || xx + wide > w - 18 || (a.list && xx + wide > w - 422))
                continue;
            bool blocked = false;
            for (auto& r : tags)
                if (xx < r.x + r.w + 11 && xx + wide + 11 > r.x && yy + 44 > r.y && yy < r.y + r.h + 13)
                    blocked = true;
            if (blocked)
                continue;
            Color col = focus ? mint : rgb(p.color * 1.56f + V{.17, .18, .13});
            float edge = dx < 0 ? xx + wide : xx;
            line(pt.x, pt.y, edge, yy + 15, alpha(col, 210), 1.4);
            disk(pt.x, pt.y, 6, ink);
            disk(pt.x, pt.y, 4, col);
            disk(pt.x, pt.y, 1.8, textC);
            bool hot = hit(xx, yy, wide, 30, SELECT + i, "Inspect " + p.app.name);
            panel(xx, yy, wide, 30, 7, hot ? slate : ink, alpha(col, 153));
            disk(xx + 13, yy + 15, 3.2, col);
            label(p.app.name, xx + 23, yy + 15, 14, textC, true);
            tags.push_back(actions.back());
        }
    }
    void info(const Control& a) {
        int i = a.selected >= 0 ? a.selected : a.hover;
        if (i < 0 || a.list || a.help)
            return;
        auto& p = a.city.sites[i];
        float xx = 27, yy = h - 222;
        panel(xx, yy, 310, 95);
        hit(xx, yy, 310, 95, BLANK);
        label(p.app.name, xx + 18, yy + 25, 19, aqua, true);
        if (a.selected >= 0 && hit(xx + 265, yy + 5, 40, 38, UNSELECT, "Return to skyline"))
            round(xx + 267, yy + 8, 34, 32, 7, slate);
        if (a.selected >= 0)
            icon(DISMISS, xx + 284, yy + 24, soft);
        label(fmt("%d process%s", p.app.count, p.app.count == 1 ? "" : "es"), xx + 18, yy + 51, 13, soft,
              true);
        label(fmt("%.1f%% CPU    %s RSS", p.app.cpu, rss(p.app.mib).c_str()), xx + 18, yy + 74, 14, textC,
              true);
    }
    void drawer(Control& a) {
        auto order = a.ordered();
        int page = std::min(13, int((h - 350) / 36));
        a.scroll = int(limit(a.scroll, 0, std::max(0, int(order.size()) - page)));
        float width = 392, x = w - width - 27, y = h - 130 - (144 + 36 * page);
        panel(x, y, width, 144 + 36 * page, 13, 0x070d20fc);
        hit(x, y, width, 144 + 36 * page, BLANK);
        label("Application towers", x + 20, y + 29, 21);
        button(x + width - 26, y + 29, DISMISS, "Close  [Esc]");
        label("PROCESS GROUP", x + 20, y + 71, 12, muted, true, 1.1);
        label("CPU", x + 247, y + 71, 12, muted, true, 1.1, 1);
        label("RSS", x + width - 21, y + 71, 12, muted, true, 1.1, 1);
        rect(x + 17, y + 88, width - 34, 1, stroke);
        if (order.empty())
            label("No readable process groups", x + 20, y + 118, 15, soft);
        for (int j = 0; j < page && a.scroll + j < (int)order.size(); j++) {
            int idx = order[a.scroll + j];
            auto& p = a.city.sites[idx];
            float yy = y + 108 + j * 36;
            bool hot = hit(x + 10, yy - 17, width - 20, 34, SELECT + idx);
            if (hot || idx == a.selected)
                round(x + 10, yy - 17, width - 20, 34, 6, slate);
            disk(x + 24, yy, 4, rgb(p.color * 1.4f + V{.19, .13, .14}));
            label(p.app.name, x + 39, yy, 15, textC, true);
            label(fmt("%.1f%%", p.app.cpu), x + 247, yy, 14, soft, true, 0, 1);
            label(rss(p.app.mib), x + width - 21, yy, 14, soft, true, 0, 1);
        }
        y += 36 * page + 116;
        label(fmt("%d-%d of %d   /   %d groups", order.empty() ? 0 : a.scroll + 1,
                  std::min(a.scroll + page, int(order.size())), int(order.size()),
                  int(a.stats.apps.size())),
              x + 20, y, 13, soft, true);
        if (a.scroll > 0)
            button(x + width - 65, y, UP, "Previous towers");
        if (int(order.size()) > a.scroll + page)
            button(x + width - 26, y, DOWN, "More towers");
    }
    void guide(const Control& a) {
        rect(0, 0, w, h, 0x0205159e);
        hit(0, 0, w, h, DISMISS);
        float x = (w - 650) / 2, y = (h - 506) / 2;
        panel(x, y, 650, 506, 16, 0x080f23fd, 0x7996ca90);
        hit(x, y, 650, 506, BLANK);
        logo(x + 26, y + 20, 35);
        label("WolfGrid", x + 71, y + 38, 24);
        label("CYBERCITY   /   0.1", x + 196, y + 39, 13, aqua, true, 1.3);
        button(x + 620, y + 36, DISMISS, "Close  [Esc]");
        rect(x + 27, y + 72, 596, 1, stroke);
        label("Reading the city", x + 28, y + 99, 18);
        const char* lines[] = {"Taller towers use more RAM. CPU activity brightens the lights.",
                               "Cyan aircraft show downloads. Pink aircraft show uploads.",
                               "At 80 C the city turns red if a CPU sensor is available.",
                               "Up to 24 groups share the skyline, ranked by combined RSS."};
        for (int i = 0; i < 4; i++)
            label(lines[i], x + 28, y + 130 + i * 24, 14, soft, true);
        rect(x + 27, y + 229, 596, 1, stroke);
        const char* left[] = {"Drag  /  Scroll", "Click a tower", "1   2   3", "T   /   L", "F   /   H"};
        const char* right[] = {"Orbit  /  Zoom", "Inspect a group", "Camera views", "Towers  /  Labels",
                               "Fullscreen  /  Hide UI"};
        const char* left2[] = {"Space", "D", "E", "Esc", "Q"};
        const char* right2[] = {"Pause or resume", "Demo or live data", "Toggle eco mode",
                                "Close or go back", "Quit"};
        for (int i = 0; i < 5; i++) {
            float yy = y + 258 + 27 * i;
            label(left[i], x + 28, yy, 14, aqua, true);
            label(right[i], x + 173, yy, 14, textC);
            label(left2[i], x + 392, yy, 14, aqua, true);
            label(right2[i], x + 469, yy, 14, textC);
        }
        for (int i = 0; i < 2; i++) {
            float xx = x + 27 + i * 303;
            bool on = i ? a.demo : a.eco;
            auto hot = hit(xx, y + 397, 290, 45, i ? MODE : QUALITY);
            round(xx, y + 397, 290, 45, 8, hot ? 0x205065ff : slate);
            label(i ? (a.demo ? "Switch to live data" : "Try demo data")
                    : (a.eco ? "Eco mode on  /  20 fps" : "Eco mode off  /  45 fps"),
                  xx + 145, y + 419, 15, on ? amber : aqua, false, 0, .5);
        }
        label("Local only   /   Read-only monitoring   /   1 second updates", x + 325, y + 473, 13, muted,
              true, 0, .5);
    }
    void draw(Control& a, int width, int height, float mouseX, float mouseY) {
        begin(width, height, mouseX, mouseY);
        if (a.hidden) {
            a.hover = -1;
            return;
        }
        a.hover =
            (!a.dragging && !a.list && !a.help && my > 85 && my < h - 127) ? a.pick(mx, my, w, h) : -1;
        markers(a);
        top(a);
        dock(a);
        info(a);
        if (a.stats.temp >= 80 && !a.list) {
            string msg = fmt("HIGH CPU TEMPERATURE   %.0f C", a.stats.temp);
            panel(w / 2 - 155, 83, 310, 35, 8, 0x4a0b21f9, red);
            label(msg, w / 2, 100, 14, textC, true, 1, .5);
        }
        if (a.list)
            drawer(a);
        if (a.help)
            guide(a);
        for (auto it = actions.rbegin(); it != actions.rend(); it++)
            if (it->contains(mx, my)) {
                if (!it->hint.empty() && !a.dragging) {
                    float width = measure(it->hint, 13, true) + 24;
                    float xx = limit(it->x + it->w / 2 - width / 2, 8, w - width - 8),
                          yy = it->y > h / 2 ? it->y - 43 : it->y + it->h + 12;
                    panel(xx, yy, width, 30, 7);
                    label(it->hint, xx + 12, yy + 15, 13, textC, true);
                }
                break;
            }
        finish();
    }
};
