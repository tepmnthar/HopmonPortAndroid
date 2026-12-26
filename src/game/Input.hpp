#pragma once
namespace hop {
struct Keys {
    bool dir[4]{}, ok = false, fire = false, cam = false, cancel = false;
    enum Source : unsigned { LeftShift = 1, RightShift = 2, Z = 4, Controller = 8, Touch = 16 };
    unsigned fireSources = 0;
    int direction() const;
    void merge(const Keys& other);
};

// Capture the physical controls held at the transition, never the simulation clock.
// A release re-arms only that control. Touch and newly pressed controls stay usable.
class ReleaseGate {
    Keys blocked{};

  public:
    void capture(Keys held) { blocked = held; }
    Keys filter(Keys held);
};

enum class PadMode { Hidden = 0, Play = 1, Menu = 2 };
class TouchInput {
    int down = 0, blocked = 0;

  public:
    void clear();
    bool read(Keys& keys, PadMode mode, int snapshot);
};
} // namespace hop
