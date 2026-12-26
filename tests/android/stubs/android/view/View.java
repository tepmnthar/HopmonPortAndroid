package android.view;

import android.content.Context;
import android.content.res.Configuration;
import android.content.res.Resources;
import android.graphics.Canvas;

public class View {
    public static final int GONE = 8, VISIBLE = 0;
    private final Context ctx;
    private int width, height;
    public View(Context context) { ctx = context; }
    public Resources getResources() { return ctx.getResources(); }
    protected void onConfigurationChanged(Configuration c) {}
    public void setVisibility(int v) {}
    public void setFocusable(boolean f) {}
    public int getWidth() { return width; }
    public int getHeight() { return height; }
    public WindowInsets onApplyWindowInsets(WindowInsets i) { return i; }
    public void invalidate() {}
    public void postInvalidate() {}
    protected void onDetachedFromWindow() {}
    protected void onSizeChanged(int w, int h, int a, int b) {}
    protected void onDraw(Canvas c) {}
    public boolean onTouchEvent(MotionEvent e) { return false; }
    public void resize(int w, int h) {
        int oldWidth = width, oldHeight = height;
        width = w;
        height = h;
        onSizeChanged(w, h, oldWidth, oldHeight);
    }
}
