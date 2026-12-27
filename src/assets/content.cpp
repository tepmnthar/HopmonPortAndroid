#include "content.hpp"
#include "content_file.hpp"
#include <chrono>
#include <utility>
#if defined(__ANDROID__)
#include "platform/android/content_android.hpp"
#elif defined(_WIN32)
#include "platform/windows/content_windows.hpp"
#else
#error Supply a platform storage root, file reader and digest provider for this target
#endif

namespace content {
fs::path dataRoot;
GameData game;

fs::path platformRoot() {
    return defaultRoot();
}

namespace storage {
enum Kind { Image, Model, Map, Sound, Music };
struct Entry {
    Kind kind;
    int id;
    size_t offset, length;
};
#include "resource_index.inc"
static_assert(std::size(entries) == 136);
static std::string name(const Entry& item) {
    auto id = std::to_string(item.id);
    switch (item.kind) {
    case Image:
        return id + ".dib";
    case Model:
        return id + ".x";
    case Sound:
        return id + ".wav";
    case Map:
        return id + ".map";
    case Music:
        return "Music0" + id + ".mid";
    }
    throw std::runtime_error("Unknown resource type");
}
static Bytes gather(const InputFiles& files) {
    Bytes data;
    data.reserve(3u << 20);
    for (const auto& item : entries) {
        const auto& src = item.kind == Music ? files.music.at(item.id - 1) : files.exe;
        if (item.offset > src.size() || item.length > src.size() - item.offset)
            throw std::runtime_error("Missing game data");
        auto first = src.begin() + item.offset;
        data.insert(data.end(), first, first + item.length);
    }
    if (sha256(data) != dataHash)
        throw std::runtime_error("Game file integrity check failed");
    return data;
}
static Bytes read(const fs::path& root) {
    if (!fs::is_directory(fs::symlink_status(root)))
        throw std::runtime_error("Missing game data folder");
    Bytes data;
    data.reserve(3u << 20);
    for (const auto& item : entries) {
        auto part = file_detail::load(root / name(item), item.length);
        if (part.size() != item.length)
            throw std::runtime_error("Truncated game data");
        data.insert(data.end(), part.begin(), part.end());
    }
    if (sha256(data) != dataHash)
        throw std::runtime_error("Game data damaged. Import the original ZIP again.");
    return data;
}
static GameData decode(const Bytes& data) {
    GameData result;
    std::map<int, std::string_view> maps;
    size_t offset = 0;
    for (const auto& item : entries) {
        std::string_view raw(reinterpret_cast<const char*>(data.data() + offset), item.length);
        offset += item.length;
        switch (item.kind) {
        case Image:
            result.bitmaps.emplace(item.id, decodeBitmap(raw));
            break;
        case Sound:
            result.waves.emplace(item.id, Bytes(raw.begin(), raw.end()));
            break;
        case Model:
            result.meshes.emplace(item.id, decodeMesh(raw));
            break;
        case Map:
            maps.emplace(item.id, raw);
            break;
        case Music:
            break; // The MIDI backend streams the checked local files.
        }
    }
    for (int level = 1; level <= 45; ++level)
        result.levels[level] = decodeMap(maps.at(mapId(level)));
    return result;
}
void install(const fs::path& root, const Bytes& zip) {
    // Check the exact same byte buffer we decompress. No writes before verification.
    if (zip.size() != zipSize || sha1(zip) != zipSha1)
        throw std::runtime_error("ZIP SHA-1 mismatch. Select the unmodified Hopmon 2.0 English "
                                 "ZIP.\nExpected be9d5f02c37ff0b245b00041e3f8818902794b2f");
    const auto data = gather(readZip(zip));
    const auto tag = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    const auto staging = root.parent_path() / ("HopmonData.tmp-" + tag);
    const auto backup = root.parent_path() / ("HopmonData.damaged-" + tag);
    bool damaged = fs::exists(fs::symlink_status(root));
    if (damaged) {
        if (!fs::is_directory(fs::symlink_status(root)))
            throw std::runtime_error("Invalid game data directory");
        try {
            if (read(root) == data)
                return;
        } catch (const std::runtime_error&) { /* repair from verified archive */
        }
    }
    if (!fs::create_directory(staging))
        throw std::runtime_error("Cannot create private game data folder");
    try {
        size_t offset = 0;
        for (const auto& item : entries) {
            std::ofstream f(staging / name(item), std::ios::binary);
            f.write(reinterpret_cast<const char*>(data.data() + offset), item.length);
            f.close();
            if (!f)
                throw std::runtime_error("Cannot write game data. Use a writable application directory.");
            offset += item.length;
        }
        if (read(staging) != data)
            throw std::runtime_error("Imported files differ from the original");
        if (damaged)
            fs::rename(root, backup);
        try {
            fs::rename(staging, root);
        } catch (...) {
            if (damaged)
                fs::rename(backup, root);
            throw;
        }
    } catch (...) {
        std::error_code ec;
        for (const auto& item : entries)
            fs::remove(staging / name(item), ec);
        fs::remove(staging, ec);
        throw;
    }
}
} // namespace storage

void open(const fs::path& base, const std::string& selected) {
    const auto root = base / "HopmonData";
    if (!selected.empty())
        storage::install(root, loadSelection(selected));
    game = storage::decode(storage::read(root));
    dataRoot = root;
}
} // namespace content
