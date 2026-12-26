#pragma once
#include "content_decode.hpp"
#include <array>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace content {
namespace fs = std::filesystem;
using Bytes = std::vector<unsigned char>;
inline constexpr std::size_t zipSize = 2650145;
inline constexpr char zipSha1[] = "be9d5f02c37ff0b245b00041e3f8818902794b2f";
inline constexpr char zipName[] = "Hopmon_v2.0_Win_Preinstalled_EN.zip";
extern fs::path dataRoot;
struct GameData {
    std::map<int, Bytes> bitmaps, waves;
    std::map<int, std::vector<Vertex>> meshes;
    std::array<std::vector<std::string>, 46> levels;
};
extern GameData game;

fs::path platformRoot();
void open(const fs::path& base, const std::string& selected);
namespace storage {
void install(const fs::path& root, const Bytes& zip);
}
} // namespace content
