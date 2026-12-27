#pragma once

#include <array>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cerrno>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace content {

struct Vertex {
    float x, y, z, nx, ny, nz, r, g, b, a, er, eg, eb;
};

namespace detail {
// Hopmon's text .x resources are single, named meshes with per-face materials.
// Keep position and normal indices separate until emitting the triangle list.
class XReader {
    std::string_view text;
    static constexpr std::string_view separators = " \r\n\t;,";

  public:
    explicit XReader(std::string_view s) : text(s) {}

    void skip() {
        const auto i = text.find_first_not_of(separators);
        text.remove_prefix(i == text.npos ? text.size() : i);
    }

    void expect(std::string_view s) {
        skip();
        if (text.substr(0, s.size()) != s)
            throw std::runtime_error("Unexpected token in Hopmon mesh");
        text.remove_prefix(s.size());
    }

    void namedBlock(std::string_view type) {
        expect(type);
        skip();
        auto n = text.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_0123456789");
        if (!n || n == text.npos)
            throw std::runtime_error("Missing mesh or material name");
        text.remove_prefix(n);
        expect("{");
    }

    template <class T> T number() {
        skip();
        if (text.empty())
            throw std::runtime_error("Truncated Hopmon mesh");
        T out{};
        const char* end = text.data() + text.size();
        auto result = std::from_chars(text.data(), end, out);
        if (result.ec != std::errc{} ||
            (result.ptr != end && separators.find(*result.ptr) == text.npos && *result.ptr != '}'))
            throw std::runtime_error("Bad number in Hopmon mesh");
        text.remove_prefix(static_cast<std::size_t>(result.ptr - text.data()));
        return out;
    }

    float scalar() {
        // Read to double first, matching the offline reference converter.
#if defined(__ANDROID__) || defined(HOPMON_TEST_NDK_DECODER)
        // NDK r28 libc++ has integer from_chars only. Keep strtod bounded by
        // copying just this token, never the remaining non-terminated view.
        skip();
        const auto n = text.find_first_of(" \r\n\t;,}");
        char token[80];
        if (!n || n >= sizeof(token))
            throw std::runtime_error("Bad mesh scalar");
        std::memcpy(token, text.data(), n);
        token[n] = '\0';
        char* end = nullptr;
        errno = 0;
        const auto f = static_cast<float>(std::strtod(token, &end));
        if (end != token + n || errno == ERANGE)
            throw std::runtime_error("Bad number in Hopmon mesh");
        text.remove_prefix(n);
#else
        const auto f = static_cast<float>(number<double>());
#endif
        if (!std::isfinite(f))
            throw std::runtime_error("Non-finite mesh value");
        return f;
    }

    unsigned count() {
        const auto n = number<unsigned>();
        if (!n || n > text.size())
            throw std::runtime_error("Invalid mesh count");
        return n;
    }

    unsigned index(std::size_t limit) {
        const auto i = number<unsigned>();
        if (i >= limit)
            throw std::runtime_error("Mesh index out of bounds");
        return i;
    }

    void finish() {
        skip();
        if (!text.empty())
            throw std::runtime_error("Unexpected trailing mesh data");
    }
};

struct MeshPart {
    std::vector<std::array<float, 3>> vectors;
    std::vector<std::vector<unsigned>> faces;

    explicit MeshPart(XReader& reader) {
        vectors.resize(reader.count());
        for (auto& point : vectors)
            for (float& value : point)
                value = reader.scalar();
        faces.resize(reader.count());
        for (auto& face : faces) {
            face.resize(reader.count());
            if (face.size() < 3)
                throw std::runtime_error("Invalid mesh polygon");
            for (auto& i : face)
                i = reader.index(vectors.size());
        }
    }
};
} // namespace detail

