#include "control.h"
#include "../third_party/stb_image_write.h"
#include <cstdio>
#include <cstring>
#include <memory>

int probe() {
    Monitor m;
    m.sample(0);
    SDL_Delay(600);
    auto s = m.sample(.6);
    printf("CPU %.1f%% (%d logical CPUs)   RAM %.2f / %.2f GiB   RX %s   TX %s   CPU temperature %s   %zu "
           "groups\n",
           s.cpu, s.cores, s.used, s.total, rate(s.down).c_str(), rate(s.up).c_str(),
           s.temp > 0 ? fmt("%.0f C", s.temp).c_str() : "unavailable", s.apps.size());
    return (s.cpu < 0 || s.total == 0) ? 1 : 0;
}
int launch(int argc, char** argv) {
    string path, mode = "skyline";
    bool demo = false, hide = false, full = false, eco = false, record = false;
    int w = 0, h = 0, frames = 1;
    float offset = 0;
    for (int i = 1; i < argc; i++) {
        string arg = argv[i];
        auto get = [&]() -> string {
            if (++i >= argc)
                throw fail("Missing value after " + arg);
            return argv[i];
        };
        if (arg == "--demo")
            demo = true;
        else if (arg == "--probe")
            return probe();
        else if (arg == "--hide")
            hide = true;
        else if (arg == "--fullscreen")
            full = true;
        else if (arg == "--eco")
            eco = true;
        else if (arg == "--snapshot")
            path = get();
        else if (arg == "--view")
            mode = get();
        else if (arg == "--time")
            offset = atof(get().c_str());
        else if (arg == "--record") {
            record = true;
            frames = atoi(get().c_str());
            if (frames <= 0)
                throw fail("Frame count must be positive");
        } else if (arg == "--size") {
            if (sscanf(get().c_str(), "%dx%d", &w, &h) != 2 || w < 800 || h < 500 || w > 7680 || h > 4320)
                throw fail("Use --size WIDTHxHEIGHT, between 800x500 and 7680x4320.");
        } else if (arg == "--help" || arg == "-h") {
            puts("WolfGrid 0.1   CyberCity for Linux\n"
                 "  --demo           Use clearly labeled sample data\n"
                 "  --probe          Print local readings and exit\n"
                 "  --fullscreen     Start in fullscreen\n"
                 "  --size 1280x720  Initial window size\n"
                 "  --eco            Lower resolution and cap at 20 fps\n"
                 "  --view NAME      skyline, aerial, tour, towers, focus or help\n"
                 "  --hide           Hide the controls (H restores them)\n"
                 "  --snapshot FILE  Render one frame as a PNG image\n"
                 "  --time SECONDS   Starting animation time\n"
                 "  --record N       Write N bottom-up RGBA frames to stdout at 24 fps\n"
                 "                   Add --demo --view showcase for the guided tour.");
            return 0;
        } else
            throw fail("Unknown argument " + arg);
    }
    bool capture = record || !path.empty();
    if (!capture && !getenv("DISPLAY") && !getenv("WAYLAND_DISPLAY") && !getenv("SDL_VIDEODRIVER"))
        throw fail("Start WolfGrid in a Linux desktop session or use --probe in a terminal.");
    if (capture && !getenv("DISPLAY") && !getenv("WAYLAND_DISPLAY")) {
        SDL_setenv("SDL_VIDEODRIVER", "offscreen", 0);
        SDL_setenv("EGL_PLATFORM", "surfaceless", 0);
    }
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER))
        throw fail(SDL_GetError());
    char* base = SDL_GetBasePath();
    assets = string(base ? base : "./") + "assets/";
    SDL_free(base);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_Rect display;
    if (!w) {
        w = 1440;
        h = 900;
        if (!capture && !SDL_GetDisplayUsableBounds(0, &display)) {
            w = std::max(800, std::min(w, display.w - 96));
            h = std::max(500, std::min(h, display.h - 106));
        }
    }
    auto win = SDL_CreateWindow(
        "WolfGrid  /  CyberCity", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, w, h,
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI |
            (capture ? SDL_WINDOW_HIDDEN : 0) | (full ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0));
    if (!win)
        throw fail(string("Could not open a window. This app requires a Linux desktop and OpenGL 3.3. ") +
                   SDL_GetError());
    SDL_SetWindowMinimumSize(win, 800, 500);
    auto bmp = SDL_LoadBMP((assets + "wolfgrid.bmp").c_str());
    if (bmp) {
        SDL_SetWindowIcon(win, bmp);
        SDL_FreeSurface(bmp);
    }
    auto context = SDL_GL_CreateContext(win);
    if (!context)
        throw fail(string("OpenGL 3.3 is required. ") + SDL_GetError());
    SDL_GL_SetSwapInterval(0);
    string gpu = (const char*)glGetString(GL_RENDERER);
    fprintf(stderr, "WolfGrid 0.1  |  %s  |  %s\n", SDL_GetCurrentVideoDriver(), gpu.c_str());
    Control a;
    Renderer renderer;
    Hud hud;
    a.demo = demo;
    a.hidden = hide;
    a.t = offset;
    a.eco = eco || (!capture && gpu.find("llvmpipe") != string::npos);
    auto initTime = double(SDL_GetPerformanceCounter()) / SDL_GetPerformanceFrequency();
    a.update(0, 0, float(w) / h);
    renderer.init(a.city);
    hud.init();
    if (!demo && capture)
        SDL_Delay(480);
    if (mode == "aerial")
        a.home(AERIAL);
    if (mode == "tour")
        a.home(TOUR);
    if (mode == "towers")
        a.list = true;
    if (mode == "help")
        a.help = true;
    a.yaw = a.tYaw;
    a.pitch = a.tPitch;
    a.distance = a.tDistance;
    a.origin = a.target;
    if (!demo && capture) {
        a.last = -2;
        a.sample(double(SDL_GetPerformanceCounter()) / SDL_GetPerformanceFrequency() - initTime);
    }
    a.update(0, 0, float(w) / h);
    if (mode == "focus" && !a.ordered().empty()) {
        a.focus(a.ordered().front());
        a.yaw = a.tYaw;
        a.pitch = a.tPitch;
        a.distance = a.tDistance;
        a.origin = a.target;
    }
    bool running = true, pressed = false, moved = false;
    int startX = 0, startY = 0, clicked = 0, mx = -100, my = -100;
    auto hand = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_HAND);
    auto normal = SDL_GetDefaultCursor();
    auto clock = []() { return double(SDL_GetPerformanceCounter()) / SDL_GetPerformanceFrequency(); };
    double start = clock(), prev = start;
    if (!demo && !capture) {
        a.last = -1.0;
        a.monitor.prevTime = initTime - start;
    }
    auto back = [&]() {
        if (a.hidden)
            a.hidden = false;
        else if (a.help || a.list)
            a.perform(DISMISS, win);
        else if (a.selected >= 0 || a.mode != SKY)
            a.home(SKY);
        else if (SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN)
            SDL_SetWindowFullscreen(win, 0);
        else
            running = false;
    };
    for (int f = 0; running; f++) {
        double tick = clock();
        float dt = capture ? (f == 0 ? 0 : 1.f / 24) : limit(tick - prev, 0, .16);
        prev = tick;
        SDL_GL_GetDrawableSize(win, &w, &h);
        int ww, hh;
        SDL_GetWindowSize(win, &ww, &hh);
        float sx = float(w) / std::max(1, ww), sy = float(h) / std::max(1, hh);
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT)
                running = false;
            if (e.type == SDL_WINDOWEVENT && e.window.event == SDL_WINDOWEVENT_LEAVE)
                mx = my = -100;
            if (e.type == SDL_WINDOWEVENT && e.window.event == SDL_WINDOWEVENT_FOCUS_LOST)
                pressed = a.dragging = false;
            if (e.type == SDL_KEYDOWN && !e.key.repeat) {
                int id = NONE;
                switch (e.key.keysym.sym) {
                case SDLK_q:
                    running = false;
                    break;
                case SDLK_ESCAPE:
                    back();
                    break;
                case SDLK_HOME:
                case SDLK_1:
                    id = SKY;
                    break;
                case SDLK_2:
                    id = AERIAL;
                    break;
                case SDLK_3:
                    id = TOUR;
                    break;
                case SDLK_l:
                    id = TAGS;
                    break;
                case SDLK_e:
                    id = QUALITY;
                    break;
                case SDLK_h:
                    id = HIDE;
                    break;
                case SDLK_d:
                    id = MODE;
                    break;
                case SDLK_SPACE:
                    id = PAUSE;
                    break;
                case SDLK_t:
                    a.hidden = false;
                    id = LIST;
                    break;
                case SDLK_F11:
                case SDLK_f:
                    id = EXPAND;
                    break;
                case SDLK_SLASH:
                case SDLK_F1:
                case SDLK_QUESTION:
                    a.hidden = false;
                    id = HELP;
                    break;
                case SDLK_EQUALS:
                case SDLK_PLUS:
                    a.zoom(1);
                    break;
                case SDLK_MINUS:
                    a.zoom(-1);
                    break;
                case SDLK_UP:
                    if (a.list)
                        id = UP;
                    else
                        a.orbit(0, 12);
                    break;
                case SDLK_DOWN:
                    if (a.list)
                        id = DOWN;
                    else
                        a.orbit(0, -12);
                    break;
                case SDLK_LEFT:
                    a.orbit(20, 0);
                    break;
                case SDLK_RIGHT:
                    a.orbit(-20, 0);
                    break;
                }
                if (id)
                    a.perform(id, win);
            }
            if (capture)
                continue;
            if (e.type == SDL_MOUSEWHEEL && !a.help) {
                float scroll = e.wheel.preciseY * (e.wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -1 : 1);
                if (a.list)
                    a.scroll = std::max(0, a.scroll - int(roundf(scroll * 2)));
                else
                    a.zoom(scroll);
            }
            if (e.type == SDL_MOUSEMOTION) {
                mx = e.motion.x * sx;
                my = e.motion.y * sy;
                if (pressed) {
                    if (std::abs(mx - startX) + std::abs(my - startY) > 4)
                        moved = true;
                    if (moved && (clicked == NONE || clicked >= SELECT) && !a.list && !a.help) {
                        a.dragging = true;
                        a.orbit(e.motion.xrel, e.motion.yrel);
                    }
                }
            }
            if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_LEFT) {
                pressed = true;
                moved = false;
                startX = mx = e.button.x * sx;
                startY = my = e.button.y * sy;
                clicked = hud.at(mx, my);
            }
            if (e.type == SDL_MOUSEBUTTONUP && e.button.button == SDL_BUTTON_LEFT) {
                if (pressed && !moved) {
                    if (clicked == NONE && !a.hidden && !a.help && !a.list) {
                        int k = a.pick(mx, my, w, h);
                        if (k >= 0)
                            clicked = SELECT + k;
                    }
                    a.perform(clicked, win);
                }
                pressed = a.dragging = false;
            }
        }
        if (!running)
            break;
        if (!capture && (SDL_GetWindowFlags(win) & SDL_WINDOW_MINIMIZED || w == 0 || h == 0)) {
            SDL_Delay(120);
            continue;
        }
        double now = capture ? (a.demo ? f / 24. : tick - start) : tick - start;
        if (record && demo && mode == "showcase") {
            if (f == 90)
                a.perform(LIST, win);
            if (f == 150)
                a.focus(0);
            if (f == 223)
                a.home(AERIAL);
            if (f == 296)
                a.home(TOUR);
            if (f == 392)
                a.home(SKY);
        }
        a.update(now, dt, float(w) / h);
        float quality = a.eco ? .72f : 1.22f;
        if (!capture) {
            quality = std::min(quality, (a.eco ? 1100.f : 2304.f) / w);
            quality = std::min(quality, (a.eco ? 850.f : 1800.f) / h);
        }
        renderer.render(a.city, a.cam, w, h, a.t, quality);
        hud.draw(a, w, h, mx, my);
        if (capture) {
            vector<unsigned char> px(w * h * 4);
            glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
            if (glGetError() != GL_NO_ERROR)
                throw fail("OpenGL error while capturing the frame.");
            if (record) {
                if (fwrite(px.data(), 1, px.size(), stdout) != px.size())
                    throw fail("Failed to write captured frames.");
            } else {
                stbi_flip_vertically_on_write(1);
                if (!stbi_write_png(path.c_str(), w, h, 4, px.data(), w * 4))
                    throw fail("Can't write image to " + path);
            }
            if (f + 1 >= frames)
                break;
        } else {
            bool hot = hud.at(mx, my) > 0 || (!a.hidden && a.hover >= 0);
            if (hand && normal && SDL_GetCursor() != (hot ? hand : normal))
                SDL_SetCursor(hot ? hand : normal);
            SDL_GL_SwapWindow(win);
            if (a.paused && !a.dragging &&
                fabs(a.yaw - a.tYaw) + fabs(a.pitch - a.tPitch) + fabs(a.distance - a.tDistance) < .005f &&
                (a.origin - a.target).length() < .005f) {
                // A still scene can sleep until the user interacts again.
                SDL_WaitEventTimeout(nullptr, 165);
            }
            double wait = (a.paused && !a.dragging ? 1. / 24
                           : a.eco                 ? 1. / 20
                                                   : 1. / 45) -
                          (clock() - tick);
            if (wait > .001)
                SDL_Delay(Uint32(wait * 1000));
        }
    }
    if (hand)
        SDL_FreeCursor(hand);
    SDL_GL_DeleteContext(context);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
int main(int argc, char** argv) {
    try {
        return launch(argc, argv);
    } catch (const std::exception& e) {
        fprintf(stderr, "WolfGrid: %s\n", e.what());
        if (SDL_WasInit(SDL_INIT_VIDEO) && SDL_GetCurrentVideoDriver() &&
            strcmp(SDL_GetCurrentVideoDriver(), "offscreen") != 0)
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "WolfGrid", e.what(), nullptr);
        SDL_Quit();
        return 1;
    }
}
