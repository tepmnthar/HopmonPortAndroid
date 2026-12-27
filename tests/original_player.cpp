// Compare the production player against XPac traces from original_player.py.
#include "../src/core/Rules.hpp"
#include <cmath>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
struct Sample {
    std::string kind;
    int direction, load, tick;
    int state, elapsed, cellX, cellY, face, energy, frame, carry;
    float distance, height;
};

constexpr int dx[] = {0, 1, 0, -1}, dy[] = {-1, 0, 1, 0};
constexpr int origin = 2;

void start(hop::Rules& r, const Sample& s) {
    std::vector<std::string> rows(5, std::string(5, '-'));
    rows[origin][origin] = '@';
    if (s.kind == "wall")
        rows[origin + dy[s.direction]][origin + dx[s.direction]] = '1';
    r.reset(rows);
    r.carried = r.total = s.load;
    if (s.kind == "warp")
        r.map[origin][origin] = '*';
    if (s.kind == "warp" || s.kind == "idle")
        return;
    // The original starts motion before the first 10 ms clock step.
    if (s.kind == "arrow") {
        // Trigger the floor tile through production logic. Its activation
        // resets the motion timer. Discard the setup tick's energy gain.
        r.map[origin][origin] = "[>]<"[s.direction];
        r.advance();
        r.energy = 0;
    } else if (s.kind == "hop" || s.kind == "wall") {
        r.apply({dx[s.direction], dy[s.direction], false});
    } else
        throw std::runtime_error("Unknown reference scenario");
}

bool compare(const hop::Rules& r, const Sample& s) {
    constexpr float epsilon = 0.0001f; // world units, including rounding in the trace
    bool ok = true;
    auto check = [&](const char* field, auto got, auto expected, float tolerance = 0) {
        if (std::abs(double(got) - double(expected)) <= tolerance)
            return;
        std::cerr << s.kind << " dir=" << s.direction << " load=" << s.load << " tick=" << s.tick << " "
                  << field << " expected " << expected << " got " << got << "\n";
        ok = false;
    };
    check("state", int(r.state), s.state);
    check("timer", r.elapsed, s.elapsed);
    check("cell X", r.cellX, s.cellX);
    check("cell Y", r.cellY, s.cellY);
    check("facing", r.face, s.face);
    check("energy", r.energy, s.energy);
    check("frame", r.frame, s.frame);
    check("carried", r.carried, s.carry);
    check("delivered", r.banked, s.load - s.carry);
    check("cleared", int(r.cleared), int(s.state == hop::Rules::Ascending));
    check("X", (r.x - origin) * r.tile, s.distance * dx[s.direction], epsilon);
    check("Y", (r.y - origin) * r.tile, s.distance * dy[s.direction], epsilon);
    check("height", r.height * r.tile, s.height, epsilon);
    return ok;
}
} // namespace

int main(int argc, char** argv) try {
    if (argc != 2)
        throw std::runtime_error("Usage: original_player <reference.txt>");
    std::ifstream input(argv[1]);
    if (!input)
        throw std::runtime_error("Missing player reference");
    hop::Rules r;
    int count = 0, scenarios = 0, mismatches = 0;
    Sample prev{};
    for (std::string line; std::getline(input, line);) {
        Sample s;
        std::istringstream row(line);
        if (!(row >> s.kind >> s.direction >> s.load >> s.tick >> s.state >> s.elapsed >> s.cellX >>
              s.cellY >> s.face >> s.energy >> s.frame >> s.carry >> s.distance >> s.height) ||
            s.direction < 0 || s.direction >= 4 || s.load < 0)
            throw std::runtime_error("Malformed reference line " + std::to_string(count + 1));
        if (!s.tick) {
            start(r, s);
            ++scenarios;
        } else {
            if (s.tick != prev.tick + 1 || s.kind != prev.kind || s.direction != prev.direction ||
                s.load != prev.load)
                throw std::runtime_error("Missing tick at line " + std::to_string(count + 1));
            r.tick();
        }
        if (!compare(r, s))
            ++mismatches;
        prev = s;
        ++count;
    }
    if (count != 2312 || scenarios != 32)
        throw std::runtime_error("Incomplete player trace");
    std::cout << count << " XPac samples across " << scenarios << " scenarios, " << mismatches
              << " mismatches\n";
    return mismatches ? 1 : 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
