#include "Audio.hpp"
#include "assets/content.hpp"
#include "platform/android/AndroidBridge.hpp"
#include <filesystem>
#include <string>
#ifdef _WIN32
#include <windows.h>
#include <mmsystem.h>
#endif

// The MIDI files in the supplied release are separate from its WAVE resources.

void Audio::init(bool disabled) {
    if (disabled || !SDL_InitSubSystem(SDL_INIT_AUDIO))
        return;
    device = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, nullptr);
    if (!device)
        return;
    for (const auto& [id, bytes] : content::game.waves) {
        if (bytes.empty())
            continue;
        SDL_AudioSpec spec;
        Uint8* data = nullptr;
        Uint32 len = 0;
        auto* source = SDL_IOFromConstMem(bytes.data(), bytes.size());
        if (!source || !SDL_LoadWAV_IO(source, true, &spec, &data, &len))
            continue;
        auto& s = bank[id];
        s.stream = SDL_CreateAudioStream(&spec, nullptr);
        if (s.stream && SDL_BindAudioStream(device, s.stream)) {
            s.data.assign(data, data + len);
            SDL_SetAudioStreamGain(s.stream, .65f);
        }
        SDL_free(data);
    }
    resume();
}

void Audio::play(int id) {
    if (muted || !bank.count(id))
        return;
    auto& s = bank.at(id);
    if (!s.stream || s.data.empty())
        return;
    SDL_ClearAudioStream(s.stream);
    SDL_PutAudioStreamData(s.stream, s.data.data(), int(s.data.size()));
    SDL_FlushAudioStream(s.stream);
}

void Audio::track(int id) {
#ifdef __ANDROID__
    if (music != id)
        mobile::activity.playMusic(id);
#else
    if (!device || music == id)
        return;
#ifdef _WIN32
    if (music >= 0)
        mciSendStringW(L"close hop_music", nullptr, 0, nullptr);
    if (id >= 0 && id < 4 && !muted) {
        const auto file =
            std::filesystem::absolute(content::dataRoot / (L"Music0" + std::to_wstring(id + 1) + L".mid"));
        std::wstring path = L"open \"" + file.wstring() + L"\" type sequencer alias hop_music";
        if (!mciSendStringW(path.c_str(), nullptr, 0, nullptr))
            mciSendStringW(L"play hop_music from 0", nullptr, 0, nullptr);
    }
#endif
#endif
    music = id;
}

void Audio::loop() {
#ifdef _WIN32
    wchar_t mode[32] = {};
    if (music >= 0 && !muted && !mciSendStringW(L"status hop_music mode", mode, 32, nullptr) &&
        std::wstring(mode) == L"stopped")
        mciSendStringW(L"play hop_music from 0", nullptr, 0, nullptr);
#endif
}

void Audio::toggle() {
    int prev = music;
    track(-1);
    muted = !muted;
    track(prev);
}

Audio::~Audio() {
    track(-1);
    for (auto& kv : bank)
        if (kv.second.stream)
            SDL_DestroyAudioStream(kv.second.stream);
    if (device)
        SDL_CloseAudioDevice(device);
}

void Audio::pause() {
    if (device)
        SDL_PauseAudioDevice(device);
    for (auto& item : bank) {
        if (item.second.stream)
            SDL_ClearAudioStream(item.second.stream);
    }
}

void Audio::resume() {
    if (device)
        SDL_ResumeAudioDevice(device);
}
