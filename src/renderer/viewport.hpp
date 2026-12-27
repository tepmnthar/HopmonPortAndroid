#pragma once
#include <algorithm>
#include <charconv>
#include <stdexcept>
#include <string>

// A fixed ratio limits the output rectangle. Only Original limits render resolution.
struct Viewport {
    enum Mode { Auto, Original, Square, Classic, Wide };
    Mode mode = Classic;
    int width = 0, height = 0, x = 0, y = 0, w = 0, h = 0;
    // Extra logical space around the original UI and camera, per side.
    float padX = 0, padY = 0;

    void setMode(const std::string& s) {
        if (s == "auto")
            mode = Auto;
        else if (s == "original")
            mode = Original;
        else if (s == "1:1")
            mode = Square;
        else if (s == "4:3")
            mode = Classic;
        else if (s == "16:9")
            mode = Wide;
        else
            throw std::runtime_error("--display expects auto, original, 1:1, 4:3 or 16:9");
    }
    static void parseSize(const std::string& s, int& a, int& b) {
        auto end = s.data() + s.size();
        auto first = std::from_chars(s.data(), end, a);
        if (first.ec == std::errc{} && first.ptr != end && (*first.ptr == 'x' || *first.ptr == 'X')) {
            auto second = std::from_chars(first.ptr + 1, end, b);
            if (second.ec == std::errc{} && second.ptr == end && a > 0 && b > 0 && a <= 16384 && b <= 16384)
                return;
        }
        throw std::runtime_error("--size expects WIDTHxHEIGHT, e.g. 1280x720 (1-16384 per side)");
    }
    void layout(int pixelsX, int pixelsY) {
        width = w = pixelsX;
        height = h = pixelsY;
        int a = 4, b = 3;
        if (mode == Wide) {
            a = 16;
            b = 9;
        }
        if (mode == Square)
            a = b = 1;
        if (mode == Auto) {
            a = w;
            b = h;
        } else if (w * b > h * a)
            w = std::max(1, (h * a + b / 2) / b);
        else
            h = std::max(1, (w * b + a / 2) / a);
        x = (width - w) / 2;
        y = (height - h) / 2;
        padX = std::max(0.f, 240.f * a / b - 320.f);
        padY = std::max(0.f, 320.f * b / a - 240.f);
    }
};
