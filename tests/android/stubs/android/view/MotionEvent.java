package android.view;

public record MotionEvent(int action, int index, Finger... points) {
    public record Finger(int id, float x, float y) {
    }
    public static final int ACTION_DOWN = 0, ACTION_UP = 1, ACTION_MOVE = 2, ACTION_CANCEL = 3,
                            ACTION_POINTER_DOWN = 5, ACTION_POINTER_UP = 6;
    public int getActionMasked() {
        return action;
    }
    public int getActionIndex() {
        return index;
    }
    public int getPointerCount() {
        return points.length;
    }
    public int getPointerId(int i) {
        return points[i].id();
    }
    public float getX(int i) {
        return points[i].x();
    }
    public float getY(int i) {
        return points[i].y();
    }
}
