package android.view;

public class DisplayCutout {
    public int left, right;
    public int getSafeInsetLeft() { return left; }
    public int getSafeInsetTop() { return 0; }
    public int getSafeInsetRight() { return right; }
    public int getSafeInsetBottom() { return 0; }
}
