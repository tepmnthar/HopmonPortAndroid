#pragma once
#include "viewport.hpp"

namespace ui {
// Offsets stay fractional for odd viewport sizes. The game uses a translated
// canvas so that number glyphs and energy bars still sit on a common grid.
template <class Painter>
void drawHud(Painter& out, const Viewport& view, int level, int energy, int remaining, bool touchEnabled) {
    out.begin(-view.padX, -view.padY);
    out.cell(185, 12, 4, 102, 33);
    out.number(122, 5, level);
    out.cell(188, 188, 4, 174, 33);
    out.number(370, 5, remaining);
    out.end();

    // Leave the lower corners clear when touch controls are visible.
    const int x = touchEnabled ? 12 : 354, y = touchEnabled ? 41 : 449;
    if (touchEnabled)
        out.begin(-view.padX, -view.padY);
    else
        out.begin(view.padX, view.padY);
    const int bars = energy / 100;
    out.cell(189, x, y, 130, 28, bars >= 10);
    for (int i = 0; i < 10; ++i)
        out.cell(192, x + 137 + 14 * i, y + 3, 39, 22, i < bars);
    out.end();
}
} // namespace ui
