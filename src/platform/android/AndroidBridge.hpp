#pragma once
#ifdef __ANDROID__

#include <jni.h>
#include <string>

namespace mobile {

// The SDL thread owns the bridge for the lifetime of SDL_main.
class Activity {
  public:
    void init();
    void close();
    void refreshControls();
    bool effects();
    std::string displayMode();
    int touchState(int padMode);
    int action();
    void showPause();
    void showFps(int value);
    void playMusic(int id) noexcept;
    void dataError(const char* message);

    bool fireB = false;
    bool touchEnabled = false;

  private:
    void check();
    JNIEnv* env = nullptr;
    jobject instance = nullptr;
    jmethodID mode{}, fire{}, sound{}, track{}, fps{}, pause{}, touch{}, enabled{}, poll{}, error{};
};

extern Activity activity;
} // namespace mobile
#endif
