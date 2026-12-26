package org.hopmon.port;

import android.graphics.*;

/** Four-way item for Play!'s pointer dispatcher. Keep ownership on a thumb slide. */
final class PadCross extends VirtualPadItem {
    private final Paint paint=new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Path arrow=new Path();
    private static final int[] KEYS={PadInput.UP,PadInput.RIGHT,PadInput.DOWN,PadInput.LEFT};
    private int key;

    PadCross(RectF bounds) {
        super(bounds);
        arrow.moveTo(-.155f,-.58f);
        arrow.lineTo(0,-.76f);
        arrow.lineTo(.155f,-.58f);
        paint.setStrokeJoin(Paint.Join.ROUND);
        paint.setStrokeCap(Paint.Cap.ROUND);
    }

    @Override public int state() { return key; }
    @Override public void onPointerDown(float x,float y) { onPointerMove(x,y); }
    @Override public void onPointerUp() { key=0; }
    @Override public void onPointerMove(float x,float y) {
        float radius=_bounds.width()*.5f;
        key=PadInput.direction((x-_bounds.centerX())/radius,(y-_bounds.centerY())/radius,key);
    }

    @Override public void draw(Canvas c) {
        c.save();
        c.translate(_bounds.centerX(),_bounds.centerY());
        c.scale(_bounds.width()*.5f,_bounds.height()*.5f);
        paint.setStyle(Paint.Style.FILL);
        paint.setColor(0x46091320);
        c.drawCircle(0,0,1,paint);
        for (int k:KEYS) {
            paint.setStyle(Paint.Style.FILL);
            paint.setColor(k==key?0xd564f0cc:0x920f1c2c);
            c.drawRoundRect(-.31f,-.96f,.31f,-.31f,.12f,.12f,paint);
            paint.setStyle(Paint.Style.STROKE);
            paint.setStrokeWidth(.023f);
            paint.setColor(k==key?0xffffffff:0xa4edf5fa);
            c.drawRoundRect(-.31f,-.96f,.31f,-.31f,.12f,.12f,paint);
            paint.setStrokeWidth(.066f);
            paint.setColor(k==key?0xff0e1625:0xeaffffff);
            c.drawPath(arrow,paint);
            c.rotate(90);
        }
        c.restore();
    }
}
