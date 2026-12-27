#pragma once
#include <SDL3/SDL.h>
namespace hop {
struct Session;
int run(SDL_Window* win, SDL_GLContext& context, Session& app);
} // namespace hop
