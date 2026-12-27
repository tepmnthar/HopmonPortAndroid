#include "assets_ui.hpp"
#include "hud.hpp"
#include "render.hpp"

// IDs and offsets follow XTitleObject, XSelectLevelObject and XStatusDisplay.
// All UI glyphs come from the supplied executable's bitmap resources.
namespace ui {
// XTitleBackground uses a ceiling and floor with opposite V-coordinate
// scroll, each 720 x 400 world units. The camera looks down the gap.
void background(int frame) {
    scene(0, 0, 0, 0, 500);
    gfx::color(1, 1, 1, 1);
    ::bind(193, false);
    const float phase = float(frame % 50) * .02f;
    const float extraX = 360 * display.padX / 320;
    const float edge = 360 + extraX;
    const float extraZ = 300 * display.padY / (240 + display.padY);
    gfx::beginQuads();
    for (int side : {-1, 1}) {
        const float y = side * 120.f;
        const float v0 = side * phase;
        const float z0 = side * 200.f;
        const float u = extraX / 40;
        const float z1 = z0 + (side > 0 ? extraZ : 0), z2 = -z0 + (side < 0 ? extraZ : 0);
        const float v1 = v0 - (side > 0 ? extraZ / 40 : 0), v2 = v0 + 10 + (side < 0 ? extraZ / 40 : 0);
        gfx::uv(-u, v1);
        gfx::vertex(-edge, y, z1);
        gfx::uv(18 + u, v1);
        gfx::vertex(edge, y, z1);
        gfx::uv(18 + u, v2);
        gfx::vertex(edge, y, z2);
        gfx::uv(-u, v2);
        gfx::vertex(-edge, y, z2);
    }
    gfx::endQuads();
    flat();
}

static void cell(int id, int x, int y, int w, int h, int index = 0) {
    sprite(id, float(x), float(y), float(w), float(h), 0, index * h, w, h, true);
}

static void number(int x, int y, int value) {
    // JNumber::GetDigitWidth uses a third of the width of the stored sprite.
    if (value < 0)
        value = 0;
    cell(186, x, y, 63, 30, value / 10 % 10);
    cell(186, x + 21, y, 63, 30, value % 10);
}

void logo(int /*frame*/) {
    sprite(332, -display.padX, -display.padY, 640 + 2 * display.padX, 480 + 2 * display.padY, 0, 0, 64, 64,
           false);
    cell(316, 110, 140, 420, 200);
}

// XProcessObject::ProcessFadeIn / ProcessFadeOut, caller supplies elapsed ticks.
void curtain(int frame, bool opening) {
    const int time = opening ? frame - 20 : 100 - frame;
    if (time >= 100)
        return;
    const int shift = time > 0 ? (320 * time) / 100 : 0;
    // Widen both doors uniformly. In taller windows extend only the unlettered stone.
    const float scale = 1 + display.padX / 320;
    auto strip = [&](float y, int sy, int h) {
        float w = (320 - shift) * scale;
        sprite(195, -display.padX, y, w, h * scale, shift, sy, 320 - shift, h, false);
        sprite(194, 320 + shift * scale, y, w, h * scale, 0, sy, 320 - shift, h, false);
    };
    strip(240 - 240 * scale, 0, 480);
    for (int k = 0; k < display.padY; k += 160) {
        strip(float(-160 - k), 0, 160);
        strip(float(480 + k), 320, 160);
    }
}

// Original menu rows in logical pixels.
struct MenuRow {
    int image, width, cy;
};
constexpr MenuRow titleRows[] = {{205, 83, 390}, {201, 57, 430}};
constexpr MenuRow selectRows[] = {{205, 83, 350}, {204, 166, 390}, {200, 73, 430}};
constexpr int leftArrowX = 221, rightArrowX = 402, arrowY = 42;
static int titleSpace() {
    return int(display.padY * .65f);
}

static void button(MenuRow row, int offset, bool active, int frame, bool arrows) {
    const int width = row.width;
    const int x = 320 - width / 2;
    const int y = row.cy + offset - 16;
    cell(row.image, x, y, width, 32, active ? 1 : 0);
    if (active && arrows) {
        const int phase = (frame % 50) >= 25;
        cell(208, x - 21, y + 2, 34, 28, phase);
        cell(209, x + width + 4, y + 2, 34, 28, phase);
    }
}

// Draw after the spinning Pac_1 mesh. Selection indices are zero-based.
void title(int frame, int selection) {
    const int space = titleSpace();
    cell(219, 43, 30 - space, 555, 100);
    cell(248, 164, 138 - space, 312, 24);
    for (int i = 0; i < 2; ++i)
        button(titleRows[i], space, selection == i, frame, true);
}

// XEndingObject uses one complete 8000-tick cycle to present ten meshes.
// The caller starts this timer when the entry curtain finishes opening.
void ending(int frame) {
    static constexpr int models[] = {148, 157, 164, 175, 212, 173, 172, 166, 179, 177};
    static constexpr float scales[] = {1, 1, 1.5f, 1.78f, 1.1f, 1.6f, 1.4f, 1.4f, .65f, .7f};
    const int t = std::max(frame, 0);
    const int which = (t / 800) % 10;
    const int phase = t % 800;
    const float ramp = std::min(100, std::min(phase, 800 - phase)) * .01f;
    const float size = std::max(1.f, 180.f * scales[which] * ramp);
    const float yaw = .8f * (phase + (t / 8000) * 800);
    background(t);
    scene(0, 0, 0, 0, 500);
    model(models[which], 0, 0, 0, size, yaw, 0, false);
    flat();
    const int space = int(display.padY * .65f);
    cell(324, 43, 39 - space, 555, 82);
    cell(325, 257, 199 + space / 2, 126, 203);
    cell(248, 164, 418 + space, 312, 24);
}

// Draw after the preview map. Both level and unlocked are one-based.
void select(int level, int unlocked, int selection, bool changing, int frame) {
    gfx::push();
    gfx::translate(0, -display.padY, 0);
    cell(185, 244, 40, 102, 33);
    number(354, 42, level);
    for (int n = 1; n <= 45; ++n) {
        const int image = n == level ? 2 : (n <= unlocked ? 1 : 0);
        cell(320, 100 + (n - 1) * 10, 90, 40, 24, image);
    }
    if (changing) {
        const int phase = (frame % 50) >= 25;
        cell(207, leftArrowX, arrowY, 34, 28, phase);
        cell(206, rightArrowX, arrowY, 34, 28, phase);
    }
    gfx::pop();
    gfx::push();
    gfx::translate(0, display.padY, 0);
    for (int i = 0; i < 3; ++i)
        button(selectRows[i], 0, selection == i, frame, !changing);
    gfx::pop();
}

namespace {
struct HudPainter {
    void begin(float dx, float dy) {
        gfx::push();
        gfx::translate(dx, dy, 0);
    }
    void cell(int id, int x, int y, int w, int h, int index = 0) { ui::cell(id, x, y, w, h, index); }
    void number(int x, int y, int value) { ui::number(x, y, value); }
    void end() { gfx::pop(); }
};
} // namespace

// Count a crystal until it vanishes on the warp zone.
void hud(int level, int energy, int /*carried*/, int total, int banked, bool /*paused*/, bool /*clear*/,
         bool /*dead*/, bool touchEnabled) {
    HudPainter painter;
    drawHud(painter, display, level, energy, total - banked, touchEnabled);
}
} // namespace ui
