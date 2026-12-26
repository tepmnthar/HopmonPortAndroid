#pragma once
#include "assets/content_file.hpp"
#include <SDL3/SDL.h>
#include <windows.h>
#include <bcrypt.h>
#pragma comment(lib, "bcrypt.lib")

namespace content {
inline std::filesystem::path defaultRoot() {
    const char* p = SDL_GetBasePath();
    if (!p)
        throw std::runtime_error(SDL_GetError());
    return std::filesystem::u8path(p);
}
inline Bytes loadSelection(const std::string& path) {
    return file_detail::load(std::filesystem::u8path(path), zipSize);
}
inline std::string digest(const Bytes& input, LPCWSTR name, ULONG length) {
    BCRYPT_ALG_HANDLE handle = nullptr;
    if (BCryptOpenAlgorithmProvider(&handle, name, nullptr, 0) < 0)
        throw std::runtime_error("Cannot open hash provider");
    UCHAR bytes[32]{};
    const auto rc =
        BCryptHash(handle, nullptr, 0, const_cast<PUCHAR>(input.data()), ULONG(input.size()), bytes, length);
    BCryptCloseAlgorithmProvider(handle, 0);
    if (rc < 0)
        throw std::runtime_error("File digest failed");
    std::string value;
    constexpr char hex[] = "0123456789abcdef";
    for (ULONG i = 0; i < length; ++i) {
        value.push_back(hex[bytes[i] >> 4]);
        value.push_back(hex[bytes[i] & 15]);
    }
    return value;
}
inline std::string sha1(const Bytes& input) {
    return digest(input, BCRYPT_SHA1_ALGORITHM, 20);
}
inline std::string sha256(const Bytes& input) {
    return digest(input, BCRYPT_SHA256_ALGORITHM, 32);
}
} // namespace content
