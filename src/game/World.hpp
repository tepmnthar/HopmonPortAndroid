#pragma once
#include "../core/Enemies.hpp"
#include "Input.hpp"
#include <algorithm>

namespace hop {
struct EnemyShot {
    char kind;
    float x, z, y, dx, dz, base;
    int age = 0;
};
struct Particle {
    int img;
    float x, y, z, dx, dy, dz, size;
    int life, duration;
};
struct Prop {
    char type;
    int id;
    float size, x, z, base, angle, originY;
};

struct World {
    hop::Rules r;
    hop::Enemies enemies;
    std::vector<EnemyShot> shots;
    std::vector<Particle> particles;
    std::vector<Prop> props;
    int level = 1, elapsed = 0, turn = 0, spin = 0, view = 0, finished = 0;
    float pitch = 45, yaw = 0, dist = 420, targetY = 0;
    std::vector<int> sounds; // Sound IDs in playback order for this tick.
    // The old renderer aligned meshes using the minimum local Z (including
    // zero). Cache the three weapon bounds from CPU vertices before reset.
    template <class Models> void setModelBounds(const Models& meshes) {
        auto bottom = [&](int id) {
            float result = 0;
            for (const auto& vertex : meshes.at(id))
                result = std::min(result, vertex.z);
            return result;
        };
        upCannonBottom = bottom(166);
        volcanoBottom = bottom(176);
        cannonBottom = bottom(172);
    }

    void reset(int id, const std::vector<std::string>& grid, bool keep = false);
    void tick(int dir, bool fire, bool camera);
    void batch(int steps, const Keys& keys);
    void applyControls(const Keys& keys, int steps);

  private:
    unsigned previousFireSources = 0;
    void advance();
    float upCannonBottom = 0, volcanoBottom = 0, cannonBottom = 0;
    void puff(int bmp, float x, float y, float z, float size, int age, float vx = 0, float vy = .15f,
              float vz = 0);
    static float sq(float v);
    // The original calls the sound mixer with a distance-dependent volume.
    void nearby(int id, float x, float z);
    void advanceWeapons();
};
} // namespace hop
