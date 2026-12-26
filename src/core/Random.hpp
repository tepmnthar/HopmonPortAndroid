#pragma once
#include <cstdint>

namespace hop {
// The x86 release advances a single Windows CRT stream for enemies, scattered
// crystals and weapons. Own one stream per session so replays can run in parallel.
class Random {
  public:
    void seed(std::uint32_t initial) { value = initial; }
    std::uint32_t state() const { return value; }
    int next() {
        value = value * 214013u + 2531011u;
        return int((value >> 16) & 0x7fff);
    }
    // Preserve the modulo bias and one draw per decision (004136C0).
    int below(int limit) { return next() % limit; }

  private:
    std::uint32_t value = 1;
};
} // namespace hop
