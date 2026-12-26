#include "game/Session.hpp"
#include "assets/content.hpp"
#include "platform/android/AndroidBridge.hpp"
#include "renderer/display.hpp"
#include <SDL3/SDL.h>
#include <ctime>

namespace hop {
void Session::setup(bool testing) {
    testMode = testing;
    audio.init(false);
#ifdef __ANDROID__
    refreshSettings();
#endif
    world.setModelBounds(content::game.meshes);
    world.r.random.seed(static_cast<unsigned>(std::time(nullptr)));
    if (testing)
        return;
    char* path = SDL_GetPrefPath("LocalPorts", "Hopmon-SDL3");
    if (path) {
        save = SaveGame(std::filesystem::u8path(path));
        SDL_free(path);
    }
    if (!save.load(menu.unlocked, menu.level))
        SDL_Log("Cannot load progress: %s", save.error().c_str());
}
void Session::store() {
    if (!testMode && !save.store(menu.unlocked, menu.level))
        SDL_Log("Cannot save progress: %s", save.error().c_str());
}
void Session::enter(Screen target, bool restart) {
    const bool keep = !restart && menu.screen == Play && target == Play;
#ifdef __ANDROID__
    if (target == Play || menu.screen == Play) {
        clearTouch();
        captureHeld = true;
    }
#endif
    menu.enter(target);
    paused = false;
    if (target == Play) {
        world.reset(menu.level, content::game.levels.at(menu.level), keep);
        if (!testMode)
            audio.track(1 + (menu.level - 1) / 15);
        store();
    } else if (!testMode)
        audio.track(target == Logo ? -1 : 0);
}
void Session::apply(MenuResult result) {
    if (result.moved)
        audio.play(236);
    if (result.sound)
        audio.play(result.sound);
    if (result.exit)
        running = false;
    else if (result.target != menu.screen)
        enter(result.target);
}
void Session::back() {
    if (menu.screen != Play) {
        apply(menu.back());
        return;
    }
#ifdef __ANDROID__
    pauseGame();
#else
    world.r.die();
    paused = false;
#endif
}
void Session::step(const Keys& keys, int steps) {
    if (paused) {
        menu.last = keys;
        return;
    }
    if (menu.screen != Play) {
        apply(menu.step(keys));
        return;
    }
    menu.frame += steps;
    menu.last = keys;
    world.batch(steps, keys);
    for (int id : world.sounds)
        audio.play(id);
    if (world.finished < 420)
        return;
    if (world.r.dead)
        enter(Select);
    else if (menu.level == 45) {
        menu.unlocked = 45;
        store();
        enter(Ending);
    } else {
        ++menu.level;
        menu.unlocked = std::max(menu.level, menu.unlocked);
        enter(Play);
    }
}
} // namespace hop
