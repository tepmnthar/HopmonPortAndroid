package org.hopmon.port;

import android.graphics.RectF;
import java.util.Arrays;
import java.util.Properties;

/** A draft is local to the editor. Only Save writes these positions to Options. */
final class PadLayout {
    static final int CROSS=0, FIRE=1, CAMERA=2, PAUSE=3;
    private static final String[] KEYS={"dpad","fire","camera","pause"};
    // Fractions of each button's legal travel, so edges stay anchored after a resize.
    private final float[] values = new float[8];

    PadLayout(){ reset(); }
    void reset(){ Arrays.fill(values,-1); }
    float[] snapshot(){ return values.clone(); }
    void restore(float[] src){
        if(src!=null && src.length==values.length) System.arraycopy(src,0,values,0,values.length);
    }
    void read(Properties props){
        reset();
        for(int i=0;i<KEYS.length;i++){
            String pair=props.getProperty("pad."+KEYS[i]);
            if(pair==null) continue;
            String[] halves=pair.split(",",-1);
            if(halves.length!=2) continue;
            try {
                float x=Float.parseFloat(halves[0]),y=Float.parseFloat(halves[1]);
                if(x>=0 && x<=1 && y>=0 && y<=1){values[2*i]=x; values[2*i+1]=y;}
            } catch(NumberFormatException ignored) {}
        }
    }
    void write(Properties props){
        for(int i=0;i<KEYS.length;i++) if(values[2*i]>=0)
            props.setProperty("pad."+KEYS[i],values[2*i]+","+values[2*i+1]);
    }
    private static float clamp(float value,float max){return Math.max(0,Math.min(value,max));}
    static void move(RectF r,RectF area,float x,float y){
        float w=r.width(),h=r.height();
        r.left=area.left+clamp(x-area.left,area.width()-w);
        r.top=area.top+clamp(y-area.top,area.height()-h);
        r.right=r.left+w; r.bottom=r.top+h;
    }
    void remember(int i,RectF r,RectF area){
        values[2*i]=clamp((r.left-area.left)/Math.max(1,area.width()-r.width()),1);
        values[2*i+1]=clamp((r.top-area.top)/Math.max(1,area.height()-r.height()),1);
    }
    static boolean conflict(RectF a,RectF b){
        return a.left<b.right && b.left<a.right && a.top<b.bottom && b.top<a.bottom;
    }
    private static RectF box(float x,float y,float side){ return new RectF(x,y,x+side,y+side); }

    RectF[] positions(RectF area,float density,float scale){
        float w=area.width(),h=area.height();
        float side=scale*Math.min(144*density,Math.min(.385f*w,.45f*h));
        float fire=side*.56f, camera=side*.42f;
        float pause=Math.min(44*density,Math.min(h*.17f,w*.16f));
        float right=area.right,base=area.bottom;
        RectF[] defaults={
            box(area.left,base-side,side),
            box(right-fire,base-fire,fire),
            box(right-side*1.06f,base-(fire+camera)/2-side*.083f,camera),
            box(right-pause,area.top,pause)
        };
        RectF[] result=new RectF[4];
        for(int i=0;i<4;i++){
            RectF r=defaults[i];
            result[i]=box(r.left,r.top,r.width());
            if(values[2*i]>=0) move(result[i],area,
                area.left+values[2*i]*(w-r.width()), area.top+values[2*i+1]*(h-r.height()));
        }
        // A new window or size can bring valid saved buttons together. Keep the
        // closest non-overlapping location without rewriting the user's layout.
        for(int i=1;i<4;i++){
            RectF r=result[i];
            if(fits(r,result,i)) continue;
            float best=Float.MAX_VALUE;
            RectF nearest=null;
            for(int x=0;x<=2*i;x++)for(int y=0;y<=2*i;y++){
                RectF candidate=box(0,0,r.width());
                float xx=x==0?r.left:x%2==1?result[(x-1)/2].left-r.width()-1:result[x/2-1].right+1;
                float yy=y==0?r.top:y%2==1?result[(y-1)/2].top-r.height()-1:result[y/2-1].bottom+1;
                move(candidate,area,xx,yy);
                float dx=candidate.left-r.left,dy=candidate.top-r.top;
                if(dx*dx+dy*dy<best && fits(candidate,result,i)){
                    nearest=candidate;best=dx*dx+dy*dy;
                }
            }
            if(nearest==null) return defaults;
            result[i]=nearest;
        }
        return result;
    }
    private static boolean fits(RectF r,RectF[] others,int count){
        for(int k=0;k<count;k++) if(conflict(r,others[k])) return false;
        return true;
    }
}
