#include "WorldRender.hpp"
#include "World.hpp"
#include "../renderer/render.hpp"
#include "../renderer/assets_ui.hpp"
#include <cmath>
namespace hop {
void drawWorld(const World& world, bool paused, bool touchEnabled) {
    const auto& r = world.r;
    const auto level = world.level;
    const auto pitch = world.pitch;
    const auto yaw = world.yaw;
    const auto elapsed = world.elapsed;
    auto sq = [](float x) { return x * x; };

    scene(r.x * 40, r.y * 40, pitch, yaw, world.dist, world.targetY);
    terrain(r.map, level, false);
    // The old distance limit assumes a 4:3 frustum. Let GL clip extended views.
    auto visible = [&](float x, float z) {
        return display.padX > 0 || display.padY > 0 || sq(x - r.x * 40) + sq(z - r.y * 40) < sq(610);
    };
    for (auto& p : world.props)
        if (p.id && visible(p.x, p.z)) {
            shadow(p.x, p.z, p.type == 'P' ? (level <= 15 ? 60.f : level <= 30 ? 90.f : 55.f) : 55.f);
            model(p.id, p.x, p.base, p.z, p.size, p.angle);
        }
    float angle = std::fmod(-elapsed * .7f, 360.f);
    for (int j = 0; j < int(r.map.size()); ++j)
        for (int i = 0; i < int(r.map[j].size()); ++i)
            if (r.map[j][i] == '$' && visible(i * 40.f, j * 40.f)) {
                shadow(i * 40.f, j * 40.f, 20);
                model(171, i * 40.f, r.crystalCentre * 40, j * 40.f, 30, angle, 0, false);
            }
    for (auto& e : world.enemies.list)
        if (e.hp > 0 && visible(e.x * 40, e.y * 40)) {
            float a = e.type == 'd'                                       ? e.yaw * 180 / pi
                      : (e.type == 'c' || e.type == 'q' || e.type == 'r') ? 0
                                                                          : -90.f * e.face;
            if (e.type != 'x' && e.type != 'y')
                shadow(e.x * 40, e.y * 40, e.type == 'd' ? 50.f : 40.f);
            model(e.mesh, e.x * 40, e.centre() * 40, e.y * 40, e.scale, a, e.roll * 180 / pi, false);
        }
    if (r.state != hop::Rules::Hidden) {
        const int frames[] = {148, 149, 150, 199};
        float h = (r.height + r.playerCentre) * 40;
        shadow(r.x * 40, r.y * 40, 40);
        float face = -r.face * 90.f - (r.cleared ? r.elapsed * 4.f : 0);
        model(frames[r.frame], r.x * 40, h, r.y * 40, 45, face, r.dead ? r.elapsed * 8.f : 0, false);
        if (!r.dead)
            for (int i = 0; i < r.carried; i++)
                model(171, r.x * 40, h + 20 + 12 * i, r.y * 40, 30, angle, 0, false);
    }
    for (auto& c : r.rising)
        model(171, c.x * 40, c.height * 40, c.y * 40, 30, -4.f * c.age, 0, false);
    for (auto& s : r.shots)
        billboard(160, s.x * 40, s.height * 40, s.y * 40, 24, pitch, yaw, 1, elapsed % 9);
    for (auto& s : world.shots)
        billboard(s.kind == '!'   ? 220
                  : s.kind == 'd' ? 182
                                  : 169,
                  s.x, s.y, s.z, 18, pitch, yaw, s.kind == '!' ? 1 - .9f * s.age / 80 : 1);
    for (auto& p : world.particles)
        billboard(p.img, p.x, p.y, p.z, p.size, pitch, yaw, float(p.life) / p.duration,
                  p.img == 160 ? elapsed % 9 : -1);
    flat();
    ui::hud(level, r.energy, r.carried, r.total, r.banked, paused, r.cleared, r.dead, touchEnabled);
    if (paused)
        fade(.42f);
}
} // namespace hop
