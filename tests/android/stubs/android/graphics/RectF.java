package android.graphics;

public class RectF {
    public float left, top, right, bottom;
    public RectF(float a, float b, float c, float d) {
        left = a;
        top = b;
        right = c;
        bottom = d;
    }
    public boolean contains(float x, float y) { return x >= left && x < right && y >= top && y < bottom; }
    public float height() { return bottom - top; }
    public float width() { return right - left; }
    public float centerX() { return (left + right) / 2; }
    public float centerY() { return (top + bottom) / 2; }
}
