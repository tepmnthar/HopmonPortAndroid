#include "game/Session.hpp"
#include "platform/android/AndroidBridge.hpp"
#include "renderer/display.hpp"

namespace hop {
void Session::clearTouch() {
    touch.clear();
    mobile::activity.touchState(0);
}
void Session::readTouch(Keys& keys) {
    bool playing = menu.screen == Play;
    if (!mobile::activity.touchEnabled || paused || (playing && (world.r.dead || world.r.cleared))) {
        clearTouch();
        return;
    }
    auto mode = playing ? PadMode::Play : PadMode::Menu;
    if (touch.read(keys, mode, mobile::activity.touchState(static_cast<int>(mode))))
        pauseGame();
}
void Session::refreshSettings() {
    clearTouch();
    display.setMode(mobile::activity.displayMode());
    mobile::activity.refreshControls();
    audio.muted = !mobile::activity.effects();
    captureHeld = true;
}
void Session::pauseGame() {
    clearTouch();
    if (menu.screen == Play && !paused) {
        paused = true;
        captureHeld = true;
        menu.last = {};
        audio.pause();
    }
}
void Session::androidAction(int action) {
    // Values are the protocol exported by GameActivity.pollAction().
    enum { Resume = 1, Restart = 2, StageSelect = 3, Refresh = 4, Back = 5 };
    if (action == Refresh) {
        refreshSettings();
        return;
    }
    if (action == Back) {
        if (!paused)
            back();
        return;
    }
    if (action < Resume || action > StageSelect || !dialog)
        return;
    dialog = false;
    paused = false;
    captureHeld = true;
    menu.last = {};
    audio.resume();
    if (action == Restart)
        enter(Play, true);
    else if (action == StageSelect)
        enter(Select);
}
} // namespace hop
