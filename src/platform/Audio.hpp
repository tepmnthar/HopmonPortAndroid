#pragma once

#include <SDL3/SDL.h>
#include <cstddef>
#include <map>
#include <vector>

struct Audio {
    Audio() = default;
    ~Audio();
    Audio(const Audio&) = delete;
    Audio& operator=(const Audio&) = delete;

    void init(bool disabled);
    void play(int id);
    void track(int id);
    void loop();
    void toggle();
    void pause();
    void resume();

    bool muted = false;
    std::size_t sampleCount() const { return bank.size(); }

  private:
    struct Sample {
        SDL_AudioStream* stream{};
        std::vector<Uint8> data;
    };
    std::map<int, Sample> bank;

    SDL_AudioDeviceID device{};
    int music = -1;
};
