#include "../src/control.h"
#include <cassert>
#include <cstdio>
int main() {
    assert(SDL_Init(SDL_INIT_VIDEO) == 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    auto win = SDL_CreateWindow("test", 0, 0, 1280, 720, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    assert(win && SDL_GL_CreateContext(win));
    assets = "assets/";
    Control c;
    Hud h;
    h.init();
    c.resetData(true);
    c.update(0, 0, 16.f / 9);
    auto draw = [&]() {
        h.draw(c, 1280, 720, -10, -10);
        assert(glGetError() == 0);
    };
    draw();
    auto click = [&](int x, int y, int expected) {
        int id = h.at(x, y);
        assert(id == expected);
        c.perform(id, win);
        draw();
    };
    assert(c.pick(455, 283, 1280, 720) == 0);
    click(644, 37, AERIAL);
    assert(c.mode == AERIAL);
    click(750, 37, TOUR);
    assert(c.mode == TOUR);
    click(540, 37, SKY);
    assert(c.mode == SKY);
    click(1147, 40, PAUSE);
    assert(c.paused);
    click(1147, 40, PAUSE);
    assert(!c.paused);
    click(1144, 650, LIST);
    assert(c.list);
    click(950, 195, SELECT);
    assert(c.selected == 0 && !c.list);
    click(309, 519, UNSELECT);
    assert(c.selected == -1);
    click(1229, 40, HELP);
    assert(c.help);
    click(510, 531, QUALITY);
    assert(c.eco);
    click(816, 531, MODE);
    assert(!c.demo);
    click(936, 144, DISMISS);
    assert(!c.help);
    printf("Hit testing passed for 12 control interactions and direct skyline picking.\n");
    SDL_Quit();
}
