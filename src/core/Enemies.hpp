#pragma once
#include "Rules.hpp"
#include <utility>

namespace hop {

// x,y are the interpolated position. col,row are reserved immediately
// when the movement starts, like XEnemyBase::StartMoving at 0041C330.
struct Enemy {
    char type{};
    float x{}, y{}, lift{};
    int face{}, hp = 1;
    int mesh{};
    float scale{}, roll{}, yaw{};
    bool dying{};
    int col{}, row{}, time{}, steps{}, phase{};
    enum State { Wait, Move, Firing, Dying } state = Wait;
    float groundOffset{}, radius = 15.f, deathLift{};
    bool breakable{};
    float centre() const;
};

struct Enemies {
    std::vector<Enemy> list;
    std::vector<Shot> impacts; // One effect event per shield hit, including nonfatal damage.
    std::vector<std::pair<float, float>> fire, explosions;

    // XEnemyList::CreateEnemy, 0041B710. The offsets are taken from
    // the lowest local Z in the base X mesh before its -pi/2 X rotation.
    void reset(const std::vector<std::string>& rows, Random& rng);

    // Before movement, XGameObject::ProcessFrame 00420628, 00420649.
    void collide(Rules& r);

    void advance(Rules& r);

  private:
    static constexpr float pi = 3.14159265359f;
    static constexpr int dx[] = {0, 1, 0, -1}, dy[] = {-1, 0, 1, 0};

    // XMap::IsBlocked_Enemy and ::IsBlocked_UFO, 00423710 and 004237C0.
    bool blocked(const Rules& r, const Enemy& e, int dir) const;
    static int towards(Rules& r, const Enemy& e);
    static void start(Enemy& e, int dir);
    void wait(Rules& r, Enemy& e);
    void ufo(Rules& r, Enemy& e);
    static void move(Enemy& e);
    static void dropBox(Rules& r, Enemy& e);
};
} // namespace hop
