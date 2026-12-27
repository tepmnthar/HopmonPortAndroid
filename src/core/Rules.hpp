#pragma once
#include "Random.hpp"
#include <string>
#include <utility>
#include <vector>

// Reconstructed from the uploaded x86 Hopmon 2.0. Comments use its preferred VAs.
// Grid coordinates are zero-based tile centres, +y down, heights in tiles.
namespace hop {
struct Input {
    int dx = 0, dy = 0; // absolute map axes after applying the camera yaw
    bool fire = false;
    bool newFireSource = false;
};
struct Shot {
    float x, y;
    int dx, dy;
    float height; // centre above floor
    int slot = 0; // The three slots retain their original traversal order.
};

struct Rules {
    Random random;
    static constexpr float tile = 40.f;
    // XPac::Reset, XCrystal::XCrystal, mesh bounds in 148.x and 171.x.
    static constexpr float playerCentre = (.35f * 45 + 3) / tile;
    static constexpr float crystalCentre = (.30f * 30 + 30) / tile;
    static constexpr float playerRadius = 13.f / tile;
    static constexpr float shotRadius = 8.f / tile;
    static constexpr int tickMs = 10;
    enum State { Hidden = 0, Idle = 1, Hop = 2, Arrow = 3, Ascending = 4, Dying = 5 };
    State state = Idle;
    int elapsed = 0, duration = 0;
    int cellX = 0, cellY = 0; // destination reserved by StartMoving or StartArrow
    float x = 0, y = 0, height = 0;
    int face = 0, dx = 0, dy = -1, frame = 0, energy = 0;
    int carried = 0, banked = 0, total = 0;
    bool dead = false, cleared = false;
    std::vector<std::string> map;
    std::vector<Shot> shots;
    std::vector<int> sounds; // resource IDs queued during this tick
    struct Rising {
        float x, y, height;
        int age = 0;
        bool scattered = false;
        float speedX = 0, speedY = 0, base = 0;
    };
    std::vector<Rising> rising;

    // A level transition preserves fire energy. A new session starts empty.
    void reset(const std::vector<std::string>& rows, bool keepEnergy = false);
    bool inside(int i, int j) const;
    static bool wall(char c);
    // XMap::IsBlocked_Pac 4235F0 and IsBlocked_Fire 4236A0.
    bool blocked(int i, int j) const;
    void removeEnemy(int i, int j);
    bool touching(float ex, float ey, float radius, float centreHeight = -1) const;
    static bool hits(const Shot& shot, float ex, float ey, float radius, float centreHeight);
    static int direction(int a, int b);
    void die();
    // CD3DApplication::Render3DEnvironment 402682 and XGameObject::ProcessFrame
    // 420604. Resolve collisions before simulation and sample input afterwards.
    void advance();
    void apply(Input in);
    void tick(Input in = {}) {
        advance();
        apply(in);
    }

  private:
    static constexpr float pi = 3.14159265358979323846f;
    static constexpr int vx[] = {0, 1, 0, -1}, vy[] = {-1, 0, 1, 0};
    static bool overlap(float a, float b, float h, float r);
    int walk = 0;
    bool wasFiring = false, deathSound = false;
    float deathBase = 0;
    // XPac::StartMoving 427BE0, StartArrow 427D10.
    void start(int dir, bool arrow);
    // XPac::ProcessFrame 428089..4283C0.
    void progress();
    // XCrystalList::CheckCollisionWithPac 417B10 and CheckCollisionRadius 40F8E0.
    void collect();
    // XPac::ProcessFrame 428549. Resting 80 ticks is required per crystal,
    // and once more after the last crystal starts to rise.
    void onFloor();
    // XCrystal::ProcessFrame 41851E..4186D0.
    void advanceCrystals();
    // XPacFire::ProcessFrame 427300, padded outside ring is '.' not a wall.
    void advanceShots();
};
} // namespace hop
