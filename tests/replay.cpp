// Standalone regression replay for level 1. No changes to the live game state
// except the same directional and fire inputs the host can send.
#include "../src/game/World.hpp"
#include "MapFixture.hpp"
#include <algorithm>
#include <string_view>
#include <fstream>
#include <iostream>
#include <random>

using namespace hop;
struct Replay {
    World world;
    std::string tape;
    int fired = 0;
    Replay(const std::vector<std::string>& rows) {
        world.r.random.seed(1);
        world.reset(1, rows);
    }
    bool press(char c, int n = 1) {
        auto dir = std::string_view("URDLF.").find(c);
        if (dir == std::string_view::npos)
            return false;
        for (int t = 0; t < n; ++t) {
            tape += c;
            world.tick(dir < 4 ? static_cast<int>(dir) : -1, c == 'F', false);
            fired += static_cast<int>(std::count(world.sounds.begin(), world.sounds.end(), 238));
            if (world.r.dead)
                return false;
        }
        return true;
    }
    bool walk(char d, int n) {
        for (int i = 0; i < n; ++i) {
            if (!press(d) || world.r.state != Rules::Hop || !press('.', world.r.duration))
                return false;
        }
        return true;
    }
    bool path(const int* pause) {
        if (!walk('U', 1) || !walk('L', 5))
            return false;
        for (int i = 0; i < 4; ++i) {
            char forward = i % 2 == 0 ? 'U' : 'D', back = forward == 'U' ? 'D' : 'U';
            if (i == 2 && !walk('R', 10))
                return false;
            if (!walk(forward, 1) || !press('.', pause[i]) || !press('F') || !press('.', 333) ||
                !press('F') || !walk(forward, 5) || !walk(back, 6))
                return false;
        }
        return walk('L', 5) && press('.', 400) && world.r.cleared;
    }
    void save() const {
        std::ofstream out("tests/fixtures/level01.txt");
        for (size_t first = 0, last; first < tape.size(); first = last) {
            last = first + 1;
            while (last < tape.size() && tape[first] == tape[last])
                ++last;
            out << last - first << " " << tape[first] << "\n";
        }
    }
    void summary() const {
        std::cout << "ticks=" << tape.size() << " shots=" << fired << " crystals=" << world.r.banked << "/"
                  << world.r.total << " dead=" << world.r.dead << " cleared=" << world.r.cleared << "\n";
    }
};

int main(int argc, char** argv) {
    bool record = argc >= 2 && std::string(argv[1]) == "--record";
    const int first = record ? 2 : 1;
    auto rows = fixture::rows(1, argc > first ? argv[first] : "");
    if (record) {
        // Only vary wait times before attacking each gate. Replay the entire
        // unmodified level, including every enemy, using the same seed.
        std::mt19937 rng(12);
        for (int i = 0; i < 2000; ++i) {
            int pause[4];
            for (auto& t : pause)
                t = int(rng() % 450) + 85;
            Replay player(rows);
            if (player.path(pause)) {
                player.summary();
                player.save();
                return 0;
            }
        }
        return 3;
    }
    Replay player(rows);
    std::ifstream in(argc > first + 1 ? argv[first + 1] : "tests/fixtures/level01.txt");
    if (!in)
        return 2;
    int n;
    char c;
    while (in >> n >> c) {
        if (n <= 0 || n > 10000 || !player.press(c, n)) {
            player.summary();
            return 4;
        }
    }
    player.summary();
    return player.world.r.cleared && player.world.r.banked == 4 && !player.world.r.dead ? 0 : 1;
}
