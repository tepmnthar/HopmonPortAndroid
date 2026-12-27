// Compatibility checks for World, its production collision order and its random stream.
// No graphics context, SDL, window, or sound device is needed.
#include "MapFixture.hpp"
#include "../src/assets/content_decode.hpp"
#include "../src/game/World.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <iostream>
#include <map>
#include <string_view>

namespace {

using hop::World;
using Models = std::map<int, std::vector<content::Vertex>>;

void require(bool condition, const std::string& message) {
    if (!condition)
        throw std::runtime_error(message);
}

Models models(const std::filesystem::path& data) {
    Models result;
    for (int id : {166, 172, 176}) {
        std::ifstream f(data / (std::to_string(id) + ".x"), std::ios::binary);
        require(bool(f), "Missing weapon model " + std::to_string(id));
        const std::string raw{std::istreambuf_iterator<char>{f}, {}};
        result.emplace(id, content::decodeMesh(raw));
    }
    return result;
}

// Mix semantic fields rather than raw object bytes. Keep the digest independent
// of padding, pointer size and small libm differences in trigonometric effects.
struct Trace {
    std::uint64_t value = 14695981039346656037ull;

    void add(std::uint32_t x) { value = (value ^ x) * 1099511628211ull; }
    void position(float x) { add(static_cast<int>(std::lround(x * 16.0f))); }

