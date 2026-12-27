package android.graphics;

public class Canvas {
    public Canvas(Bitmap image) {}
    public void drawColor(int color) {}
    public void drawText(String text, float x, float y, Paint p) {}
    public void drawLine(float x, float y, float x1, float y1, Paint p) {}
    public void save() {}
    public void restore() {}
    public void rotate(float a) {}
    public void translate(float x, float y) {}
    public void scale(float x, float y) {}
    public void drawBitmap(Bitmap b, Object r, RectF s, Paint p) {}
    public void drawCircle(float a, float b, float c, Paint p) {}
    public void drawPath(Path a, Paint p) {}
    public void drawRoundRect(float a, float b, float c, float d, float e, float f, Paint p) {}
}
