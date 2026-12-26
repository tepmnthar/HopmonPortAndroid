#include "game/Session.hpp"
#include "platform/SdlLoop.hpp"
#include "renderer/render.hpp"
#include "assets/content.hpp"
#ifdef __ANDROID__
#include "platform/android/AndroidBridge.hpp"
#include <SDL3/SDL_main.h>
#else
#include "platform/windows/import_dialog.hpp"
#endif
#include <algorithm>
#include <iostream>
#include <filesystem>

namespace fs = std::filesystem;
using namespace std;
#ifdef HOPMON_VERIFY
namespace hop {
void verify(Session&, const fs::path&);
}
#endif
#ifdef _WIN32
int wmain(int argc, wchar_t** argv) {
#else
int main(int argc, char** argv) {
#endif
    vector<string> args;
    for (int i = 1; i < argc; ++i)
        args.push_back(fs::path(argv[i]).u8string());
    const bool testing = find(args.begin(), args.end(), "--check") != args.end();
    fs::path replayPath = "tests/fixtures/level01.txt";
    bool only = find(args.begin(), args.end(), "--import-only") != args.end();
    SDL_Window* win = nullptr;
    SDL_GLContext ctx = nullptr;
    int result = 1;
    try {
        string source;
        int width = 0, height = 0;
        bool choose = false, explicitMode = false;
        for (size_t i = 0; i < args.size(); ++i) {
            if (args[i] == "--check" || args[i] == "--import-only")
                continue;
            if (args[i] == "--choose") {
                choose = true;
                continue;
            }
            if (args[i] == "--display" && i + 1 < args.size()) {
                display.setMode(args[++i]);
                explicitMode = true;
                continue;
            }
            if (args[i] == "--size" && i + 1 < args.size()) {
                Display::parseSize(args[++i], width, height);
                continue;
            }
            if (args[i] == "--replay" && i + 1 < args.size()) {
                replayPath = fs::u8path(args[++i]);
                continue;
            }
            if ((args[i] == "--data" || args[i] == "-d") && i + 1 < args.size()) {
                source = args[++i];
                continue;
            }
            if (source.empty() && !args[i].empty() && args[i][0] != '-') {
                source = args[i];
                continue;
            }
            throw runtime_error("Usage: Hopmon-SDL3 [--display auto|original|1:1|4:3|16:9] [--size "
                                "WIDTHxHEIGHT] [--data original.zip] [--choose] [--import-only]");
        }
#ifndef HOPMON_VERIFY
        if (testing)
            throw runtime_error("Use the developer HopmonCheck executable for --check.");
#endif
        if (testing)
            SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy");
        if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD))
            throw runtime_error(SDL_GetError());
#ifdef __ANDROID__
        mobile::activity.init();
        try {
            content::open(content::platformRoot(), {});
        } catch (const exception& e) {
            mobile::activity.dataError(e.what());
            mobile::activity.close();
            SDL_Quit();
            return 1;
        }
#endif
#ifdef HOPMON_GLES
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
        SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
        SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
        SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
        SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);
#endif
#ifndef __ANDROID__
        if (!content::prepare(source, choose, testing || only, args.empty() || choose, explicitMode, width,
                              height)) {
            SDL_Quit();
            return 0;
        }
        if (only) {
            cout << "Verified 136 resources in " << content::dataRoot.u8string() << endl;
            SDL_Quit();
            return 0;
        }
#ifndef HOPMON_GLES
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#endif
#endif
        SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
        SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
        if (!width) {
            height = testing ? 480 : 720;
            width = testing                                                            ? 640
                    : display.mode == Display::Square                                  ? 720
                    : (display.mode == Display::Wide || display.mode == Display::Auto) ? 1280
                                                                                       : 960;
        }
#ifdef __ANDROID__
        win = SDL_CreateWindow("Hopmon", width, height, SDL_WINDOW_OPENGL | SDL_WINDOW_FULLSCREEN);
#else
        win = SDL_CreateWindow("Hopmon 2.0", width, height,
                               SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | (testing ? SDL_WINDOW_HIDDEN : 0));
#endif
        if (!win)
            throw runtime_error(SDL_GetError());
        ctx = SDL_GL_CreateContext(win);
        if (!ctx)
            throw runtime_error(SDL_GetError());
        SDL_GL_SetSwapInterval(testing ? 0 : 1);
        hop::Session app;
        app.setup(testing);
#ifdef HOPMON_VERIFY
        if (testing) {
            hop::verify(app, replayPath);
            result = 0;
        } else
#endif
            result = hop::run(win, ctx, app);
    } catch (const exception& e) {
        cerr << e.what() << endl;
        if (!testing && !only)
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Hopmon", e.what(), win);
    }
#ifdef __ANDROID__
    mobile::activity.close();
#endif
    if (ctx) {
        releaseGLResources();
        SDL_GL_DestroyContext(ctx);
    }
    if (win)
        SDL_DestroyWindow(win);
    SDL_Quit();
    return result;
}
