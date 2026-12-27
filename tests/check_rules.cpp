#ifdef NDEBUG
#undef NDEBUG // Keep all test assertions active in release builds.
#endif
#include "../src/core/Rules.hpp"
#include <cassert>
#include <cstdio>
#include "MapFixture.hpp"
#include <iostream>

static void waitTicks(hop::Rules& r, int n) {
    while (n-- > 0)
        r.tick();
}

// Run with the project directory as CWD. This executable does not run Hopmon.exe.
int main(int argc, char** argv) {
    using R = hop::Rules;
    R r;
    int all = 0;
    for (int level = 1; level <= 45; ++level) {
        auto rows = fixture::rows(level, argc > 1 ? argv[1] : "");
        r.reset(rows);
        assert(rows.at(r.cellY).at(r.cellX) == '@' && r.total > 0);
        all += r.total;
    }
    assert(all == 534);
    r.reset({"+++-", "+V+@", "+++-"});
    assert(r.blocked(0, 0) && r.blocked(2, 1) && !r.blocked(3, 0));
    r.reset({"@$*$"});
    r.tick({1, 0});
    assert(r.state == R::Hop && r.duration == 40 && r.cellX == 1 && r.x == 0);
    r.tick();
    assert(r.frame == 1);
    waitTicks(r, 19);
    assert(r.x == 0.5f && r.height == 0.375f && r.frame == 0);
    waitTicks(r, 10);
    assert(r.frame == 2);
    waitTicks(r, 10);
    assert(r.state == R::Idle && r.carried == 1 && r.map[0][1] == '-');
    r.tick({1, 0});
    assert(r.duration == 43);
    waitTicks(r, 43 + 79);
    assert(r.x == 2 && r.banked == 0);
    r.tick();
    assert(r.carried == 0 && r.banked == 1 && !r.cleared);
    r.tick({1, 0});
    waitTicks(r, 40);
    r.tick({-1, 0});
    waitTicks(r, 43 + 80);
    assert(r.banked == 2 && !r.cleared);
    waitTicks(r, 80);
    assert(r.cleared && r.state == R::Ascending);
    r.reset({"@>-x."});
    r.tick({1, 0});
    waitTicks(r, 40);
    assert(r.state == R::Arrow && r.frame == 3);
    r.tick({0, -1});
    assert(r.face == 0);
    waitTicks(r, 19);
    assert(r.state == R::Idle && r.x == 2 && r.face == 0);
    r.tick({1, 0});
    assert(r.face == 1 && r.state == R::Idle);
    r.removeEnemy(3, 0);
    r.tick({1, 0});
    waitTicks(r, 40);
    assert(r.x == 3 && r.blocked(4, 0));
    r.die();
    waitTicks(r, 205);
    assert(r.dead && r.state == R::Hidden);
    r.reset({"@$"});
    r.tick({1, 0});
    waitTicks(r, 40);
    r.die();
    waitTicks(r, 80);
    assert(r.rising.size() == 1 && r.rising[0].scattered);
    assert(r.rising[0].height == r.playerCentre + 2.f);
    waitTicks(r, 140);
    assert(r.rising.empty());
    r.reset({"---", "---", "-@-"});
    waitTicks(r, 333);
    assert(r.energy == 999);
    r.tick({0, 0, true});
    assert(r.energy == 0 && r.shots.size() == 1);
    assert(r.shots[0].y == 1.5f);
    r.tick();
    assert(r.shots[0].y == 1.4375f);
    assert(R::hits(r.shots[0], 1, 1.4375f, .1f, R::playerCentre));
    assert(R::direction(r.shots[0].dx, r.shots[0].dy) == 0);
    std::cout << "PASS 45 maps / 534 crystals, hop, arrows, deposits, shots, death\n";
}
