#include "platform/SaveGame.hpp"
#include <atomic>
#include <chrono>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <thread>
#include <vector>

namespace {
namespace fs = std::filesystem;
using hop::SaveGame;

void check(bool ok, const std::string& message) {
    if (!ok)
        throw std::runtime_error(message);
}

struct Scratch {
    fs::path dir;
    Scratch() {
        auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        dir = fs::current_path() / ("save-test-" + std::to_string(stamp));
        check(fs::create_directory(dir), "Could not create test profile");
    }
    ~Scratch() {
        std::error_code ignored;
        fs::remove_all(dir, ignored);
    }
};

std::string bytes(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    check(bool(in), "Missing test record");
    return std::string(std::istreambuf_iterator<char>(in), {});
}

void expect(SaveGame& save, int expected, int selected) {
    int unlocked = 0, level = 0;
    check(save.load(unlocked, level), save.error());
    check(unlocked == expected && level == selected, "Incorrect loaded progress");
}

void recovery() {
    Scratch temp;
    const auto path = temp.dir / "progress.txt";
    const auto backup = temp.dir / "progress.bak";
    const auto stage = temp.dir / "progress.txt.tmp";
    SaveGame game(temp.dir);
    expect(game, 1, 1);
    check(!fs::exists(path), "Loading created a progress file");
    std::ofstream(path, std::ios::binary) << "12 4\r\n";
    expect(game, 12, 4);
    int unlocked = 13;
    check(game.store(unlocked, 13), game.error());
    check(bytes(path) == "13 13\n" && bytes(backup) == bytes(path), "Record format or mirror");

    // An interrupted write must not appear as a successful unlock.
    std::ofstream(stage) << "45 45\n";
    expect(game, 13, 13);
    std::ofstream(path) << "13 ";
    expect(game, 13, 13);
    check(game.store(unlocked, 5), game.error());
    check(bytes(temp.dir / "progress.txt.damaged.1") == "13 ", "Lost damaged record");
    check(!fs::exists(stage), "Stale pending file was reused");

    std::ofstream(path) << "46 1";
    std::ofstream(backup) << "13 5 partial";
    int a = 17, b = 11;
    check(!game.load(a, b) && !game.error().empty(), "Silently accepted damaged records");
    check(a == 17 && b == 11, "Replaced in-memory progress on load failure");
    check(game.store(a, b), game.error());
    check(bytes(temp.dir / "progress.txt.damaged.2") == "46 1" &&
              bytes(temp.dir / "progress.bak.damaged.1") == "13 5 partial",
          "Lost recovery copies");
    fs::remove(path);
    expect(game, 17, 11);
}

void failures() {
    Scratch temp;
    SaveGame save(temp.dir);
    int unlocked = 12;
    check(save.store(unlocked, 7), save.error());
    check(!save.store(unlocked, 13) && !save.error().empty(), "Accepted a locked stage");
    fs::create_directory(temp.dir / "progress.txt.tmp");
    check(!save.store(unlocked, 4) && !save.error().empty(), "Ignored staging failure");
    expect(save, 12, 7);
    check(save.error().empty(), "Stale error after successful read");
    SaveGame missing;
    check(!missing.store(unlocked, 1) && !missing.error().empty(), "Missing directory ignored");
}

void multipleSessions() {
    Scratch temp;
    SaveGame first(temp.dir), second(temp.dir);
    int old = 12, newer = 13;
    check(first.store(newer, 13), first.error());
    check(second.store(old, 3), second.error());
    check(old == 13, "A stale session lost an unlocked stage");
    expect(first, 13, 3);

    std::atomic<bool> start{false}, failed{false};
    std::vector<std::thread> writers;
    for (int i = 0; i < 8; ++i) {
        writers.emplace_back([&, i] {
            SaveGame instance(temp.dir);
            while (!start.load())
                std::this_thread::yield();
            for (int j = 0; j < 4; ++j) {
                int highest = 14 + 4 * i + j;
                if (!instance.store(highest, i + 1))
                    failed = true;
            }
        });
    }
    start = true;
    for (auto& thread : writers)
        thread.join();
    check(!failed, "Concurrent writes failed");
    int a = 0, b = 0;
    check(first.load(a, b) && a == 45 && b >= 1 && b <= 8, "Concurrent unlock lost");
    check(bytes(temp.dir / "progress.txt") == bytes(temp.dir / "progress.bak"), "Torn backup");
}
} // namespace

int main() try {
    recovery();
    failures();
    multipleSessions();
    std::cout << "Save format, backup, recovery, I/O errors and parallel sessions passed\n";
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
