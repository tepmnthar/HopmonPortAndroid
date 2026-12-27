#include "game/Session.hpp"
#include "assets/content.hpp"
#include "renderer/render.hpp"
#include <fstream>
#include <cstring>
namespace hop {
using namespace std;
namespace fs = std::filesystem;
static void capture(Session& app, string name) {
    app.draw();
    if (glGetError() != GL_NO_ERROR)
        throw runtime_error("OpenGL error rendering " + name);
    int w = display.width, h = display.height;
    vector<Uint8> bytes(size_t(w) * h * 4);
    glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, bytes.data());
    SDL_Surface* s = SDL_CreateSurface(w, h, SDL_PIXELFORMAT_RGBA32);
    if (!s)
        throw runtime_error(SDL_GetError());
    for (int y = 0; y < h; y++)
        memcpy((Uint8*)s->pixels + s->pitch * y, bytes.data() + size_t(h - 1 - y) * w * 4, w * 4);
    bool saved = SDL_SaveBMP(s, ("verification/" + name + ".bmp").c_str());
    SDL_DestroySurface(s);
    if (!saved)
        throw runtime_error(SDL_GetError());
}
void verify(Session& a, const fs::path& replayPath) {
    fs::create_directories("verification");
    ofstream log("verification/results.txt");
    log << "OpenGL " << glGetString(GL_VERSION) << " / WAV streams " << a.audio.sampleCount() << '\n';
    auto enter = [&]() {
        Keys k;
        k.ok = true;
        a.step(k);
        a.step({});
    };
    capture(a, "logo");
    enter();
    a.menu.frame = 264;
    capture(a, "title");
    log << "output=" << display.width << "x" << display.height << " viewport=" << display.w << "x"
        << display.h << " origin=" << display.x << "," << display.y << endl;
    a.menu.frame = 55;
    capture(a, "curtain");
    a.menu.frame = 264;
    enter();
    a.menu.frame = 254;
    capture(a, "select");
    a.menu.level = 28;
    a.menu.changing = true;
    capture(a, "preview28");
    a.menu.level = 1;
    a.menu.changing = false;
    a.world.r.random.seed(1);
    enter();
    if (a.menu.screen != Play)
        throw runtime_error("Menu activation failed");
    a.world.r.random.seed(1);
    a.world.reset(1, content::game.levels[1]);
    a.menu.frame = 120;
    capture(a, "start");
    // Exercise a partially charged weapon and multi-digit HUD counters.
    const auto initial = a.world;
    a.world.level = 30;
    a.world.r.energy = 900;
    a.world.r.carried = 2;
    a.world.r.total = 12;
    a.world.r.banked = 3;
    capture(a, "hud");
    a.world = initial;
    a.paused = true;
    capture(a, "paused");
    a.paused = false;
    ifstream script(replayPath);
    if (!script)
        throw runtime_error("Missing --replay input file");
    int count = 0, ticks = 0, shots = 0;
    string op;
    while (script >> count >> op) {
        Keys k;
        for (char c : op) {
            size_t d = string("URDL").find(c);
            if (d < 4)
                k.dir[d] = true;
            if (c == 'F')
                k.fire = true;
        }
        for (int j = 0; j < count; j++) {
            a.step(k);
            ++ticks;
            for (int id : a.world.r.sounds)
                if (id == 238)
                    ++shots;
            if (ticks % 100 == 0)
                a.draw();
            if (ticks == 632 || ticks == 1160 || ticks == 3000 || ticks == 6000)
                capture(a, "step" + to_string(ticks));
        }
    }
    auto& r = a.world.r;
    log << "level=1 ticks=" << ticks << " shots=" << shots << " banked=" << r.banked << "/" << r.total
        << " dead=" << r.dead << " cleared=" << r.cleared << endl;
    if (!r.cleared || r.banked != 4 || r.dead || shots != 8 || ticks != 6505)
        throw runtime_error("Level 1 replay mismatch");
    capture(a, "clear");
    for (int n = 0; n < 1200 && a.menu.level == 1; n++) {
        a.step({});
        if (n == 445)
            capture(a, "ascending");
    }
    if (a.menu.level != 2 || a.menu.screen != Play || a.menu.unlocked != 2)
        throw runtime_error("Advance failed");
    int crystals = 0, actors = 0;
    for (int n = 1; n <= 45; n++) {
        a.menu.level = n;
        a.enter(Play);
        a.menu.frame = 125;
        actors += int(a.world.enemies.list.size());
        crystals += r.total;
        for (int t = 0; t < 500; t++)
            a.step({});
        if (a.menu.screen != Play)
            throw runtime_error("Unexpected screen");
        if (n == 30 || n == 31 || n == 45 || n == 16)
            capture(a, "level" + to_string(n));
        else
            a.draw();
        if (glGetError() != GL_NO_ERROR)
            throw runtime_error("OpenGL check failed");
    }
    log << "45 stages rendered, crystals=" << crystals << ", actors=" << actors << endl;
    a.menu.level = 1;
    a.enter(Play);
    Keys cam;
    cam.cam = cam.dir[1] = true;
    // Start rotation at the end of a frame, then allow 60 camera ticks.
    a.world.applyControls(cam, 0);
    for (int i = 0; i < 60; i++)
        a.step({});
    if (a.world.view != 3 || a.world.turn)
        throw runtime_error("Camera test failed");
    a.menu.frame = 120;
    capture(a, "turned");
    a.back();
    for (int n = 0; n < 700 && a.menu.screen == Play; n++)
        a.step({});
    if (a.menu.screen != Select)
        throw runtime_error("Death transition failed");
    a.enter(Ending);
    a.menu.frame = 340;
    capture(a, "ending");
    log << "menu / camera / death / next level / ending screen OK" << endl;
    // Exercise the same context and resources through a shape change and back.
    auto window = SDL_GL_GetCurrentWindow();
    int width, height;
    if (!SDL_GetWindowSize(window, &width, &height))
        throw runtime_error(SDL_GetError());
    auto resize = [&](int w, int h) {
        if (!SDL_SetWindowSize(window, w, h) || !SDL_SyncWindow(window))
            throw runtime_error(SDL_GetError());
        SDL_PumpEvents();
#ifdef HOPMON_GLES
        // ANGLE applies a hidden window resize at presentation. Update the
        // swap chain before reading pixels outside the previous frame size.
        if (!SDL_GL_SwapWindow(window))
            throw runtime_error(SDL_GetError());
#endif
    };
    a.menu.screen = Title;
    a.menu.frame = 264;
    resize(560, 560);
    capture(a, "resized");
    resize(width, height);
    capture(a, "restored");
    log << "resize and restore OK" << endl;
}
} // namespace hop
