#ifdef NDEBUG
#undef NDEBUG // Keep all test assertions active in release builds.
#endif
#include "../src/core/Enemies.hpp"
#include <cassert>
#include <cstdio>
#include "MapFixture.hpp"
#include <set>

int main(int argc, char** argv) {
    using namespace hop;
    Enemies e;
    Rules r;
    r.random.seed(1);
    int fired = 0, entities = 0, crystals = 0;
    std::set<char> seen;
    for (int i = 1; i <= 45; ++i) {
        auto rows = fixture::rows(i, argc > 1 ? argv[1] : "");
        r.reset(rows);
        e.reset(rows, r.random);
        for (auto& enemy : e.list)
            seen.insert(enemy.type);
        entities += int(e.list.size());
        crystals += r.total;
        for (int frame = 0; frame < 4000; ++frame) {
            e.collide(r);
            r.tick();
            e.advance(r);
            fired += int(e.fire.size());
            for (auto& enemy : e.list) {
                assert(enemy.x >= 0 && enemy.x < rows.front().size());
                assert(enemy.y >= 0 && enemy.y < rows.size());
                assert(enemy.lift >= -.001f && enemy.lift <= 100.f);
                assert(enemy.face >= 0 && enemy.face < 4);
                assert(r.inside(enemy.col, enemy.row));
                for (auto& other : e.list)
                    if (&enemy != &other && (enemy.type == 'd') == (other.type == 'd'))
                        assert(enemy.col != other.col || enemy.row != other.row);
            }
        }
    }
    assert(seen.size() == 13 && fired > 0 && crystals == 534);
    std::printf("45 maps, %d enemies, %d crystals, %d UFO shots\n", entities, crystals, fired);
    for (char type : seen) {
        std::vector<std::string> grid{"@---", std::string(3, '-') + type};
        r.reset(grid);
        e.reset(grid, r.random);
        Enemy& t = e.list[0];
        bool fragile = std::string("abcexy").find(type) != std::string::npos;
        int strength = type == 'b' || type == 'e' ? 2 : 1;
        for (int i = 0; i < strength; i++) {
            r.shots.push_back({3.f, 1.f, 0, 1, t.centre()});
            e.collide(r);
            assert(r.shots.empty());
            assert(t.dying == (fragile && i == strength - 1));
        }
        if (!fragile)
            continue;
        assert(!r.blocked(3, 1));
        int pops = 0;
        for (int i = 0; i < 240; i++) {
            e.advance(r);
            pops += int(e.explosions.size());
        }
        assert(t.hp == 0 && pops == 1);
    }
    std::puts("13 enemy types passed collision / shield tests");
}
