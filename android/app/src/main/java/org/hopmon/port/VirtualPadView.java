// Adapted from Play! by Jean-Philip Desjardins, copyright 2006-2026.
// Upstream revision and changes: android/PLAY.md. License in third_party/licenses/raw/play_license.txt.
package org.hopmon.port;

import android.content.Context;
import android.content.res.Configuration;
import android.graphics.*;
import android.view.*;
import java.util.ArrayList;

/** Play! pointer dispatcher over the SDL surface. A plain View avoids a second Surface. */
class VirtualPadView extends View {
    final ArrayList<VirtualPadItem> _items = new ArrayList<>();
    private final PadInput input;
    final PadLayout layout=new PadLayout();
    RectF area;
    private boolean menu;
    private float scale;
    private int safeLeft, safeRight, safeTop, safeBottom;

    VirtualPadView(Context context, float scale, PadInput input) {
        super(context);
        this.input = input;
        this.scale = scale;
        setVisibility(GONE);
        setFocusable(false);
    }

    void configure(Options opts) {
        layout.restore(opts.layout.snapshot());
        scale=opts.touchScale();
        createVirtualPad(getWidth(),getHeight());
    }

    void setMenu(boolean value) {
        if (menu==value) return;
        menu=value;
        createVirtualPad(getWidth(), getHeight());
    }

    @Override protected void onConfigurationChanged(Configuration configuration) {
        super.onConfigurationChanged(configuration);
        createVirtualPad(getWidth(),getHeight());
    }

    @Override public WindowInsets onApplyWindowInsets(WindowInsets insets) {
        int l=0,r=0,t=0,b=0;
        if (android.os.Build.VERSION.SDK_INT >= 29) {
            Insets i = insets.getSystemGestureInsets();
            l=i.left; r=i.right; t=i.top; b=i.bottom;
        }
        if (android.os.Build.VERSION.SDK_INT >= 28 && insets.getDisplayCutout()!=null) {
            DisplayCutout c = insets.getDisplayCutout();
            l=Math.max(l,c.getSafeInsetLeft()); r=Math.max(r,c.getSafeInsetRight());
            t=Math.max(t,c.getSafeInsetTop()); b=Math.max(b,c.getSafeInsetBottom());
        }
        if (safeLeft!=l || safeRight!=r || safeTop!=t || safeBottom!=b) {
            safeLeft=l; safeRight=r; safeTop=t; safeBottom=b;
            createVirtualPad(getWidth(), getHeight());
        }
        return insets;
    }

    final void createVirtualPad(int w,int h) {
        clearTouches();
        _items.clear();
        area=null;
        float availableW=w-safeLeft-safeRight, availableH=h-safeTop-safeBottom;
        if (availableW<=0 || availableH<=0) return;
        float density=getResources().getDisplayMetrics().density;
        float edge=Math.min(12*density,Math.min(availableW,availableH)*.035f);
        area=new RectF(safeLeft+edge,safeTop+edge,w-safeRight-edge,h-safeBottom-edge);
        RectF[] r=layout.positions(area,density,scale);
        _items.add(new PadCross(r[PadLayout.CROSS]));
        button(PadInput.FIRE,r[PadLayout.FIRE]);
        button(PadInput.CAMERA,r[PadLayout.CAMERA]);
        if(!menu) button(PadInput.PAUSE,r[PadLayout.PAUSE]);
    }

    private void button(int key,RectF bounds) {
        _items.add(new VirtualPadButton(bounds,key,
                PadArt.make(key,Math.max(1,Math.round(bounds.width())),menu)));
    }

    private void releaseItems() {
        for (VirtualPadItem item : _items) {
            if (item.getPointerId()==-1) continue;
            item.onPointerUp();
            item.setPointerId(-1);
        }
    }

    void clearTouches() {
        releaseItems();
        input.clear();
        invalidate();
    }

    @Override protected void onDetachedFromWindow() {
        clearTouches();
        super.onDetachedFromWindow();
    }

    @Override
    protected void onSizeChanged(int w, int h, int oldw, int oldh)
    {
        createVirtualPad(w, h);
        postInvalidate();
    }

    @Override
    protected void onDraw(Canvas canvas)
    {
        super.onDraw(canvas);
        for(VirtualPadItem item : _items)
        {
            item.draw(canvas);
        }
    }

    @Override
    public boolean onTouchEvent(final MotionEvent event)
    {
        int action = event.getActionMasked();
        if (action == MotionEvent.ACTION_CANCEL) {
            clearTouches();
            return true;
        }
        if (action == MotionEvent.ACTION_DOWN) releaseItems();
        if(action == MotionEvent.ACTION_DOWN || action == MotionEvent.ACTION_POINTER_DOWN)
        {
            int pointerIndex = event.getActionIndex();
            int pointerId = event.getPointerId(pointerIndex);
            float x = event.getX(pointerIndex);
            float y = event.getY(pointerIndex);
            for(VirtualPadItem item : _items)
            {
                RectF bounds = item.getBounds();
                if(item.getPointerId() == -1 && bounds.contains(x, y))
                {
                    item.setPointerId(pointerId);
                    item.onPointerDown(x, y);
                    postInvalidate();
                    break;
                }
            }
        }
        else if(action == MotionEvent.ACTION_MOVE)
        {
            int pointerCount = event.getPointerCount();
            for(int i = 0; i < pointerCount; i++)
            {
                int pointerId = event.getPointerId(i);
                float x = event.getX(i);
                float y = event.getY(i);
                for(VirtualPadItem item : _items)
                {
                    if(item.getPointerId() == pointerId)
                    {
                        item.onPointerMove(x, y);
                        postInvalidate();
                    }
                }
            }
        }
        else if(action == MotionEvent.ACTION_UP || action == MotionEvent.ACTION_POINTER_UP)
        {
            int pointerIndex = event.getActionIndex();
            int pointerId = event.getPointerId(pointerIndex);
            for(VirtualPadItem item : _items)
            {
                if(item.getPointerId() == pointerId)
                {
                    item.onPointerUp();
                    item.setPointerId(-1);
                    postInvalidate();
                    break;
                }
            }
        }
        int state = 0;
        for (VirtualPadItem item : _items) state |= item.state();
        input.update(state,menu);
        return true;
    }
}
