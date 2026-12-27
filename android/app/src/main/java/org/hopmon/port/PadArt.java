package org.hopmon.port;

import android.graphics.*;

/** Render our icons once at the target density for Play!'s bitmap buttons. */
final class PadArt {
    static Bitmap make(int key,int size,boolean menu) {
        Bitmap image=Bitmap.createBitmap(size,size,Bitmap.Config.ARGB_8888);
        Canvas c=new Canvas(image);
        c.scale(size/100f,size/100f);
        c.translate(50,50);
        Paint p=new Paint(Paint.ANTI_ALIAS_FLAG);
        p.setColor(0xc0101c2b);
        c.drawCircle(0,0,47,p);
        p.setStyle(Paint.Style.STROKE);
        p.setColor(key==PadInput.FIRE?0xff64f0cc:0xffedf5fa);
        p.setStrokeWidth(3);
        c.drawCircle(0,0,46,p);
        p.setStrokeWidth(5);
        p.setStrokeCap(Paint.Cap.ROUND);
        if (menu && key==PadInput.FIRE) {
            c.drawLine(-19,0,-5,14,p);
            c.drawLine(-5,14,21,-14,p);
        } else if (menu && key==PadInput.CAMERA) {
            c.drawLine(-20,0,19,0,p);
            c.drawLine(-20,0,-4,-16,p);
            c.drawLine(-20,0,-4,16,p);
        } else if (key==PadInput.FIRE) {
            c.drawCircle(0,0,19,p);
            for (int i=0;i<4;i++) { c.drawLine(0,-27,0,-14,p); c.rotate(90); }
            p.setStyle(Paint.Style.FILL);
            c.drawCircle(0,0,5,p);
        } else if (key==PadInput.CAMERA) {
            c.drawRoundRect(-23,-14,23,17,5,5,p);
            c.drawLine(-9,-20,9,-20,p);
            c.drawCircle(0,1.5f,8,p);
        } else {
            p.setStrokeWidth(9);
            c.drawLine(-9,-15,-9,15,p);
            c.drawLine(9,-15,9,15,p);
        }
        return image;
    }
}
