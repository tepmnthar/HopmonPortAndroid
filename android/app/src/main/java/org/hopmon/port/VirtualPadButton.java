// Adapted from Play! by Jean-Philip Desjardins, copyright 2006-2026.
// Upstream revision and changes: android/PLAY.md. License in third_party/licenses/raw/play_license.txt.
package org.hopmon.port;

import android.graphics.*;

class VirtualPadButton extends VirtualPadItem
{
    private final int _value;
    private final Bitmap _bitmap;
    private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.FILTER_BITMAP_FLAG);
    private boolean _pressed = false;

    public VirtualPadButton(RectF bounds, int value, Bitmap bitmap)
    {
        super(bounds);
        _value = value;
        _bitmap = bitmap;
        paint.setAlpha(182);
    }

    @Override
    public void onPointerDown(float x, float y)
    {
        _pressed = true;
        paint.setAlpha(255);
        super.onPointerDown(x, y);
    }

    @Override
    public void onPointerUp()
    {
        _pressed = false;
        paint.setAlpha(182);
        super.onPointerUp();
    }

    @Override public int state() { return _pressed ? _value : 0; }

    @Override public void onPointerMove(float x, float y) {
        boolean inside = _bounds.contains(x,y);
        if (inside && !_pressed) onPointerDown(x,y);
        if (!inside && _pressed) onPointerUp();
    }

    @Override public void draw(Canvas canvas) {
        canvas.drawBitmap(_bitmap, null, _bounds, paint);
    }
}