    void record(const World& w, bool omitHitEffects = false) {
        const auto& r = w.r;
        add(r.random.state());
        add(w.elapsed);
        add(w.finished);
        add(w.view);
        add(w.turn);
        add(r.state);
        add(r.elapsed);
        add(r.duration);
        add(r.cellX);
        add(r.cellY);
        add(r.face);
        add(r.frame);
        add(r.energy);
        add(r.carried);
        add(r.banked);
        add(r.dead);
        add(r.cleared);
        position(r.x);
        position(r.y);
        add(static_cast<unsigned>(r.shots.size()));
        for (const auto& s : r.shots) {
            position(s.x);
            position(s.y);
            add(s.dx);
            add(s.dy);
        }
        for (const auto& e : w.enemies.list) {
            add(e.type);
            add(e.col);
            add(e.row);
            add(e.face);
            add(e.state);
            add(e.hp);
            add(e.phase);
            add(e.steps);
            add(e.time);
            add(e.mesh);
        }
        add(static_cast<unsigned>(w.shots.size()));
        for (const auto& shot : w.shots) {
            add(shot.kind);
            add(shot.age);
        }
        auto count = w.particles.size();
        if (omitHitEffects)
            count -= std::count_if(w.particles.begin(), w.particles.end(),
                                   [](const auto& p) { return p.img == 160 && p.duration == 35; });
        add(static_cast<unsigned>(count));
        add(static_cast<unsigned>(r.rising.size()));
        for (int id : w.sounds)
            if (!omitHitEffects || id != 234)
                add(id);
    }
};

// Only the original command timing was applied to the independent reference.
// Controls omit sound 234 and the short-lived impact sparks affected by the
// projectile fix. See docs/regression.csv for all three historical revisions.
struct Expected {
    std::uint64_t referenceControl, full;
};
struct Observation {
    Trace full, control;
    void record(const World& w) {
        full.record(w);
        control.record(w, true);
    }
    void check(Expected e, const std::string& name) const {
        require(control.value == e.referenceControl,
                name + " gameplay drift: " + std::to_string(control.value));
        require(full.value == e.full, name + " effects drift: " + std::to_string(full.value));
    }
};
constexpr std::array<Expected, 45> expected = {{
    {13215661026716728395ull, 13215661026716728395ull}, // 01
    {16900466607211887141ull, 4844635111884717133ull},  // 02
    {4719821086263195509ull, 4719821086263195509ull},   // 03
    {10958138355234354996ull, 7448386435823335626ull},  // 04
    {6081888236837721232ull, 11660603547692213964ull},  // 05
    {6613090024096465911ull, 6613090024096465911ull},   // 06
    {9512360591473663127ull, 9512360591473663127ull},   // 07
    {14832895798989518819ull, 8209789699170502453ull},  // 08
    {12173779766988335548ull, 12173779766988335548ull}, // 09
    {14784170506622978109ull, 14784170506622978109ull}, // 10
    {6829961118247009141ull, 2013280044927394357ull},   // 11
    {1588981035476789199ull, 1588981035476789199ull},   // 12
    {7535339135970144598ull, 18068773273648397174ull},  // 13
    {4610584745556728881ull, 4610584745556728881ull},   // 14
    {10478270521315136187ull, 10478270521315136187ull}, // 15
    {7425328439406007384ull, 7425328439406007384ull},   // 16
    {3344227490183602701ull, 16215375910171114589ull},  // 17
    {687232621015387323ull, 687232621015387323ull},     // 18
    {2017578971735827464ull, 2017578971735827464ull},   // 19
    {206561047937255242ull, 18187107200701541206ull},   // 20
    {2208676671267626037ull, 2208676671267626037ull},   // 21
    {16870982069501069989ull, 16870982069501069989ull}, // 22
    {791466931737912175ull, 11181939225832285645ull},   // 23
    {3200429521027944133ull, 3200429521027944133ull},   // 24
    {2603208836122010239ull, 2603208836122010239ull},   // 25
    {437691086632993038ull, 437691086632993038ull},     // 26
    {10642611247879372215ull, 10642611247879372215ull}, // 27
    {13419456297438845144ull, 13419456297438845144ull}, // 28
    {11101938108221389652ull, 11101938108221389652ull}, // 29
    {3935737573697576503ull, 3935737573697576503ull},   // 30
    {6903707921007173271ull, 6903707921007173271ull},   // 31
    {17468921356511761194ull, 12869220255907220222ull}, // 32
    {2580914354298120395ull, 2580914354298120395ull},   // 33
    {12933311485120557019ull, 10987381706621665505ull}, // 34
    {9591347537512913295ull, 9591347537512913295ull},   // 35
    {13922369064714311071ull, 13922369064714311071ull}, // 36
    {15211605814105578866ull, 15211605814105578866ull}, // 37
    {9891670183780884142ull, 7424121324418251052ull},   // 38
    {10477116007977294321ull, 10477116007977294321ull}, // 39
    {15616655673053648826ull, 15616655673053648826ull}, // 40
    {8020900879996667670ull, 8020900879996667670ull},   // 41
    {6532228873543078512ull, 6532228873543078512ull},   // 42
    {2232935765871397754ull, 2232935765871397754ull},   // 43
    {13279846137203355248ull, 13279846137203355248ull}, // 44
    {14692579666890273206ull, 14692579666890273206ull}, // 45
}};
constexpr Expected replayTrace{16227515053873937596ull, 1578564179596197568ull};

void checkStages(World& w, const std::filesystem::path& data) {
    int actorCount = 0, crystalCount = 0;
    for (int level = 1; level <= 45; ++level) {
        w.r.random.seed(1);
        w.reset(level, fixture::rows(level, data));
        actorCount += static_cast<int>(w.enemies.list.size());
        crystalCount += w.r.total;
        Observation trace;
        for (int i = 0; i < 4000; ++i) {
            // Cross a complete volcano cycle and exercise the camera, shooting,
            // and movement. Keep advancing the isolated world even after death.
            const int dir = i < 400 ? -1 : (i / 145) % 4;
            w.tick(dir, i % 415 == 400, i % 450 >= 390);
            trace.record(w);
        }
        trace.check(expected[level - 1], "Stage " + std::to_string(level));
    }
    require(actorCount == 677 && crystalCount == 534, "Stage population drift");
    std::cout << "45 stage traces matched (180000 ticks)\n";
}

void replay(World& w, const std::filesystem::path& tape) {
    std::ifstream in(tape);
    require(bool(in), "Missing replay file");
    int count = 0, shots = 0, ticks = 0;
    char key = '.';
    Observation trace;
    while (in >> count >> key) {
        auto dir = std::string_view("URDLF.").find(key);
        require(count > 0 && count < 10000 && dir != std::string_view::npos, "Bad replay input");
        for (int i = 0; i < count; i++) {
            w.tick(dir < 4 ? static_cast<int>(dir) : -1, key == 'F', false);
            shots += static_cast<int>(std::count(w.sounds.begin(), w.sounds.end(), 238));
            trace.record(w);
            ++ticks;
        }
    }
    require(ticks == 6505 && shots == 8 && w.r.banked == 4 && !w.r.dead && w.r.cleared,
            "Stage 1 replay failed");
    trace.check(replayTrace, "Stage 1 replay");
    std::cout << "Stage 1 cleared after 6505 ticks, 8 shots and 4 deposits\n";
}

// XPacFireList::CheckCollisionWithEnemy (00426DC0). One collision pass
// traverses every enemy slot for each active projectile, including overlaps.
void projectileContacts() {
    int failed = 0;
    auto check = [&](bool ok, const char* message) {
        if (!ok) {
            ++failed;
            std::cerr << message << '\n';
        }
    };
    auto hits = [](const World& w) { return std::count(w.sounds.begin(), w.sounds.end(), 234); };
    auto effects = [](const World& w) {
        return std::count_if(w.particles.begin(), w.particles.end(),
                             [](const auto& p) { return p.img == 160; });
    };
    World w;
    w.reset(1, {"@-xx-"});
    w.r.shots.push_back({2.03f, 0, 1, 0, w.enemies.list[0].centre()});
    // Use overlapping models as the x86 fixture does, keeping distinct
    // reservation cells so both gate removals can be observed independently.
    w.enemies.list[1].x = 2;
    w.tick(-1, false, false);
    check(w.r.shots.empty() && w.enemies.list[0].dying && w.enemies.list[1].dying,
          "Only the first overlapping enemy was damaged");
    check(hits(w) == 2 && !w.r.blocked(2, 0) && !w.r.blocked(3, 0), "Missing second hit or gate removal");

    w.reset(1, {"@-mx-"});
    w.enemies.list[1].x = 2;
    w.r.shots.push_back({2, 0, 1, 0, w.enemies.list[0].centre()});
    w.tick(-1, false, false);
    check(w.r.shots.empty() && !w.enemies.list[0].dying && w.enemies.list[1].dying && hits(w) == 1,
          "An invulnerable target stopped traversal before the breakable target");

    w.reset(1, {"@-m-"});
    w.r.shots.push_back({2, 0, 1, 0, w.enemies.list[0].centre()});
    w.tick(-1, false, false);
    check(w.r.shots.empty() && !w.enemies.list[0].dying && hits(w) == 0 && effects(w) == 0,
          "Invulnerable contact should consume the shot silently");

    w.reset(1, {"@-1-"});
    w.r.shots.push_back({1.45f, 0, 1, 0, 0.5f});
    w.tick(-1, false, false);
    check(w.r.shots.empty() && hits(w) == 0 && effects(w) == 0, "Wall impact emitted an enemy hit");

    w.reset(1, {"@-b-"});
    const float centre = w.enemies.list[0].centre();
    w.r.shots = {{2, 0, 1, 0, centre}, {2, 0, 0, -1, centre}, {2, 0, -1, 0, centre}};
    w.tick(-1, false, false);
    check(w.r.shots.size() == 1 && w.r.shots[0].dx == -1 && hits(w) == 2 && effects(w) > 0 &&
              w.enemies.list[0].dying && w.enemies.list[0].face == 2,
          "Shield, hit effects or dying enemy skip order changed");

    w.reset(1, {"@-x-"});
    w.r.shots.push_back({2, 0, 1, 0, w.enemies.list[0].centre() + 1});
    w.tick(-1, false, false);
    check(w.r.shots.size() == 1 && !w.enemies.list[0].dying && !hits(w), "Ignored vertical separation");
    w.reset(1, {"@-----"});
    w.r.shots = {{2, 0, 1, 0, .5f, 0}, {3, 0, 1, 0, .5f, 2}};
    w.r.energy = 1000;
    w.tick(-1, true, false);
    check(w.r.shots.size() == 3 && w.r.shots[0].slot == 0 && w.r.shots[1].slot == 1 &&
              w.r.shots[2].slot == 2 && w.r.shots[1].dy == -1,
          "New projectiles must reuse the first empty slot");
    require(failed == 0, "XPacFire contact regression");
}

void synthetic() {
    World a, b;
    a.r.random.seed(1);
    b.r.random.seed(1);
    const std::vector<std::string> rows = {"@---", "----", "----", "---e"};
    a.reset(1, rows);
    b.reset(1, rows);
    Trace isolated, interleaved;
    for (int i = 0; i < 500; ++i) {
        a.tick(-1, false, false);
        isolated.record(a);
    }
    for (int i = 0; i < 500; ++i) {
        a.tick(-1, false, false);
        b.tick(-1, false, false);
        interleaved.record(b);
    }
    require(isolated.value == interleaved.value, "Concurrent worlds shared state");
    const auto seed = a.r.random.state();
    a.r.energy = 717;
    a.reset(2, {"@---"}, true);
    require(a.r.energy == 717 && a.r.random.state() == seed, "Advancing reset energy or random stream");
    a.reset(2, {"@---"});
    require(a.r.energy == 0 && a.r.random.state() == seed, "Restart kept old energy or reseeded the session");
    a.tick(1, false, true);
    require(a.turn == 60 && a.yaw == 0, "Camera moved on the command tick");
    for (int i = 0; i < 60; ++i)
        a.tick(-1, false, false);
    require(a.view == 3 && !a.turn && a.yaw == 270, "Quarter turn timing changed");
    a.tick(2, false, false);
    require(a.r.cellX == 1 && a.r.cellY == 0, "Camera-relative movement changed");

    // A cannon's launch height uses the lowest local Z of its model. Supply
    // deliberately different fake bounds, without a renderer or any assets.
    struct Point {
        float z;
    };
    const std::map<int, std::vector<Point>> fake = {
        {166, {{.25f}, {-.5f}, {-.3f}}}, {172, {{-.125f}}}, {176, {{-.25f}}}};
    a.setModelBounds(fake);
    a.reset(1, {"@----A--E--V"});
    auto launch = [&](int tick, char type, float y) {
        while (a.elapsed < tick)
            a.tick(-1, false, false);
        const auto found = std::find_if(a.shots.begin(), a.shots.end(),
                                        [=](const auto& s) { return s.kind == type && s.age == 0; });
        require(found != a.shots.end() && found->y == y, "Wrong launch timing or height");
    };
    launch(200, 'A', 3 + 80 * .5f + 10);
    launch(450, 'E', 3 + 80 * .125f);
    launch(1500, 'V', 2 + 135 * .25f);
    std::cout << "Session isolation, energy, camera and weapon bounds passed\n";
}

} // namespace

int main(int argc, char** argv) try {
    synthetic();
    projectileContacts();
    if (argc == 1)
        return 0;
    if (argc != 3)
        throw std::runtime_error("Usage: simulation <HopmonData> <level01.txt>");
    const auto data = std::filesystem::path(argv[1]);
    World w;
    w.setModelBounds(models(data));
    checkStages(w, data);
    w.r.random.seed(1);
    w.reset(1, fixture::rows(1, data));
    replay(w, argv[2]);
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
