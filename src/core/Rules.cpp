#include "Rules.hpp"
#include <algorithm>
#include <cmath>

namespace hop {

void Rules::reset(const std::vector<std::string>& rows, bool keepEnergy) {
    const int oldEnergy = energy;
    Rules next;
    next.random = random; // Advancing/restarting a stage does not reseed the session.
    next.map = rows;
    *this = std::move(next);
    if (keepEnergy)
        energy = oldEnergy;
    for (int j = 0; j < int(map.size()); ++j)
        for (int i = 0; i < int(map[j].size()); ++i) {
            auto& c = map[j][i];
            if (c == '@') {
                x = float(cellX = i);
                y = float(cellY = j);
                c = '-';
            } else if (c == '$')
                ++total;
            // XMap::_CreateMapObject 424156 marks the eight cells in a
            // volcano's footprint as solid, not ordinary '+' floor.
            else if (c == 'V') {
                for (int oy = -1; oy <= 1; ++oy)
                    for (int ox = -1; ox <= 1; ++ox)
                        if ((ox || oy) && inside(i + ox, j + oy))
                            map[j + oy][i + ox] = 'Z';
            }
        }
}

bool Rules::inside(int i, int j) const {
    return j >= 0 && j < int(map.size()) && i >= 0 && i < int(map[j].size());
}

bool Rules::wall(char c) {
    return (c >= 'A' && c <= 'Z') || (c >= '1' && c <= '3');
}

bool Rules::blocked(int i, int j) const {
    if (!inside(i, j))
        return true;
    char c = map[j][i];
    return wall(c) || c == '.' || c == 'x' || c == 'y';
}

void Rules::removeEnemy(int i, int j) {
    if (inside(i, j) && map[j][i] >= 'a' && map[j][i] <= 'z')
        map[j][i] = '-';
}

bool Rules::touching(float ex, float ey, float radius, float centreHeight) const {
    if (state != Idle && state != Hop && state != Arrow)
        return false;
    return overlap(x - ex, y - ey, centreHeight < 0 ? 0 : playerCentre + height - centreHeight,
                   radius + playerRadius);
}

bool Rules::hits(const Shot& shot, float ex, float ey, float radius, float centreHeight) {
    return overlap(shot.x - ex, shot.y - ey, shot.height - centreHeight, radius + shotRadius);
}

void Rules::die() {
    if (dead || cleared)
        return;
    dead = true;
    state = Dying;
    frame = 3;
    elapsed = 0;
    deathBase = height;
    deathSound = true;
    // XCrystal::StartGameOver 4182D0 launches carried crystals independently.
    for (int i = 0; i < carried; ++i) {
        float angle = float(random.below(360)) * pi / 180.f;
        float base = playerCentre + height + (20 + 12 * i) / tile;
        rising.push_back({x, y, base, 0, true, std::sin(angle) / tile, -std::cos(angle) / tile, base});
    }
}

void Rules::advance() {
    sounds.clear();
    if (deathSound) {
        sounds.push_back(239);
        deathSound = false;
    }
    if (state == Hop || state == Arrow)
        collect();
    ++elapsed;
    if (energy < 1000) {
        energy += 3;
        if (energy > 1000) {
            energy = 1000;
            sounds.push_back(254);
        }
    }
    if (state == Hop || state == Arrow)
        progress();
    else if (state == Dying) {
        height = deathBase + 140 / tile * std::sin(pi * elapsed / 200);
        if (height + playerCentre < playerRadius)
            state = Hidden;
    } else if (state == Ascending) {
        height += .7f / tile;
        if (height + playerCentre > 500 / tile)
            state = Hidden;
    }
    if (state == Idle && inside(cellX, cellY))
        onFloor();
    advanceCrystals();
    advanceShots();
}

void Rules::apply(Input in) {
    if (!dead && !cleared) {
        if (in.fire && (!wasFiring || in.newFireSource) && energy >= 1000) {
            if (shots.size() < 3) {
                // GetNullIndex (00426FF0) reuses the first empty slot.
                auto next = shots.begin();
                int slot = 0;
                while (next != shots.end() && next->slot == slot) {
                    ++next;
                    ++slot;
                }
                shots.insert(next,
                             {x + dx * 20 / tile, y + dy * 20 / tile, dx, dy, playerCentre + height, slot});
                sounds.push_back(238);
            }
            energy = 0;
        }
        int dir = direction(in.dx, in.dy);
        if (dir >= 0 && state != Hop) {
            face = dir;
            dx = vx[dir];
            dy = vy[dir];
            if (state == Idle)
                start(dir, false);
        }
    }
    wasFiring = in.fire;
}

int Rules::direction(int a, int b) {
    return b < 0 ? 0 : a > 0 ? 1 : b > 0 ? 2 : a < 0 ? 3 : -1;
}

bool Rules::overlap(float a, float b, float h, float r) {
    return a * a + b * b + h * h < r * r;
}

void Rules::start(int dir, bool arrow) {
    int i = cellX + vx[dir], j = cellY + vy[dir];
    if (blocked(i, j))
        return;
    walk = dir;
    cellX = i;
    cellY = j;
    elapsed = 0;
    duration = arrow ? 20 : 40 + 3 * carried;
    state = arrow ? Arrow : Hop;
    if (arrow)
        frame = 3;
    else
        sounds.push_back(255);
}

void Rules::progress() {
    if (elapsed >= duration) {
        x = float(cellX);
        y = float(cellY);
        height = 0;
        state = Idle;
        elapsed = 0;
        frame = 0;
        return;
    }
    float t = float(elapsed) / duration;
    x = cellX - vx[walk] * (1 - t);
    y = cellY - vy[walk] * (1 - t);
    if (state == Hop) {
        height = std::sin(t * pi) * 15 / tile;
        int q = duration / 5;
        frame = elapsed < 2 * q ? 1 : elapsed < 3 * q ? 0 : 2;
    }
}

void Rules::collect() {
    for (int j = cellY - 1; j <= cellY + 1; ++j)
        for (int i = cellX - 1; i <= cellX + 1; ++i) {
            if (!inside(i, j) || map[j][i] != '$')
                continue;
            if (!touching(float(i), float(j), 8 / tile, crystalCentre))
                continue;
            map[j][i] = '-';
            ++carried;
            sounds.push_back(232);
        }
}

void Rules::onFloor() {
    char c = map[cellY][cellX];
    if (c == '*') {
        if (!elapsed || elapsed % 80)
            return;
        if (total == banked) {
            cleared = true;
            state = Ascending;
            frame = 3;
            elapsed = 0;
            sounds.push_back(240);
        } else if (carried > 0) {
            rising.push_back({x, y, playerCentre + (20 + 12 * (carried - 1)) / tile});
            --carried;
            ++banked;
            sounds.push_back(233);
        }
    } else {
        static constexpr char arrows[] = "[>]<";
        for (int d = 0; d < 4; ++d)
            if (c == arrows[d])
                start(d, true);
    }
}

void Rules::advanceCrystals() {
    for (auto& r : rising) {
        ++r.age;
        if (!r.scattered) {
            r.height += .8f / tile;
            continue;
        }
        r.x += r.speedX;
        r.y += r.speedY;
        float offset = r.age < 160 ? 60.f * std::sin(pi * r.age / 160.f) : -1.4f * (r.age - 160);
        r.height = r.base + offset / tile;
    }
    rising.erase(std::remove_if(rising.begin(), rising.end(),
                                [](const Rising& r) {
                                    return r.scattered ? r.height < -20 / tile : r.height > 800 / tile;
                                }),
                 rising.end());
}

void Rules::advanceShots() {
    for (auto& s : shots) {
        s.x += s.dx * 2.5f / tile;
        s.y += s.dy * 2.5f / tile;
    }
    shots.erase(std::remove_if(shots.begin(), shots.end(),
                               [this](const Shot& s) {
                                   int i = int(s.x + 1.5f) - 1, j = int(s.y + 1.5f) - 1;
                                   if (inside(i, j))
                                       return wall(map[j][i]);
                                   return map.empty() || i < -1 || j < -1 || i > int(map.front().size()) ||
                                          j > int(map.size());
                               }),
                shots.end());
}

} // namespace hop
