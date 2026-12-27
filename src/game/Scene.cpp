#include "game/Session.hpp"
#include "game/WorldRender.hpp"
#include "assets/content.hpp"
#include "renderer/assets_ui.hpp"
#include "renderer/render.hpp"
#include "platform/android/AndroidBridge.hpp"
namespace hop {
void Session::draw() {

    const auto& maps = content::game.levels;
    int w, h;
    if (!SDL_GetWindowSizeInPixels(SDL_GL_GetCurrentWindow(), &w, &h))
        throw std::runtime_error(SDL_GetError());
    if (w <= 0 || h <= 0)
        return;
    display.begin(w, h);
    glClearColor(45 / 255.f, 29 / 255.f, 98 / 255.f, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    flat();
    if (menu.screen == Logo)
        ui::logo(menu.frame);
    if (menu.screen == Title) {
        ui::background(menu.frame);
        scene(0, 0, 0, 0, 500);
        model(148, 0, 0, 0, 170, .6f * menu.frame, 0, false);
        flat();
        ui::title(menu.frame, menu.choice);
    }
    if (menu.screen == Select) {
        ui::background(menu.frame);
        auto& m = maps[menu.level];
        float x = (m.front().size() - 1) * 20.f, z = (m.size() - 1) * 20.f;
        scene(0, 0, 30, menu.frame * .3f, 500, 0, -.06f);
        float scale = previewScale(m, x, z);
        positionPreview(scale, x, z);
        terrain(m, menu.level, true);
        flat();
        ui::select(menu.level, menu.unlocked, menu.choice, menu.changing, menu.frame);
    }
    if (menu.screen == Play) {
#ifdef __ANDROID__
        drawWorld(world, paused, mobile::activity.touchEnabled);
#else
        drawWorld(world, paused);
#endif
    }
    if (menu.screen == Ending)
        ui::ending(menu.frame);
    if (menu.frame < 120 && menu.screen != Logo)
        ui::curtain(menu.frame, true);
    if (menu.screen == Play && world.finished > 300)
        ui::curtain(world.finished - 300, false);
    display.end();
}
} // namespace hop
