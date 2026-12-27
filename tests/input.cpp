#ifdef NDEBUG
#undef NDEBUG
#endif
#include "game/Input.hpp"
#include "game/Menu.hpp"
#include "game/World.hpp"
#include <cassert>
#include <iostream>
using namespace hop;

static void checkTouch() {
    TouchInput pad;
    for (int mask = 0; mask < 64; mask++) {
        Keys keys;
        assert(!pad.read(keys, PadMode::Play, mask));
        assert(keys.dir[0] == bool(mask & 4) && keys.dir[1] == bool(mask & 2));
        assert(keys.dir[2] == bool(mask & 8) && keys.dir[3] == bool(mask & 1));
        assert(keys.fire == bool(mask & 16) && keys.cam == bool(mask & 32));
        assert(!keys.ok && !keys.cancel);
    }
    Keys physical;
    physical.fire = physical.dir[1] = true;
    pad.read(physical, PadMode::Play, 32);
    assert(physical.fire && physical.cam && physical.dir[1]);
    assert(pad.read(physical, PadMode::Play, 64));
    pad.clear();
    assert(!pad.read(physical, PadMode::Play, 64));
    assert(!pad.read(physical, PadMode::Hidden, 0));
}

static void checkMenus() {
    TouchInput pad;
    Menu menu;
    menu.unlocked = 4;
    auto tick = [&](int bits) {
        Keys k;
        pad.read(k, PadMode::Menu, bits);
        auto result = menu.step(k);
        if (result.target != menu.screen)
            menu.enter(result.target);
        return result;
    };
    auto press = [&](int bits) {
        tick(0);
        return tick(bits);
    };
    tick(16);
    tick(16);
    assert(menu.screen == Title);
    press(8);
    tick(8);
    assert(menu.choice == 1);
    press(4);
    assert(menu.choice == 0);
    press(64);
    assert(menu.screen == Title);
    press(16);
    tick(16);
    assert(menu.screen == Select);
    press(8);
    press(16);
    assert(menu.changing);
    press(2);
    tick(2);
    assert(menu.level == 2);
    press(1);
    assert(menu.level == 1);
    press(1);
    assert(menu.level == 4);
    press(32);
    tick(32);
    assert(!menu.changing && menu.screen == Select);
    press(32);
    assert(menu.screen == Title);
    press(16);
    press(16);
    assert(menu.screen == Play);
    pad.clear();
    Keys fresh;
    pad.read(fresh, PadMode::Play, 16);
    assert(!fresh.fire);
    pad.read(fresh, PadMode::Play, 0);
    pad.read(fresh, PadMode::Play, 16);
    assert(fresh.fire);
    menu.enter(Ending);
    press(16);
    tick(16);
    assert(menu.screen == Logo);
    press(16);
    press(8);
    assert(press(16).exit);
}

static void checkHeldTransition() {
    World world;
    world.reset(1, {"---@---"});
    ReleaseGate gate;
    Keys held;
    held.dir[0] = held.fire = held.ok = true;
    gate.capture(held);
    TouchInput pad;
    for (int i = 0; i < 100; i++) {
        Keys k = gate.filter(held);
        assert(k.direction() == -1 && !k.fire && !k.ok);
        pad.read(k, PadMode::Play, i == 10 ? 2 : 0);
        world.tick(k.direction(), k.fire, k.cam);
    }
    assert(world.elapsed == 100 && world.r.energy == 300);
    assert(world.r.cellX == 4);
    held.dir[1] = true;
    assert(gate.filter(held).direction() == 1);
    gate.filter({});
    assert(gate.filter(held).fire);
}
// XGameObject processes the entire elapsed batch before reading one input sample.
static void checkFrameOrder() {
    World w;
    w.reset(1, {"----@----"});
    w.r.energy = 999;
    Keys keys;
    keys.fire = true;
    keys.fireSources = Keys::Z;
    keys.dir[1] = true;
    w.batch(3, keys);
    assert(w.elapsed == 3 && w.r.energy == 0 && w.r.x == 4 && w.r.cellX == 5);
    assert(w.r.shots.size() == 1 && w.r.shots[0].dy == -1);
    assert(w.r.shots[0].y == -.5f);
    w.r.energy = 1000;
    w.batch(1, keys);
    assert(w.r.energy == 1000);
    keys.fireSources |= Keys::LeftShift;
    w.batch(1, keys);
    assert(!w.r.energy);
    // A simultaneous vertical and horizontal command uses both camera axes.
    w.reset(1, {"---@---"});
    Keys camera;
    camera.cam = camera.dir[0] = camera.dir[1] = true;
    camera.dir[2] = camera.dir[3] = true; // Same-axis conflicts favor up and right.
    w.batch(3, camera);
    assert(w.turn == 60 && w.yaw == 0 && w.view == 3 && w.pitch == 46.5f);
    for (int i = 0; i < 59; i++)
        w.batch(1, {});
    assert(w.turn == 1);
    w.batch(1, {});
    assert(w.turn == 0 && w.yaw == 270);
}

int main() {
    checkFrameOrder();
    checkTouch();
    checkMenus();
    checkHeldTransition();
    std::cout << "Menu edges, all 64 masks, pause and held-input regression passed\n";
}
