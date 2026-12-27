#pragma once
#include "Input.hpp"
namespace hop {
enum Screen { Logo, Title, Select, Play, Ending };
struct MenuResult {
    Screen target;
    int sound = 0;
    bool exit = false;
    bool moved = false;
};

struct Menu {
    Screen screen = Logo;
    int frame = 0, choice = 0, level = 1, unlocked = 1;
    bool changing = false;
    Keys last{};
    void enter(Screen target);
    MenuResult back();
    MenuResult step(const Keys& keys);
};
} // namespace hop