inline std::vector<Vertex> decodeMesh(std::string_view raw) {
    // Largest shipped .x file is under 40 KiB. Bound work on damaged input.
    if (raw.size() > 1024 * 1024)
        throw std::runtime_error("Oversized Hopmon mesh");
    detail::XReader in(raw);
    in.expect("xof 0303txt 0032");
    in.expect("Header");
    in.expect("{");
    in.expect("1");
    in.expect("0");
    in.expect("1");
    in.expect("}");
    in.namedBlock("Mesh");
    const detail::MeshPart positions(in);
    in.expect("MeshNormals");
    in.expect("{");
    const detail::MeshPart normals(in);
    in.expect("}");
    in.expect("MeshMaterialList");
    in.expect("{");
    const unsigned materialCount = in.count();
    const unsigned faceCount = in.count();
    if (positions.faces.size() != faceCount || normals.faces.size() != faceCount)
        throw std::runtime_error("Mismatched Hopmon face counts");
    std::vector<unsigned> ids(faceCount);
    for (auto& id : ids)
        id = in.index(materialCount);
    std::vector<std::array<float, 11>> materials(materialCount);
    for (auto& mat : materials) {
        in.namedBlock("Material");
        for (float& component : mat)
            component = in.scalar();
        in.expect("}");
    }
    in.expect("}");
    in.expect("}");
    in.finish();

    std::vector<Vertex> result;
    result.reserve(faceCount * 3);
    for (unsigned i = 0; i < faceCount; ++i) {
        const auto& face = positions.faces[i];
        const auto& normalFace = normals.faces[i];
        if (face.size() != normalFace.size())
            throw std::runtime_error("Mismatched polygon sizes");
        // [0..3] diffuse RGBA, [4..7] power and specular RGB, [8..10] emission.
        const auto& m = materials[ids[i]];
        auto emit = [&](std::size_t j) {
            const auto& p = positions.vectors[face[j]];
            const auto& n = normals.vectors[normalFace[j]];
            result.push_back({p[0], p[1], p[2], n[0], n[1], n[2], m[0], m[1], m[2], m[3], m[8], m[9], m[10]});
        };
        for (std::size_t j = 2; j < face.size(); ++j) {
            emit(0);
            emit(j - 1);
            emit(j);
        }
    }
    return result;
}

// A PE RT_BITMAP starts at BITMAPINFOHEADER. Supply only the missing 14-byte
// file header and preserve the original palette, scan lines and padding.
inline std::vector<unsigned char> decodeBitmap(std::string_view raw) {
    if (raw.size() < 40 || raw.size() > 64 * 1024 * 1024)
        throw std::runtime_error("Invalid Hopmon bitmap size");
    const auto* bytes = reinterpret_cast<const unsigned char*>(raw.data());
    auto u16 = [&](int pos) -> std::uint32_t { return bytes[pos] | (std::uint32_t(bytes[pos + 1]) << 8); };
    auto u32 = [&](int pos) { return u16(pos) | (u16(pos + 2) << 16); };
    const auto width = u32(4), height = u32(8), bits = u16(14);
    if (u32(0) != 40 || u16(12) != 1 || u32(16) != 0 || !width || !height || width > 65535 ||
        height > 65535 || (bits != 4 && bits != 8 && bits != 24))
        throw std::runtime_error("Unsupported Hopmon bitmap header");
    const auto paletteLimit = bits <= 8 ? 1u << bits : 0u;
    const auto palette = u32(32) ? u32(32) : paletteLimit;
    if (palette > paletteLimit)
        throw std::runtime_error("Invalid bitmap palette size");
    const auto offset = 40 + 4 * palette;
    const std::uint64_t stride = (width * bits + 31) / 32 * 4;
    const auto size = offset + stride * height;
    if (raw.size() != size && raw.size() != size + 2)
        throw std::runtime_error("Incorrect Hopmon bitmap length");

    std::vector<unsigned char> bmp(14, 0);
    bmp.reserve(raw.size() + 14);
    bmp[0] = 'B';
    bmp[1] = 'M';
    auto put32 = [&](int pos, std::uint32_t value) {
        for (int i = 0; i < 4; ++i)
            bmp[pos + i] = static_cast<unsigned char>(value >> (8 * i));
    };
    put32(2, static_cast<std::uint32_t>(raw.size() + 14));
    put32(10, offset + 14);
    bmp.insert(bmp.end(), bytes, bytes + raw.size());
    return bmp;
}

// Hopmon 2.0 GetMapResId maps stage numbers to the original PE resource IDs.
inline int mapId(int level) {
    if (level < 1 || level > 45)
        throw std::out_of_range("Stage must be in 1..45");
    if (level == 1)
        return 284;
    if (level <= 8)
        return 275 + level;
    if (level == 9)
        return 276;
    if (level <= 15)
        return 255 + level;
    return 269 + level;
}

inline std::vector<std::string> decodeMap(std::string_view raw) {
    std::vector<std::string> rows;
    while (!raw.empty() && raw.front() != '_') {
        auto end = raw.find('\n');
        auto row = raw.substr(0, end);
        if (!row.empty() && row.back() == '\r')
            row.remove_suffix(1);
        if (row.empty() || (!rows.empty() && row.size() != rows.front().size()))
            throw std::runtime_error("Invalid map dimensions");
        rows.emplace_back(row);
        if (end == std::string_view::npos)
            break;
        raw.remove_prefix(end + 1);
    }
    if (rows.empty())
        throw std::runtime_error("Empty map");
    return rows;
}
} // namespace content
