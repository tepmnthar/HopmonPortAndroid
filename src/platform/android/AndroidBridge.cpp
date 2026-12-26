#include "AndroidBridge.hpp"
#include "content_android.hpp"
#include <SDL3/SDL.h>
#include <stdexcept>

// Called on a worker in the settings process. Only the private, bounded ZIP copy
// is passed here. Installation verifies the archive and all resources before commit.
extern "C" JNIEXPORT jstring JNICALL Java_org_hopmon_port_SettingsActivity_importZip(JNIEnv* env, jclass,
                                                                                     jstring path) {
    if (!path)
        return env->NewStringUTF("Missing ZIP");
    const char* raw = env->GetStringUTFChars(path, nullptr);
    if (!raw)
        return nullptr;
    struct ImportScope {
        JNIEnv* env;
        jstring path;
        const char* raw;
        ~ImportScope() {
            content::android_digest::importEnv = nullptr;
            env->ReleaseStringUTFChars(path, raw);
        }
    } scope{env, path, raw};
    try {
        content::android_digest::importEnv = env;
        auto file = std::filesystem::u8path(raw);
        if (!file.is_absolute())
            throw std::runtime_error("Invalid private ZIP path");
        content::storage::install(file.parent_path() / "HopmonData", content::loadSelection(raw));
        return env->NewStringUTF("");
    } catch (const std::exception& e) {
        SDL_Log("Hopmon import: %s", e.what());
        return env->NewStringUTF(e.what());
    }
}

namespace mobile {
Activity activity;

void Activity::check() {
    if (env->ExceptionCheck()) {
        env->ExceptionDescribe();
        env->ExceptionClear();
        throw std::runtime_error("Android activity call failed");
    }
}

void Activity::init() {
    env = static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv());
    instance = static_cast<jobject>(SDL_GetAndroidActivity());
    if (!env || !instance)
        throw std::runtime_error("Missing SDL Android activity");
    auto cls = env->GetObjectClass(instance);
    auto get = [&](const char* name, const char* sig) {
        auto id = env->GetMethodID(cls, name, sig);
        check();
        return id;
    };
    mode = get("displayMode", "()Ljava/lang/String;");
    fire = get("fireB", "()Z");
    sound = get("soundEnabled", "()Z");
    track = get("playMusic", "(I)V");
    fps = get("showFps", "(I)V");
    pause = get("showPause", "()V");
    touch = get("touchState", "(I)I");
    enabled = get("touchEnabled", "()Z");
    poll = get("pollAction", "()I");
    error = get("dataError", "(Ljava/lang/String;)V");
    env->DeleteLocalRef(cls);
}

void Activity::close() {
    if (instance)
        env->DeleteLocalRef(instance);
    instance = nullptr;
    env = nullptr;
}

void Activity::refreshControls() {
    fireB = env->CallBooleanMethod(instance, fire);
    check();
    touchEnabled = env->CallBooleanMethod(instance, enabled);
    check();
}

bool Activity::effects() {
    bool on = env->CallBooleanMethod(instance, sound);
    check();
    return on;
}

std::string Activity::displayMode() {
    auto s = static_cast<jstring>(env->CallObjectMethod(instance, mode));
    check();
    if (!s)
        return "auto";
    auto raw = env->GetStringUTFChars(s, nullptr);
    check();
    std::string value(raw);
    env->ReleaseStringUTFChars(s, raw);
    env->DeleteLocalRef(s);
    return value;
}

int Activity::touchState(int padMode) {
    int n = env->CallIntMethod(instance, touch, jint(padMode));
    check();
    return n;
}

int Activity::action() {
    int n = env->CallIntMethod(instance, poll);
    check();
    return n;
}

void Activity::showPause() {
    env->CallVoidMethod(instance, pause);
    check();
}

void Activity::showFps(int value) {
    env->CallVoidMethod(instance, fps, value);
    check();
}

void Activity::playMusic(int id) noexcept {
    if (!instance)
        return;
    env->CallVoidMethod(instance, track, id);
    if (env->ExceptionCheck()) {
        env->ExceptionDescribe();
        env->ExceptionClear();
    }
}

void Activity::dataError(const char* message) {
    auto s = env->NewStringUTF(message);
    check();
    env->CallVoidMethod(instance, error, s);
    env->DeleteLocalRef(s);
    check();
}

} // namespace mobile
