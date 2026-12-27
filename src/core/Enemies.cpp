#include "Enemies.hpp"
#include <cmath>

namespace hop {

float Enemy::centre() const {
    return (lift + groundOffset) / 40.f;
}

void Enemies::reset(const std::vector<std::string>& rows, Random& rng) {
    list.clear();
    impacts.clear();
    fire.clear();
    explosions.clear();
    for (int y = 0; y < int(rows.size()); ++y) {
        for (int x = 0; x < int(rows[y].size()); ++x) {
            char c = rows[y][x];
            if (c < 'a' || c > 'z')
                continue;
            Enemy e;
            e.type = c;
            e.x = float(e.col = x);
            e.y = float(e.row = y);
            auto model = [&](int id, float scale, float lift, float offset) {
                e.mesh = id;
                e.scale = scale;
                e.lift = lift;
                e.groundOffset = scale * offset;
            };
            if (c >= 'a' && c <= 'e') {
                e.face = rng.below(4);
                e.breakable = c != 'd';
            }
            switch (c) {
            case 'a':
                model(157, 50, 9, .405f);
                break; // Ghost
            case 'b':
                model(164, 63, 10, .201f);
                e.hp = 2;
                break; // Cube
            case 'c':
                model(175, 80, 3, .2225f);
                break; // Kurage
            case 'd':
                model(173, 60, 100, .189498f);
                e.radius = 18;
                e.phase = rng.below(6) + 3;
                break;
            case 'e':
                model(210, 53, 9, .3315f);
                e.hp = 2;
                e.steps = rng.below(15) + 15;
                break;
            case 'm':
            case 'n':
            case 'o':
            case 'p':
                model(c < 'o' ? 165 : 179, 30, 3, .8f);
                e.face = (c == 'm' || c == 'o') ? 0 : 2;
                break;
            case 'q':
            case 'r':
                model(c == 'q' ? 178 : 177, 35, 60, .599f);
                break;
            case 'x':
            case 'y':
                model(180, 35, 0, .78708f);
                e.face = c == 'x' ? 0 : 1;
                e.radius = 10;
                e.breakable = true;
                break;
            default:
                continue;
            }
            list.push_back(e);
        }
    }
}

void Enemies::collide(Rules& r) {
    for (const auto& e : list) {
        if (e.hp > 0 && !e.dying && r.touching(e.x, e.y, e.radius / 40.f, e.centre())) {
            r.die();
            break;
        }
    }
    // XPacFireList::CheckCollisionWithEnemy (00426DC0): active state is tested
    // only at the start of each shot's pass. SetState(0) at 00426EDC does not
    // stop the inner enemy loop. Defer removal until every contact was tested.
    impacts.clear();
    for (auto shot = r.shots.begin(); shot != r.shots.end();) {
        bool consumed = false;
        for (auto& e : list) {
            if (e.hp <= 0 || e.dying || !Rules::hits(*shot, e.x, e.y, e.radius / Rules::tile, e.centre()))
                continue;
            consumed = true;
            if (!e.breakable)
                continue;
            impacts.push_back(*shot);
            if (e.hp > 1) {
                --e.hp;
                continue;
            }
            // Release the reserved cell immediately and keep drawing the death arc.
            e.dying = true;
            e.state = Enemy::Dying;
            e.time = 0;
            e.deathLift = e.lift;
            e.face = (Rules::direction(shot->dx, shot->dy) + 2) % 4;
            if (e.type == 'b')
                e.mesh = 329;
            if (e.type == 'c')
                e.mesh = 175;
            if (e.type == 'e')
                e.mesh = 330;
            r.removeEnemy(e.col, e.row);
        }
        if (consumed)
            shot = r.shots.erase(shot);
        else
            ++shot;
    }
}

void Enemies::advance(Rules& r) {
    fire.clear();
    explosions.clear();
    for (auto& e : list) {
        if (e.hp <= 0)
            continue;
        ++e.time;
        if (e.dying) {
            e.roll -= 8 * pi / 180;
            e.lift = e.deathLift + 120.f * std::sin(pi * e.time / 160.f);
            if (e.lift + e.groundOffset < e.radius) {
                explosions.emplace_back(e.x, e.y);
                e.hp = 0;
            }
            continue;
        }
        if (e.state == Enemy::Firing) {
            e.yaw += 2.5f * pi / 180;
            if (e.time == 170)
                fire.emplace_back(e.x, e.y);
            if (e.time >= 300) {
                e.state = Enemy::Wait;
                e.time = 0;
            }
        } else if (e.state == Enemy::Move) {
            if (e.type == 'q' || e.type == 'r')
                dropBox(r, e);
            else
                move(e);
        }
        // The original tests for WAIT again on the movement completion tick.
        if (e.state == Enemy::Wait)
            wait(r, e);
    }
}

bool Enemies::blocked(const Rules& r, const Enemy& e, int dir) const {
    int x = e.col + dx[dir], y = e.row + dy[dir];
    if (!r.inside(x, y))
        return true;
    char cell = r.map[y][x];
    bool air = e.type == 'd';
    if (cell == '.')
        return true;
    if (air ? (cell == 'P' || cell == '3') : (cell == '+' || Rules::wall(cell)))
        return true;
    for (const Enemy& other : list)
        if (!other.dying && other.hp > 0 && (other.type == 'd') == air && other.col == x && other.row == y)
            return true;
    return false;
}

int Enemies::towards(Rules& r, const Enemy& e) {
    int x = r.cellX - e.col, y = r.cellY - e.row;
    if (!x && !y)
        return -1;
    if (std::abs(x) > std::abs(y) || (std::abs(x) == std::abs(y) && !r.random.below(2)))
        return x > 0 ? 1 : 3;
    return y > 0 ? 2 : 0;
}

void Enemies::start(Enemy& e, int dir) {
    e.face = dir;
    e.col += dx[dir];
    e.row += dy[dir];
    e.time = 0;
    e.state = Enemy::Move;
}

void Enemies::wait(Rules& r, Enemy& e) {
    if (e.type == 'x' || e.type == 'y')
        return;
    if (e.type == 'q' || e.type == 'r') {
        if (e.type == 'q' || (r.cellX == e.col && r.cellY == e.row)) {
            e.time = 0;
            e.state = Enemy::Move;
        }
        return;
    }
    if (e.type == 'd') {
        ufo(r, e);
        return;
    }
    if (e.type == 'c' && e.time <= 20)
        return;
    if (e.type == 'e') {
        if (e.phase == 0 && e.steps <= 0) {
            e.phase = 1;
            return;
        }
        if (e.phase == 1) {
            e.mesh = e.hp == 2 ? 210 : 330;
            if (e.time >= 250) {
                e.phase = 2;
                e.steps = 10;
            }
            return;
        }
        if (e.phase == 2 && e.steps <= 0) {
            e.phase = 0;
            e.steps = 15 + r.random.below(15);
            return;
        }
    }
    // Needle balls have a fixed preference order, no random pursuit.
    if (e.type >= 'm' && e.type <= 'p') {
        for (int turn : {0, 1, 3, 2}) {
            int dir = (e.face + turn) % 4;
            if (!blocked(r, e, dir)) {
                start(e, dir);
                break;
            }
        }
        return;
    }
    // DefaultProcessWait 0041C9F0: straight gets two tickets,
    // each free side gets one, and pursuit can add a fifth.
    int choices[5], n = 0;
    if (!blocked(r, e, e.face)) {
        choices[n++] = e.face;
        choices[n++] = e.face;
    }
    for (int turn : {1, 3}) {
        int dir = (e.face + turn) % 4;
        if (!blocked(r, e, dir))
            choices[n++] = dir;
    }
    int back = (e.face + 2) % 4, seek = towards(r, e);
    if (seek >= 0 && seek != back && !blocked(r, e, seek))
        choices[n++] = seek;
    if (n)
        start(e, choices[r.random.below(n)]);
    else if (!blocked(r, e, back))
        start(e, back);
}

void Enemies::ufo(Rules& r, Enemy& e) {
    int dir = e.face;
    if (e.steps >= 3) {
        e.steps = 0;
        if (--e.phase <= 0) {
            e.phase = 2 + r.random.below(5);
            if (!Rules::wall(r.map[e.row][e.col])) {
                r.sounds.push_back(319);
                e.state = Enemy::Firing;
                e.time = 0;
                return;
            }
        }
        dir = r.random.below(2) ? -1 : towards(r, e);
        if (dir < 0)
            dir = r.random.below(4);
    }
    if (blocked(r, e, dir))
        dir = r.random.below(4);
    if (!blocked(r, e, dir))
        start(e, dir);
}

void Enemies::move(Enemy& e) {
    int duration = 60;
    switch (e.type) {
    case 'b':
        duration = 65;
        e.mesh = e.hp == 2 ? 164 : 329;
        e.roll += pi / 117.f;
        break;
    case 'c':
        duration = 80;
        e.mesh = e.time < 80 ? 174 : 175;
        e.lift = 3.f + (e.time < 80 ? 47.f * std::sin(pi * e.time / 80.f) : 0.f);
        break;
    case 'd':
        duration = 100;
        e.yaw += pi / 180;
        break;
    case 'e':
        duration = e.phase == 0 ? 70 : 25;
        e.mesh =
            e.hp == 2 ? (e.phase == 0 && e.time < 35 ? 210 : 212) : (e.phase == 0 && e.time < 35 ? 330 : 331);
        break;
    case 'm':
    case 'n':
        duration = 50;
        e.roll += pi / 100;
        break;
    case 'o':
    case 'p':
        duration = 35;
        e.roll += pi / 70;
        break;
    }
    float remaining = 1.f - float(e.time) / duration;
    e.x = e.col - dx[e.face] * remaining;
    e.y = e.row - dy[e.face] * remaining;
    if (e.time >= duration) {
        if (e.type == 'd')
            ++e.steps;
        if (e.type == 'e')
            --e.steps;
        e.state = Enemy::Wait;
        e.time = 0;
    }
}

void Enemies::dropBox(Rules& r, Enemy& e) {
    int begin = e.type == 'q' ? 200 : 80;
    if (e.time < begin)
        return;
    if (e.time < begin + 40) {
        e.lift = 60 * std::cos((e.time - begin) * pi / 80);
        return;
    }
    if (e.time == begin + 40)
        r.sounds.push_back(245);
    e.lift = 0;
    if (e.type == 'q') {
        if (e.time >= 390)
            e.lift = .4f * (e.time - 390);
        if (e.time >= 540) {
            e.time = 0;
            e.state = Enemy::Wait;
        }
    }
}

} // namespace hop
