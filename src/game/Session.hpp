#pragma once
#include "platform/Audio.hpp"
#include "game/Menu.hpp"
#include "game/World.hpp"
#include "platform/SaveGame.hpp"
namespace hop {
struct Session {
    Menu menu;
    World world;
    Audio audio;
    SaveGame save;
    bool running = true, paused = false;
    bool testMode = false;
    ReleaseGate physical;
    TouchInput touch;
    bool captureHeld = false, dialog = false;
    void setup(bool testing);
    void enter(Screen screen, bool restart = false);
    void back();
    void step(const Keys& keys, int steps = 1);
    void draw();
    void clearTouch();
    void readTouch(Keys& keys);
    void refreshSettings();
    void pauseGame();
    void androidAction(int action);

  private:
    void store();
    void apply(MenuResult result);
};
} // namespace hop
