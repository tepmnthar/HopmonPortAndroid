package org.hopmon.port;

import android.content.Context;
import android.graphics.*;
import android.view.MotionEvent;

/** Only this view edits positions. No editor event is delivered to the game. */
final class PadEditorView extends VirtualPadView {
    private final Paint guide=new Paint(Paint.ANTI_ALIAS_FLAG);
    private final String title, hint;
    private final Runnable rejected, toolbar;
    private int pointer=-1, slot=-1;
    private float offsetX,offsetY,startX,startY;
    private RectF moving;

    PadEditorView(Context context, Options options, String title, String hint,
                  Runnable rejected, Runnable toolbar) {
        super(context,options.touchScale(),new PadInput());
        this.title=title;
        this.hint=hint;
        this.rejected=rejected;
        this.toolbar=toolbar;
        configure(options);
        setVisibility(VISIBLE);
    }

    void resetLayout() {
        layout.reset();
        createVirtualPad(getWidth(),getHeight());
    }

    @Override void clearTouches() {
        if(moving!=null && area!=null) PadLayout.move(moving,area,startX,startY);
        moving=null;
        pointer=slot=-1;
        super.clearTouches();
    }

    private boolean blocked() {
        for(VirtualPadItem other:_items)
            if(other.getBounds()!=moving && PadLayout.conflict(other.getBounds(),moving)) return true;
        return false;
    }

    @Override public boolean onTouchEvent(MotionEvent event) {
        int action=event.getActionMasked();
        if(action==MotionEvent.ACTION_CANCEL){clearTouches();return true;}
        if(area==null) return true;
        int index=event.getActionIndex();
        if(action==MotionEvent.ACTION_DOWN) {
            clearTouches();
            float x=event.getX(index),y=event.getY(index);
            pointer=event.getPointerId(index);
            startX=x;startY=y;
            for(int i=0;i<_items.size();i++) {
                RectF r=_items.get(i).getBounds();
                if(!r.contains(x,y)) continue;
                moving=r;slot=i;startX=r.left;startY=r.top;
                offsetX=x-startX;offsetY=y-startY;
                break;
            }
        } else if(action==MotionEvent.ACTION_MOVE && moving!=null) {
            for(int i=0;i<event.getPointerCount();i++) if(event.getPointerId(i)==pointer) {
                PadLayout.move(moving,area,event.getX(i)-offsetX,event.getY(i)-offsetY);
                break;
            }
        } else if((action==MotionEvent.ACTION_UP || action==MotionEvent.ACTION_POINTER_UP)
                && event.getPointerId(index)==pointer) {
            float x=event.getX(index),y=event.getY(index);
            if(moving!=null) {
                PadLayout.move(moving,area,x-offsetX,y-offsetY);
                if(blocked()) {
                    PadLayout.move(moving,area,startX,startY);
                    rejected.run();
                } else if(Math.abs(moving.left-startX)+Math.abs(moving.top-startY)>1) {
                    layout.remember(slot,moving,area);
                }
            } else if(Math.abs(x-startX)+Math.abs(y-startY)<12*getResources().getDisplayMetrics().density) {
                toolbar.run();
            }
            moving=null;pointer=slot=-1;
        }
        invalidate();
        return true;
    }

    @Override protected void onDraw(Canvas c) {
        c.drawColor(0xff0e1625);
        if(area==null) return;
        float dp=getResources().getDisplayMetrics().density;
        float u=Math.min(dp,Math.min(area.width()/310f,area.height()/260f));
        float step=24*u;
        if(step<1)return;
        float cx=area.centerX(),cy=area.centerY();
        guide.setStyle(Paint.Style.FILL);
        guide.setColor(0xff24354a);
        for(float x=cx-(int)(cx/step)*step;x<getWidth();x+=step)
            for(float y=cy-(int)(cy/step)*step;y<getHeight();y+=step) c.drawCircle(x,y,u,guide);
        if(moving==null) {
            guide.setTextAlign(Paint.Align.CENTER);
            guide.setColor(0xffedf5fa);
            guide.setTextSize(19*u);guide.setFakeBoldText(true);
            c.drawText(title,cx,cy-14*u,guide);
            guide.setFakeBoldText(false);guide.setTextSize(13*u);
            float width=guide.measureText(hint);
            if(width>area.width()*.92f) guide.setTextSize(13*u*area.width()*.92f/width);
            guide.setColor(0xffbbcbdb);
            c.drawText(hint,cx,cy+11*u,guide);
        } else {
            guide.setColor(0x5564f0cc);
            guide.setStrokeWidth(u);
            c.drawLine(0,moving.centerY(),getWidth(),moving.centerY(),guide);
            c.drawLine(moving.centerX(),0,moving.centerX(),getHeight(),guide);
        }
        super.onDraw(c);
        guide.setStyle(Paint.Style.STROKE);
        for(VirtualPadItem item:_items) {
            RectF r=item.getBounds();
            guide.setColor(r==moving?(blocked()?0xffff906e:0xff64f0cc):0x7864f0cc);
            guide.setStrokeWidth(r==moving?2*u:u);
            if(item instanceof PadCross)
                c.drawRoundRect(r.left,r.top,r.right,r.bottom,16*u,16*u,guide);
            else c.drawCircle(r.centerX(),r.centerY(),r.width()*.5f,guide);
        }
    }
}
