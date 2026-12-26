// Adapted from Play! by Jean-Philip Desjardins, copyright 2006-2026.
// Upstream revision and changes: android/PLAY.md. License in third_party/licenses/raw/play_license.txt.
package org.hopmon.port;

import android.graphics.*;

class VirtualPadItem
{
    private int _pointerId = -1;
    protected final RectF _bounds;

    public int state() { return 0; }

    public VirtualPadItem(RectF bounds)
    {
        _bounds = bounds;
    }

    public void setPointerId(int pointerId)
    {
        _pointerId = pointerId;
    }

    public int getPointerId()
    {
        return _pointerId;
    }

    public RectF getBounds()
    {
        return _bounds;
    }

    public void onPointerDown(float x, float y)
    {

    }

    public void onPointerUp()
    {

    }

    public void onPointerMove(float x, float y)
    {

    }

    public void draw(Canvas canvas)
    {

    }
}
