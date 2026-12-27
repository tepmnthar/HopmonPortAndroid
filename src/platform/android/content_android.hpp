#pragma once
#include "assets/content_file.hpp"
#include <SDL3/SDL.h>
#include <jni.h>
#include <memory>

namespace content {

inline std::filesystem::path defaultRoot() {
    const char* path = SDL_GetAndroidInternalStoragePath();
    if (!path || !*path)
        throw std::runtime_error("Android internal storage is unavailable.");
    return std::filesystem::u8path(path);
}

inline Bytes loadSelection(const std::string& uri) {
    constexpr std::size_t limit = zipSize;
    if (uri.empty() || uri.find('\0') != std::string::npos)
        throw std::runtime_error("Invalid file selection.");
    if (uri.front() == '/')
        return file_detail::load(std::filesystem::u8path(uri), limit);
    if (uri.compare(0, 10, "content://") != 0)
        throw std::runtime_error("Select the original ZIP with the Android file picker.");

    // SDL opens SAF documents through ContentResolver. Some providers give
    // us a pipe with no size or seek support. Probe one byte past the limit.
    std::unique_ptr<SDL_IOStream, decltype(&SDL_CloseIO)> stream(SDL_IOFromFile(uri.c_str(), "rb"),
                                                                 &SDL_CloseIO);
    if (!stream)
        throw std::runtime_error(SDL_GetError());
    Bytes bytes(limit + 1);
    std::size_t used = 0;
    while (used <= limit) {
        auto count = SDL_ReadIO(stream.get(), bytes.data() + used, bytes.size() - used);
        if (!count) {
            if (SDL_GetIOStatus(stream.get()) != SDL_IO_STATUS_EOF)
                throw std::runtime_error("Could not read the Android document.");
            break;
        }
        used += count;
    }
    if (!used || used > limit)
        throw std::runtime_error("Selected ZIP is empty or too large.");
    bytes.resize(used);
    return bytes;
}

namespace android_digest {
// The settings process imports files before an SDL activity exists.
inline thread_local JNIEnv* importEnv = nullptr;
inline void check(JNIEnv* env, bool ok = true) {
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        ok = false;
    }
    if (!ok)
        throw std::runtime_error("Android MessageDigest failed.");
}

inline std::string digest(const Bytes& bytes, const char* algorithm, jsize length) {
    auto* env = importEnv ? importEnv : static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv());
    if (!env)
        throw std::runtime_error("Android JNI environment unavailable.");
    check(env, env->PushLocalFrame(12) == JNI_OK);
    struct Frame {
        JNIEnv* env;
        ~Frame() { env->PopLocalFrame(nullptr); }
    } frame{env};

    jclass cls = env->FindClass("java/security/MessageDigest");
    check(env, cls != nullptr);
    auto create =
        env->GetStaticMethodID(cls, "getInstance", "(Ljava/lang/String;)Ljava/security/MessageDigest;");
    check(env, create != nullptr);
    auto update = env->GetMethodID(cls, "update", "([BII)V");
    check(env, update != nullptr);
    auto finish = env->GetMethodID(cls, "digest", "()[B");
    check(env, finish != nullptr);
    jstring name = env->NewStringUTF(algorithm);
    check(env, name != nullptr);
    jobject md = env->CallStaticObjectMethod(cls, create, name);
    check(env, md != nullptr);

    constexpr jsize chunkSize = 64 * 1024;
    auto chunk = env->NewByteArray(chunkSize);
    check(env, chunk != nullptr);
    for (std::size_t pos = 0; pos < bytes.size();) {
        auto remaining = bytes.size() - pos;
        jsize n = remaining > std::size_t(chunkSize) ? chunkSize : jsize(remaining);
        env->SetByteArrayRegion(chunk, 0, n, reinterpret_cast<const jbyte*>(bytes.data() + pos));
        check(env);
        env->CallVoidMethod(md, update, chunk, jint(0), n);
        check(env);
        pos += n;
    }
    auto result = static_cast<jbyteArray>(env->CallObjectMethod(md, finish));
    check(env, result != nullptr);
    check(env, env->GetArrayLength(result) == length);
    Bytes raw(length);
    env->GetByteArrayRegion(result, 0, length, reinterpret_cast<jbyte*>(raw.data()));
    check(env);
    constexpr char hex[] = "0123456789abcdef";
    std::string out;
    out.reserve(2 * length);
    for (auto b : raw) {
        out.push_back(hex[b >> 4]);
        out.push_back(hex[b & 15]);
    }
    return out;
}
} // namespace android_digest

inline std::string sha1(const Bytes& bytes) {
    return android_digest::digest(bytes, "SHA-1", 20);
}
inline std::string sha256(const Bytes& bytes) {
    return android_digest::digest(bytes, "SHA-256", 32);
}
} // namespace content
