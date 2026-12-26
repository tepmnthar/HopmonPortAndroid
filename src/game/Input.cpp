#include "Input.hpp"

namespace hop {
int Keys::direction() const {
    for (int i = 0; i < 4; ++i)
        if (dir[i])
            return i;
    return -1;
}
void Keys::merge(const Keys& other) {
    for (int i = 0; i < 4; ++i)
        dir[i] |= other.dir[i];
    ok |= other.ok;
    fire |= other.fire;
    fireSources |= other.fireSources;
    cam |= other.cam;
    cancel |= other.cancel;
}

Keys ReleaseGate::filter(Keys held) {
    auto accept = [](bool& mask, bool pressed) {
        mask &= pressed;
        return pressed && !mask;
    };
    for (int i = 0; i < 4; ++i)
        held.dir[i] = accept(blocked.dir[i], held.dir[i]);
    held.ok = accept(blocked.ok, held.ok);
    blocked.fireSources &= held.fireSources;
    held.fireSources &= ~blocked.fireSources;
    held.fire = accept(blocked.fire, held.fire) || held.fireSources;
    held.cam = accept(blocked.cam, held.cam);
    held.cancel = accept(blocked.cancel, held.cancel);
    return held;
}

void TouchInput::clear() {
    blocked |= down;
    down = 0;
}

bool TouchInput::read(Keys& keys, PadMode mode, int snapshot) {
    // Kept in sync with PadInput.java. A menu confirmation must not become a shot.
    constexpr int left = 1, right = 2, up = 4, bottom = 8, primary = 16, secondary = 32, pause = 64;
    if (mode == PadMode::Hidden) {
        clear();
        return false;
    }
    down = snapshot;
    blocked &= down;
    int held = down & ~blocked;
    if (mode == PadMode::Play && (held & pause))
        return true;
    keys.dir[0] |= (held & up) != 0;
    keys.dir[1] |= (held & right) != 0;
    keys.dir[2] |= (held & bottom) != 0;
    keys.dir[3] |= (held & left) != 0;
    if (mode == PadMode::Play) {
        keys.fire |= (held & primary) != 0;
        if (held & primary)
            keys.fireSources |= Keys::Touch;
        keys.cam |= (held & secondary) != 0;
    } else {
        keys.ok |= (held & primary) != 0;
        keys.cancel |= (held & secondary) != 0;
    }
    return false;
}
} // namespace hop
