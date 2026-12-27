#include "../src/renderer/hud.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace {
void check(bool ok, const char* reason) {
    if (!ok)
        throw std::runtime_error(reason);
}

struct Glyph {
    int id;
    float x, y;
    int value;
};

// Capture logical draw commands before either GL backend transforms vertices.
struct Recorder {
    float dx{}, dy{};
    bool active = false;
    std::vector<Glyph> glyphs;
    void begin(float x, float y) {
        check(!active, "Nested HUD transform");
        dx = x;
        dy = y;
        active = true;
    }
    void end() {
        check(active, "Unbalanced HUD transform");
        active = false;
    }
    void cell(int id, int x, int y, int, int, int index = 0) {
        check(active, "Missing HUD transform");
        glyphs.push_back({id, x + dx, y + dy, index});
    }
    void number(int x, int y, int value) { cell(186, x, y, 63, 30, value); }
};

void checkHud(const Viewport& view, bool touch, int energy) {
    Recorder recorder;
    ui::drawHud(recorder, view, 28, energy, 7, touch);
    check(!recorder.active && recorder.glyphs.size() == 15, "HUD size or transform mismatch");
    auto expect = [&](int n, int id, float x, float y, int value) {
        auto g = recorder.glyphs.at(n);
        check(g.id == id && g.value == value, "Wrong HUD cell or animation frame");
        check(std::abs(g.x - x) < .001f && std::abs(g.y - y) < .001f, "Wrong HUD anchor");
    };
    expect(0, 185, 12 - view.padX, 4 - view.padY, 0);
    expect(1, 186, 122 - view.padX, 5 - view.padY, 28);
    expect(2, 188, 188 - view.padX, 4 - view.padY, 0);
    expect(3, 186, 370 - view.padX, 5 - view.padY, 7);
    float x = touch ? 12 - view.padX : 354 + view.padX;
    float y = touch ? 41 - view.padY : 449 + view.padY;
    expect(4, 189, x, y, energy >= 1000);
    for (int i = 0; i < 10; i++)
        expect(i + 5, 192, x + 137 + 14 * i, y + 3, energy >= 100 * (i + 1));
}

void checkRect(const char* mode, int width, int height, int x, int y, int w, int h, float px, float py) {
    Viewport view;
    view.setMode(mode);
    view.layout(width, height);
    check(view.width == width && view.height == height && view.x == x && view.y == y && view.w == w &&
              view.h == h,
          "Physical viewport mismatch");
    check(std::abs(view.padX - px) < .001f && std::abs(view.padY - py) < .001f, "Logical canvas mismatch");
}
} // namespace

int main() {
    checkRect("auto", 960, 480, 0, 0, 960, 480, 160, 0);
    checkRect("auto", 540, 960, 0, 0, 540, 960, 0, 320.f * 960 / 540 - 240);
    checkRect("original", 1440, 960, 80, 0, 1280, 960, 0, 0);
    checkRect("original", 400, 300, 0, 0, 400, 300, 0, 0);
    checkRect("4:3", 1559, 720, 299, 0, 960, 720, 0, 0);
    checkRect("16:9", 720, 720, 0, 157, 720, 405, 320.f / 3, 0);
    checkRect("1:1", 960, 540, 210, 0, 540, 540, 0, 80);
    Viewport view;
    int count = 0;
    for (const char* mode : {"auto", "original", "1:1", "4:3", "16:9"}) {
        view.setMode(mode);
        for (int width : {720, 960, 1280, 1559, 1920}) {
            view.layout(width, 720);
            for (bool touch : {false, true})
                for (int energy : {0, 99, 100, 599, 999, 1000}) {
                    checkHud(view, touch, energy);
                    ++count;
                }
        }
    }
    std::cout << "Viewport checks and " << count << " HUD cases passed\n";
}
