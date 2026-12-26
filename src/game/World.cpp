#include "World.hpp"
#include <cmath>

namespace hop {
namespace {
constexpr float pi = 3.141592654f;
constexpr int stepX[] = {0, 1, 0, -1}, stepZ[] = {-1, 0, 1, 0};
} // namespace

void World::reset(int id, const std::vector<std::string>& grid, bool keep) {
    level = id;
    previousFireSources = 0;
    elapsed = turn = spin = view = finished = 0;
    pitch = 45;
    yaw = 0;
    dist = 420;
    targetY = 0;
    sounds.clear();
    shots.clear();
    particles.clear();
    props.clear();
    r.reset(grid, keep);
    enemies.reset(grid, r.random);
    for (int j = 0; j < int(grid.size()); ++j)
        for (int i = 0; i < int(grid[j].size()); ++i) {
            char c = grid[j][i];
            int meshId = 0;
            float size = 0, base = 3, angle = 0;
            switch (c) {
            case 'P':
                meshId = id <= 15 ? 167 : id <= 30 ? 168 : 315;
                size = id <= 15 ? 120.f : id <= 30 ? 130.f : 145.f;
                break;
            case 'A':
                meshId = 166;
                size = 80;
                break;
            case 'V':
                meshId = 176;
                size = 135;
                base = 2;
                break;
            case 'N':
            case 'E':
            case 'S':
            case 'W':
                meshId = 172;
                size = 80;
                angle = -90.f * int(std::string("NESW").find(c));
                break;
            case '!':
                break;
            default:
                continue;
            }
            float bottom = 0;
            if (meshId == 166)
                bottom = upCannonBottom;
            else if (meshId == 176)
                bottom = volcanoBottom;
            else if (meshId == 172)
                bottom = cannonBottom;
            props.push_back({c, meshId, size, i * 40.f, j * 40.f, base, angle, base - size * bottom});
        }
}

void World::puff(int bmp, float x, float y, float z, float size, int age, float vx, float vy, float vz) {
    if (particles.size() < 1300)
        particles.push_back({bmp, x, y, z, vx, vy, vz, size, age, age});
}

float World::sq(float v) {
    return v * v;
}

void World::nearby(int id, float x, float z) {
    if (sq(x - 40 * r.x) + sq(z - 40 * r.y) < sq(450))
        sounds.push_back(id);
}

void World::advanceWeapons() {
    for (auto& p : particles) {
        p.x += p.dx;
        p.y += p.dy;
        p.z += p.dz;
        --p.life;
    }
    particles.erase(std::remove_if(particles.begin(), particles.end(), [](auto& p) { return p.life <= 0; }),
                    particles.end());
    for (auto& s : shots) {
        ++s.age;
        if (s.kind == '!')
            s.y = 1.5f * s.age;
        else if (s.kind == 'A' || s.kind == 'V')
            s.y = s.base + 100 * std::sin(pi * s.age / 200);
        else if (s.kind == 'd' && s.y > 20) {
            s.y -= 1.2f;
            if (s.y <= 20) {
                float dx = r.cellX * 40 - s.x, dz = r.cellY * 40 - s.z;
                int a = std::abs(dx) > std::abs(dz) ? (dx > 0 ? 1 : 3) : (dz > 0 ? 2 : 0);
                s.dx = 1.2f * stepX[a];
                s.dz = 1.2f * stepZ[a];
            }
        }
        s.x += s.dx;
        s.z += s.dz;
        if (s.kind != '!' && s.age % 5 == 0)
            puff(s.kind == 'd' ? 183 : 170, s.x, s.y, s.z, 14, 30);
    }
    shots.erase(
        std::remove_if(shots.begin(), shots.end(),
                       [&](const EnemyShot& s) {
                           if (s.kind == '!')
                               return s.age > 80;
                           if (s.kind == 'A' || s.kind == 'V')
                               return s.y < 0;
                           int x = int(std::floor(s.x / 40 + .5f)), y = int(std::floor(s.z / 40 + .5f));
                           if (s.age > 15 && s.y < 40 && r.inside(x, y) && Rules::wall(r.map[y][x]))
                               return true;
                           return x < -1 || y < -1 || x > int(r.map[0].size()) || y > int(r.map.size());
                       }),
        shots.end());
    for (auto& e : enemies.fire) {
        shots.push_back({'d', e.first * 40, e.second * 40, 111, 0, 0, 0});
        nearby(243, e.first * 40, e.second * 40);
    }
    for (auto& e : enemies.explosions) {
        nearby(235, e.first * 40, e.second * 40);
        for (int k = 0; k < 22; ++k) {
            float a = k * 2 * pi / 22;
            puff(162, e.first * 40, 20, e.second * 40, 26, 40, std::sin(a) * .9f, .12f * (k % 6),
                 std::cos(a) * .9f);
        }
    }
    for (auto& p : props) {
        char c = p.type;
        const float y = p.originY;
        if (c == '!') {
            int t = elapsed % 401;
            if (t == 200)
                nearby(318, p.x, p.z);
            if (t > 200 && t % 10 == 0)
                shots.push_back({'!', p.x, p.z, 0, 0, 0, 0});
        } else if ((c == 'A' && elapsed % 200 == 0) ||
                   (c == 'V' && elapsed % 2500 >= 1500 && elapsed % 50 == 0)) {
            float a = (r.random.below(360)) * pi / 180;
            float speed = (c == 'A' ? 45.f : 80.f) / 200;
            float start = y + (c == 'A' ? 10 : 0);
            shots.push_back({c, p.x, p.z, start, speed * std::sin(a), speed * std::cos(a), start});
            nearby(244, p.x, p.z);
        } else if (p.id == 172 && elapsed % 450 == 0) {
            int d = int(-p.angle / 90);
            shots.push_back({c, p.x, p.z, y, 1.6f * stepX[d], 1.6f * stepZ[d], y});
            nearby(243, p.x, p.z);
        }
    }
}

void World::tick(int dir, bool fire, bool camera) {
    Keys k;
    if (dir >= 0 && dir < 4)
        k.dir[dir] = true;
    k.fire = fire;
    k.cam = camera;
    batch(1, k);
}

// Original 420604..4206CA. Commands affect the next simulation tick, even
// when several fixed steps are needed to catch up to a single rendered frame.
void World::batch(int steps, const Keys& keys) {
    sounds.clear();
    for (int i = 0; i < steps; ++i)
        advance();
    applyControls(keys, steps);
}

void World::applyControls(const Keys& keys, int steps) {
    if (r.dead || r.cleared)
        return;
    Input in;
    in.fire = keys.fire;
    in.newFireSource = (keys.fireSources & ~previousFireSources) != 0;
    previousFireSources = keys.fireSources;
    if (keys.cam) {
        // 4209A3: pitch and horizontal rotation are independent.
        if (keys.dir[0])
            pitch = std::min(pitch + .5f * steps, 1.4207963f * 180 / pi);
        else if (keys.dir[2])
            pitch = std::max(pitch - .5f * steps, .2f * 180 / pi);
        if (!turn && (keys.dir[1] || keys.dir[3])) {
            spin = keys.dir[1] ? -1 : 1;
            view = (view + spin + 4) % 4;
            turn = 60;
        }
    } else if (!turn && keys.direction() >= 0) {
        int d = (keys.direction() + view) % 4;
        in.dx = stepX[d];
        in.dy = stepZ[d];
    }
    const auto count = r.sounds.size();
    r.apply(in);
    sounds.insert(sounds.end(), r.sounds.begin() + count, r.sounds.end());
}

void World::advance() {
    ++elapsed;
    // Resolve contact against the pre-move state. Player and enemy updates
    // share a random stream with the weapons, so preserve their order.
    const auto state = r.state;
    enemies.collide(r);
    for (auto& s : shots)
        if (r.touching(s.x / 40, s.z / 40, 7.f / 40, s.y / 40))
            r.die();
    r.advance();
    if (!r.dead && !r.cleared && turn) {
        yaw += spin * 1.5f;
        if (!--turn)
            yaw = view * 90.f;
    }
    // 00426ECB creates an effect only on a breakable enemy. Neither a
    // blocked map tile (004273D0) nor an immune enemy emits this event.
    for (const auto& impact : enemies.impacts) {
        nearby(234, impact.x * 40, impact.y * 40);
        for (int k = 0; k < 9; ++k) {
            float a = 2 * pi * k / 9;
            puff(160, impact.x * 40, impact.height * 40, impact.y * 40, 15, 35, std::cos(a) * .65f, .2f * k,
                 std::sin(a) * .65f);
        }
    }
    enemies.advance(r);
    advanceWeapons();
    for (int id : r.sounds)
        sounds.push_back(id);
    if (r.cleared || r.dead) {
        if (r.state == hop::Rules::Hidden) {
            if (state != hop::Rules::Hidden) {
                sounds.push_back(r.cleared ? 241 : 235);
                for (int j = 0; j < 32; ++j) {
                    float a = 2 * pi * j / 32;
                    puff(r.cleared ? 160 : 162, r.x * 40, (r.height + r.playerCentre) * 40, r.y * 40, 32, 65,
                         std::sin(a) * 1.4f, .22f * (j % 9), std::cos(a) * 1.4f);
                }
            }
            ++finished;
        }
        pitch = std::min(1.4207963f * 180 / pi, pitch + .07f);
        yaw -= .5f;
        if (r.cleared) {
            dist = std::max(140.f, dist - .5f);
            targetY += .7f;
        } else
            dist += .5f;
    }
}

} // namespace hop
