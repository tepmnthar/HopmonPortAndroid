#pragma once

#include "content.hpp"
#include <array>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#ifndef MINIZ_NO_ZLIB_COMPATIBLE_NAMES
#define MINIZ_NO_ZLIB_COMPATIBLE_NAMES
#endif
#include "../../third_party/miniz/miniz.h"

namespace content {
struct InputFiles {
    Bytes exe;
    std::array<Bytes, 4> music;
};

namespace file_detail {
namespace fs = std::filesystem;
constexpr std::size_t zipLimit = 64u << 20, exeLimit = 32u << 20, midiLimit = 4u << 20;
constexpr mz_uint entryLimit = 4096;
inline constexpr std::array<const char*, 5> files = {"Hopmon.exe", "Music01.mid", "Music02.mid",
                                                     "Music03.mid", "Music04.mid"};

inline std::string fold(std::string s) {
    for (char& c : s) {
        if (c >= 'A' && c <= 'Z')
            c = char(c - 'A' + 'a');
        if (c == '\\')
            c = '/';
    }
    return s;
}

inline Bytes load(const fs::path& path, std::size_t limit) {
    if (!fs::is_regular_file(fs::symlink_status(path)))
        throw std::runtime_error("Expected a regular file, not a link or directory.");
    std::ifstream stream(path, std::ios::binary | std::ios::ate);
    auto length = stream.tellg();
    if (length <= 0 || length > std::streamoff(limit))
        throw std::runtime_error("Input file is unreadable, empty or too large.");
    Bytes bytes(static_cast<std::size_t>(length));
    stream.seekg(0);
    if (!stream.read(reinterpret_cast<char*>(bytes.data()), std::streamsize(bytes.size())))
        throw std::runtime_error("Could not read the entire input file.");
    return bytes;
}

// ZIP names are used solely for matching. Never use them as filesystem paths.
inline std::string nameAt(mz_zip_archive& zip, mz_uint index) {
    auto length = mz_zip_reader_get_filename(&zip, index, nullptr, 0);
    char buf[MZ_ZIP_MAX_ARCHIVE_FILENAME_SIZE];
    if (length < 2 || length > sizeof(buf) ||
        mz_zip_reader_get_filename(&zip, index, buf, sizeof(buf)) != length)
        throw std::runtime_error("Invalid or excessively long ZIP entry name.");
    auto name = fold(std::string(buf, length - 1));
    if (name.find('\0') != name.npos || name.find(':') != name.npos)
        throw std::runtime_error("Invalid ZIP path.");
    std::string_view rest(name);
    while (!rest.empty()) {
        auto sep = rest.find('/');
        auto component = rest.substr(0, sep);
        if (component.empty() || component.back() == '.' || component.back() == ' ')
            throw std::runtime_error("Unsafe ZIP path.");
        if (sep == rest.npos)
            break;
        rest.remove_prefix(sep + 1);
    }
    return name;
}

inline Bytes extract(mz_zip_archive& zip, mz_uint index, std::size_t limit) {
    mz_zip_archive_file_stat meta{};
    if (!mz_zip_reader_file_stat(&zip, index, &meta) || meta.m_is_directory || meta.m_is_encrypted ||
        !meta.m_is_supported || !meta.m_uncomp_size || meta.m_uncomp_size > limit ||
        meta.m_comp_size > zip.m_archive_size || (meta.m_external_attr >> 28) == 0xA ||
        !mz_zip_validate_file(&zip, index, MZ_ZIP_FLAG_VALIDATE_HEADERS_ONLY))
        throw std::runtime_error("Unsupported, damaged or oversized game file in ZIP.");
    Bytes bytes(static_cast<std::size_t>(meta.m_uncomp_size));
    if (!mz_zip_reader_extract_to_mem(&zip, index, bytes.data(), bytes.size(), 0))
        throw std::runtime_error("Game file failed ZIP decompression or CRC verification.");
    return bytes;
}
} // namespace file_detail

inline InputFiles readZip(const Bytes& bytes) {
    using namespace file_detail;
    mz_zip_archive zip{};
    if (bytes.empty() || bytes.size() > zipLimit ||
        !mz_zip_reader_init_mem(&zip, bytes.data(), bytes.size(), MZ_ZIP_FLAG_DO_NOT_SORT_CENTRAL_DIRECTORY))
        throw std::runtime_error("Invalid ZIP or file exceeds 64 MiB.");
    struct Close {
        mz_zip_archive& zip;
        ~Close() { mz_zip_reader_end(&zip); }
    } close{zip};
    const auto count = mz_zip_reader_get_num_files(&zip);
    if (count > entryLimit)
        throw std::runtime_error("Too many ZIP entries.");
    std::string prefix;
    mz_uint executable = count;
    for (mz_uint i = 0; i < count; ++i) {
        const auto path = nameAt(zip, i);
        const auto start = path.find_last_of('/') + 1;
        if (path.compare(start, path.npos, "hopmon.exe") != 0)
            continue;
        if (executable != count)
            throw std::runtime_error("ZIP contains multiple Hopmon.exe files.");
        prefix = path.substr(0, start);
        executable = i;
    }
    if (executable == count)
        throw std::runtime_error("Hopmon.exe was not found in the ZIP.");
    InputFiles out;
    out.exe = extract(zip, executable, exeLimit);
    std::array<std::string, 4> tracks;
    for (std::size_t t = 0; t < tracks.size(); ++t)
        tracks[t] = prefix + fold(files[t + 1]);
    for (mz_uint i = 0; i < count; ++i) {
        const auto path = nameAt(zip, i);
        for (std::size_t t = 0; t < tracks.size(); ++t) {
            if (path != tracks[t])
                continue;
            if (!out.music[t].empty())
                throw std::runtime_error("Duplicate MIDI track in ZIP.");
            out.music[t] = extract(zip, i, midiLimit);
        }
    }
    return out;
}

} // namespace content
