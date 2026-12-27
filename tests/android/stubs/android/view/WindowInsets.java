package android.view;

import android.graphics.Insets;

public class WindowInsets {
    public final Insets edges = new Insets();
    public final DisplayCutout cutout = new DisplayCutout();
    public Insets getSystemGestureInsets() { return edges; }
    public DisplayCutout getDisplayCutout() { return cutout; }
}
