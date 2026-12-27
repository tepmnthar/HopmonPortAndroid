package android.graphics;

public class Paint {
    public static final int ANTI_ALIAS_FLAG = 1, FILTER_BITMAP_FLAG = 2;
    public enum Align { CENTER }
    public enum Style { FILL, STROKE }
    public enum Join { ROUND }
    public enum Cap { ROUND }
    public Paint(int n) {}
    public float measureText(String text) { return text.length() * 12; }
    public void setTextAlign(Align a) {}
    public void setTextSize(float size) {}
    public void setFakeBoldText(boolean bold) {}
    public void setStrokeCap(Cap c) {}
    public void setStrokeJoin(Join j) {}
    public void setColor(int c) {}
    public void setAlpha(int a) {}
    public void setStyle(Style s) {}
    public void setStrokeWidth(float f) {}
}
