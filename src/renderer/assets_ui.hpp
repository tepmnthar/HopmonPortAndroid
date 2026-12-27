#pragma once

namespace ui {
void background(int frame);
void logo(int frame);
void curtain(int frame, bool opening);
void title(int frame, int selection);
void ending(int frame);
void select(int level, int unlocked, int selection = 0, bool changing = false, int frame = 0);
void hud(int level, int energy, int carried, int total, int banked, bool paused, bool clear, bool dead,
         bool touchEnabled = false);
} // namespace ui
