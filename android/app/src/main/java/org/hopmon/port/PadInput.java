package org.hopmon.port;

/** Single snapshot from the UI thread to the 100 Hz SDL loop. */
final class PadInput {
    static final int LEFT=1, RIGHT=2, UP=4, DOWN=8, FIRE=16, CAMERA=32, PAUSE=64;
    private int down, pending;

    synchronized void update(int state, boolean menu) {
        // A quick fire or pause tap can fall entirely between simulation ticks.
        pending |= state & ~down & (menu ? (LEFT|RIGHT|UP|DOWN|FIRE|CAMERA) : (FIRE|PAUSE));
        down = state;
    }

    synchronized int poll() {
        int state = (down & ~PAUSE) | pending;
        pending = 0;
        return state;
    }

    synchronized void clear() {
        down = pending = 0;
    }

    // Fixed center, single direction. Keep the previous axis near diagonals.
    static int direction(float x, float y, int previous) {
        float ax=Math.abs(x), ay=Math.abs(y);
        if (Math.max(ax,ay)<.16f) return 0;
        if ((previous & (UP|DOWN)) != 0) ay*=1.12f;
        if ((previous & (LEFT|RIGHT)) != 0) ax*=1.12f;
        return ax>=ay ? (x<0?LEFT:RIGHT) : (y<0?UP:DOWN);
    }
}
