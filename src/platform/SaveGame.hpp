#pragma once

#include <filesystem>
#include <string>

namespace hop {

// Pass the directory returned by SDL_GetPrefPath. Each operation takes its own
// lock so two running games can share the original two-integer progress format.
class SaveGame {
  public:
    SaveGame() = default;
    explicit SaveGame(const std::filesystem::path& directory);

    // A new profile starts at 1/1. On a read error both arguments are unchanged.
    bool load(int& unlocked, int& level);
    // The last selection wins. Only the highest unlocked stage is shared.
    bool store(int& unlocked, int level);
    const std::string& error() const { return error_; }

  private:
    std::filesystem::path directory_;
    std::string error_;
};

} // namespace hop
