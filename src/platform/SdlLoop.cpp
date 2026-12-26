#include "platform/SdlLoop.hpp"
#include "platform/android/AndroidBridge.hpp"
#include "game/Session.hpp"
#include "renderer/render.hpp"
#include <algorithm>
namespace hop {
static Keys keyboard(SDL_Gamepad* pad, bool playing) {
    auto k = SDL_GetKeyboardState(nullptr);
    auto btn = [&](SDL_GamepadButton b) { return pad && SDL_GetGamepadButton(pad, b); };
    auto axis = [&](SDL_GamepadAxis a) { return pad ? int(SDL_GetGamepadAxis(pad, a)) : 0; };
    Keys t;
    int x = axis(SDL_GAMEPAD_AXIS_LEFTX), y = axis(SDL_GAMEPAD_AXIS_LEFTY);
    t.dir[0] = k[SDL_SCANCODE_UP] || y < -16000 || btn(SDL_GAMEPAD_BUTTON_DPAD_UP);
    t.dir[1] = k[SDL_SCANCODE_RIGHT] || x > 16000 || btn(SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
    t.dir[2] = k[SDL_SCANCODE_DOWN] || y > 16000 || btn(SDL_GAMEPAD_BUTTON_DPAD_DOWN);
    t.dir[3] = k[SDL_SCANCODE_LEFT] || x < -16000 || btn(SDL_GAMEPAD_BUTTON_DPAD_LEFT);
    bool swapped = false;
#ifdef __ANDROID__
    swapped = playing && mobile::activity.fireB;
#endif
    if (k[SDL_SCANCODE_LSHIFT])
        t.fireSources |= Keys::LeftShift;
    if (k[SDL_SCANCODE_RSHIFT])
        t.fireSources |= Keys::RightShift;
    if (k[SDL_SCANCODE_Z])
        t.fireSources |= Keys::Z;
    if (btn(swapped ? SDL_GAMEPAD_BUTTON_EAST : SDL_GAMEPAD_BUTTON_SOUTH))
        t.fireSources |= Keys::Controller;
    t.fire = t.fireSources != 0;
    t.cam = k[SDL_SCANCODE_LCTRL] || k[SDL_SCANCODE_RCTRL] || k[SDL_SCANCODE_X] ||
            btn(swapped ? SDL_GAMEPAD_BUTTON_SOUTH : SDL_GAMEPAD_BUTTON_EAST);
    t.ok = t.fire || k[SDL_SCANCODE_RETURN] || k[SDL_SCANCODE_KP_ENTER] || k[SDL_SCANCODE_SPACE];
#ifdef __ANDROID__
    t.ok |= k[SDL_SCANCODE_LCTRL] || k[SDL_SCANCODE_RCTRL] || k[SDL_SCANCODE_X];
#else
    t.ok |= t.cam;
#endif
    return t;
}
int run(SDL_Window* win, SDL_GLContext& ctx, Session& app) {
    SDL_Gamepad* pad = nullptr;
    auto connect = [&]() {
        int n = 0;
        auto list = SDL_GetGamepads(&n);
        for (int i = 0; i < n && !pad; ++i)
            pad = SDL_OpenGamepad(list[i]);
        SDL_free(list);
    };
    connect();
    bool full = false;
    Uint64 then = SDL_GetTicks(), acc = 0, lastMusic = then;
#ifdef __ANDROID__
    Uint64 fpsStart = then;
    int frames = 0;
    bool foreground = true;
#endif
    Keys taps;
    while (app.running) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_EVENT_QUIT)
                app.running = false;
            if (ev.type == SDL_EVENT_GAMEPAD_ADDED && !pad)
                connect();
            if (ev.type == SDL_EVENT_GAMEPAD_REMOVED && pad && !SDL_GamepadConnected(pad)) {
                SDL_CloseGamepad(pad);
                pad = nullptr;
                connect();
#ifdef __ANDROID__
                app.pauseGame();
#endif
            }
#ifdef __ANDROID__
            if (ev.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED)
                app.clearTouch();
            if (ev.type == SDL_EVENT_RENDER_DEVICE_RESET) {
                ctx = SDL_GL_GetCurrentContext();
                resetGLResources();
            }
            if (ev.type == SDL_EVENT_WILL_ENTER_BACKGROUND || ev.type == SDL_EVENT_DID_ENTER_BACKGROUND) {
                foreground = false;
                app.pauseGame();
            }
            if (ev.type == SDL_EVENT_DID_ENTER_FOREGROUND) {
                foreground = true;
                app.refreshSettings();
                then = fpsStart = SDL_GetTicks();
                frames = 0;
                acc = 0;
            }
            if (ev.type == SDL_EVENT_WINDOW_FOCUS_LOST)
                app.pauseGame();
            if (ev.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && pad &&
                ev.gbutton.which == SDL_GetGamepadID(pad) && !app.paused) {
                const auto b = ev.gbutton.button;
                if (b == SDL_GAMEPAD_BUTTON_BACK)
                    app.back();
                else if (b == SDL_GAMEPAD_BUTTON_START) {
                    if (app.menu.screen == Play)
                        app.pauseGame();
                    else
                        taps.ok = true;
                } else if (app.menu.screen != Play && b == SDL_GAMEPAD_BUTTON_EAST)
                    app.back();
                else if (app.menu.screen != Play && b == SDL_GAMEPAD_BUTTON_SOUTH)
                    taps.ok = true;
                else if (b == SDL_GAMEPAD_BUTTON_EAST || b == SDL_GAMEPAD_BUTTON_SOUTH) {
                    if ((b == SDL_GAMEPAD_BUTTON_EAST) == mobile::activity.fireB) {
                        taps.fire = true;
                        taps.fireSources |= Keys::Controller;
                    } else
                        taps.cam = true;
                } else if (b == SDL_GAMEPAD_BUTTON_DPAD_UP)
                    taps.dir[0] = true;
                else if (b == SDL_GAMEPAD_BUTTON_DPAD_RIGHT)
                    taps.dir[1] = true;
                else if (b == SDL_GAMEPAD_BUTTON_DPAD_DOWN)
                    taps.dir[2] = true;
                else if (b == SDL_GAMEPAD_BUTTON_DPAD_LEFT)
                    taps.dir[3] = true;
            }
            if (app.paused)
                continue;
#else
            if (ev.type == SDL_EVENT_WINDOW_FOCUS_LOST && app.menu.screen == Play)
                app.paused = true;
#endif
            if (ev.type == SDL_EVENT_KEY_DOWN && !ev.key.repeat) {
                switch (ev.key.scancode) {
                case SDL_SCANCODE_ESCAPE:
                    app.back();
                    break;
#ifdef __ANDROID__
                case SDL_SCANCODE_P:
                    app.pauseGame();
                    break;
#else
                case SDL_SCANCODE_P:
                    if (app.menu.screen == Play)
                        app.paused = !app.paused;
                    break;
                case SDL_SCANCODE_F11:
                    if (SDL_SetWindowFullscreen(win, !full))
                        full = !full;
                    break;
                case SDL_SCANCODE_M:
                    app.audio.toggle();
                    break;
#endif
                case SDL_SCANCODE_RETURN:
                case SDL_SCANCODE_KP_ENTER:
                case SDL_SCANCODE_SPACE:
                    taps.ok = true;
                    break;
                case SDL_SCANCODE_LSHIFT:
                case SDL_SCANCODE_RSHIFT:
                case SDL_SCANCODE_Z:
                    taps.fire = taps.ok = true;
                    taps.fireSources |= ev.key.scancode == SDL_SCANCODE_Z        ? Keys::Z
                                        : ev.key.scancode == SDL_SCANCODE_LSHIFT ? Keys::LeftShift
                                                                                 : Keys::RightShift;
                    break;
                case SDL_SCANCODE_LCTRL:
                case SDL_SCANCODE_RCTRL:
                case SDL_SCANCODE_X:
                    taps.cam = taps.ok = true;
                    break;
                case SDL_SCANCODE_UP:
                    taps.dir[0] = true;
                    break;
                case SDL_SCANCODE_RIGHT:
                    taps.dir[1] = true;
                    break;
                case SDL_SCANCODE_DOWN:
                    taps.dir[2] = true;
                    break;
                case SDL_SCANCODE_LEFT:
                    taps.dir[3] = true;
                    break;
                default:
                    break;
                }
            }
        }
        Uint64 now = SDL_GetTicks();
#ifdef __ANDROID__
        if (!app.running)
            break;
        if (!foreground || !SDL_GL_GetCurrentContext()) {
            then = now;
            taps = {};
            SDL_Delay(20);
            continue;
        }
        int command = mobile::activity.action();
        if (command) {
            app.androidAction(command);
            acc = 0;
            then = now;
            taps = {};
        }
        if (app.paused && !app.dialog) {
            app.dialog = true;
            mobile::activity.showPause();
        }
        if (app.paused) {
            acc = 0;
            then = now;
            taps = {};
        }
        if (app.captureHeld) {
            app.physical.capture(keyboard(pad, app.menu.screen == Play));
            app.captureHeld = false;
            taps = {};
        }
#endif
        if (now - lastMusic > 1000) {
            app.audio.loop();
            lastMusic = now;
        }
        acc += std::min<Uint64>(now - then, 200);
        then = now;
        while (acc >= Rules::tickMs) {
            Keys k = keyboard(pad, app.menu.screen == Play);
            k.merge(taps);
#ifdef __ANDROID__
            k = app.physical.filter(k);
            app.readTouch(k);
            if (app.paused) {
                acc = 0;
                taps = {};
                break;
            }
#endif
            const int steps = app.menu.screen == Play ? static_cast<int>(acc / Rules::tickMs) : 1;
            app.step(k, steps);
            taps = {};
            acc -= steps * Rules::tickMs;
#ifdef __ANDROID__
            if (app.captureHeld) {
                app.physical.capture(keyboard(pad, app.menu.screen == Play));
                app.captureHeld = false;
            }
#endif
        }
        if (SDL_GetWindowFlags(win) & SDL_WINDOW_MINIMIZED) {
            SDL_Delay(30);
            continue;
        }
        app.draw();
        SDL_GL_SwapWindow(win);
        SDL_Delay(1);
#ifdef __ANDROID__
        ++frames;
        if (now - fpsStart >= 750) {
            mobile::activity.showFps(int(frames * 1000 / (now - fpsStart)));
            frames = 0;
            fpsStart = now;
        }
        if (app.paused)
            SDL_Delay(35);
#endif
    }
    if (pad)
        SDL_CloseGamepad(pad);
    return 0;
}

} // namespace hop
