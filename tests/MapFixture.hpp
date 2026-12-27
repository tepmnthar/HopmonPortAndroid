#pragma once

#include "../src/assets/content_decode.hpp"
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

namespace fixture {

inline std::vector<std::string> rows(int level, const std::filesystem::path& data) {
    if (data.empty())
        throw std::runtime_error("Pass the verified HopmonData directory");
    auto path = data / (std::to_string(content::mapId(level)) + ".map");
    std::ifstream input(path, std::ios::binary);
    if (!input)
        throw std::runtime_error("Missing map: " + path.u8string());
    return content::decodeMap(std::string{std::istreambuf_iterator<char>{input}, {}});
}

} // namespace fixture
