package org.hopmon.port;

import static android.view.MotionEvent.*;
import android.content.Context;
import android.graphics.RectF;
import android.view.MotionEvent;
import android.view.WindowInsets;
import java.io.File;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;

public final class PadCheck {
    private static final PadInput input = new PadInput();
    private static VirtualPadView pad;
    static void send(int action, int index, Finger... points) {
        pad.onTouchEvent(new MotionEvent(action, index, points));
    }
    static void expect(int n) {
        int actual = input.poll();
        if (actual != n)
            throw new AssertionError("expected " + n + ", got " + actual);
    }
    static Finger finger(int id, RectF b, float x, float y) {
        return new Finger(id, b.centerX() + x * b.width(), b.centerY() + y * b.width());
    }
    private static Context checkOptions() throws Exception {
        var context = Options.localized(new Context());
        Options defaults = new Options(context);
        if (defaults.zh || defaults.touch ||
            !Locale.US.equals(context.getResources().getConfiguration().getLocales().get(0)))
            throw new AssertionError("English, controls off on first launch");
        defaults.touchSize = 0;
        defaults.zh = true;
        defaults.touch = true;
        if (!defaults.save())
            throw new AssertionError();
        Options restored = new Options(context);
        if (!restored.touch || !restored.zh || !restored.applyLanguage(context) ||
            !Locale.SIMPLIFIED_CHINESE.equals(
                context.getResources().getConfiguration().getLocales().get(0)) ||
            restored.touchScale() != .85f)
            throw new AssertionError("settings round trip");
        restored.touchSize = 2;
        restored.zh = false;
        if (!restored.save())
            throw new AssertionError();
        var changed = new Options(context);
        if (changed.zh || changed.touchScale() != 1.15f)
            throw new AssertionError("single size");
        var file = new File(context.getFilesDir(), "options.properties").toPath();
        String[] labels = {"small", "normal", "large"};
        for (int a = 0; a < 3; a++)
            for (int b = 0; b < 3; b++) {
                java.nio.file.Files.writeString(file, "touch.square=" + labels[a] + System.lineSeparator() +
                                                          "touch.wide=" + labels[b]);
                Options old = new Options(context);
                int expected = a == b ? a : a == 1 ? b : b == 1 ? a : 1;
                if (old.touchSize != expected || !old.save())
                    throw new AssertionError("legacy sizes");
                String stored = java.nio.file.Files.readString(file);
                if (stored.contains("touch.square") || stored.contains("touch.wide") ||
                    !stored.contains("touch.size=" + labels[expected]))
                    throw new AssertionError(stored);
            }
        System.out.println("Passed defaults, language, button size and all 9 legacy migrations");
        return context;
    }

    private static int checkLayouts(Context context) {
        int count = 0;
        for (int[] device : new int[][] {{320, 320, 1},
                                         {720, 720, 2},
                                         {960, 720, 2},
                                         {1280, 720, 2},
                                         {2400, 1080, 3},
                                         {1920, 720, 2},
                                         {2560, 1600, 2},
                                         {1768, 1768, 3},
                                         {854, 480, 2}})
            for (int inset = 0; inset < 3; inset++)
                for (int size = 0; size < 3; size++)
                    count += checkModes(context, device, inset, size);
        return count;
    }

    private static int checkModes(Context context, int[] device, int inset, int size) {
        var insets = new WindowInsets();
        if (inset != 0) {
            insets.edges.bottom = 24;
            insets.edges.left = 12;
            insets.edges.right = 12;
            if (inset == 1)
                insets.cutout.left = 54;
            else
                insets.cutout.right = 54;
        }
        int width = device[0], height = device[1];
        context.getResources().getDisplayMetrics().density = device[2];
        List<Float> reference = null;
        for (int mode = 0; mode < Options.MODES.length; ++mode) {
            Options opt = new Options(context);
            opt.display = mode;
            opt.touchSize = size;
            pad = new VirtualPadView(context, opt.touchScale(), input);
            pad.configure(opt);
            pad.resize(width, height);
            pad.onApplyWindowInsets(insets);
            List<Float> bounds = checkBounds(insets, width, height);
            if (reference == null)
                reference = bounds;
            if (!reference.equals(bounds))
                throw new AssertionError("controls moved on mode switch");
            checkButtons();
        }
        return Options.MODES.length;
    }

    private static List<Float> checkBounds(WindowInsets insets, int width, int height) {
        var items = pad._items;
        if (items.size() != 4)
            throw new AssertionError();
        var bounds = new ArrayList<Float>();
        for (var a : items) {
            var r = a.getBounds();
            bounds.addAll(List.of(r.left, r.top, r.right, r.bottom));
            if (r.left < Math.max(insets.edges.left, insets.cutout.left) || r.top < 0 ||
                r.right > width - Math.max(insets.edges.right, insets.cutout.right) ||
                r.bottom > height - insets.edges.bottom)
                throw new AssertionError("insets");
            for (var other : items)
                if (other != a) {
                    var o = other.getBounds();
                    if (o.left < r.right && o.right > r.left && o.top < r.bottom && o.bottom > r.top)
                        throw new AssertionError("overlapping buttons");
                }
        }
        return bounds;
    }

    // Expected bits belong to the SDL input contract and stay independent of PadInput.
    private static final int LEFT = 1, RIGHT = 2, UP = 4, DOWN = 8, FIRE = 16, CAMERA = 32, PAUSE = 64;
    private static void checkButtons() {
        var items = pad._items;
        var cross = items.get(0).getBounds();
        var left = finger(12, cross, -.3f, 0);
        var up = finger(12, cross, 0, -.3f);
        var down = finger(12, cross, 0, .3f);
        var right = finger(12, cross, .3f, 0);
        var fire = finger(2, items.get(1).getBounds(), 0, 0);
        var cam = finger(5, items.get(2).getBounds(), 0, 0);
        var pause = finger(20, items.get(3).getBounds(), 0, 0);
        if (cam.x() >= fire.x() || cam.y() >= fire.y())
            throw new AssertionError("wrong layout");
        if (Math.abs(items.get(1).getBounds().bottom - cross.bottom) > .01f)
            throw new AssertionError("fire must stay near bottom");
        if (cam.y() < fire.y() - .1f * cross.height())
            throw new AssertionError("camera too high");
        pad.setMenu(true);
        if (items.size() != 3)
            throw new AssertionError("pause visible in menu");
        send(ACTION_DOWN, 0, left);
        send(ACTION_UP, 0, left);
        expect(LEFT);
        expect(0);
        send(ACTION_DOWN, 0, cam);
        send(ACTION_UP, 0, cam);
        expect(CAMERA);
        expect(0);
        send(ACTION_DOWN, 0, fire);
        pad.setMenu(false);
        expect(0);
        if (items.size() != 4)
            throw new AssertionError("missing pause");
        send(ACTION_DOWN, 0, left);
        expect(LEFT);
        send(ACTION_POINTER_DOWN, 1, left, fire);
        expect(LEFT | FIRE);
        send(ACTION_MOVE, 0, fire, up);
        expect(UP | FIRE);
        send(ACTION_POINTER_UP, 0, fire, up);
        expect(UP);
        send(ACTION_MOVE, 0, right);
        expect(RIGHT);
        send(ACTION_MOVE, 0, down);
        expect(DOWN);
        send(ACTION_UP, 0, down);
        expect(0);
        send(ACTION_DOWN, 0, cam);
        send(ACTION_POINTER_DOWN, 1, cam, left);
        expect(LEFT | CAMERA);
        send(ACTION_MOVE, 0, cam, right);
        expect(RIGHT | CAMERA);
        send(ACTION_CANCEL, 0);
        expect(0);
        send(ACTION_MOVE, 0, right, cam);
        expect(0);
        send(ACTION_DOWN, 0, fire);
        send(ACTION_UP, 0, fire);
        expect(FIRE);
        expect(0);
        send(ACTION_DOWN, 0, fire);
        send(ACTION_POINTER_DOWN, 1, fire, up);
        expect(UP | FIRE);
        send(ACTION_POINTER_DOWN, 2, fire, up, pause);
        expect(UP | FIRE | PAUSE);
        expect(UP | FIRE);
        pad.clearTouches();
        expect(0);
        send(ACTION_MOVE, 0, up, fire);
        expect(0);
        send(ACTION_DOWN, 0, fire);
        send(ACTION_CANCEL, 0);
        expect(0);
        send(ACTION_DOWN, 0, up);
        send(ACTION_MOVE, 0, finger(12, cross, 0, 0));
        expect(0);
        pad.onDetachedFromWindow();
        expect(0);
    }

    private static void checkEditor(Context context) {
        Options initial = new Options(context);
        int[] rejects = {0};
        var edit = new PadEditorView(context, initial, "", "", () -> rejects[0]++, () -> {});
        pad = edit;
        context.getResources().getDisplayMetrics().density = 2;
        edit.resize(1440, 810);
        for (int index = 0; index < 4; index++) {
            edit.resetLayout();
            RectF r = edit._items.get(index).getBounds();
            Finger start = finger(3, r, 0, 0);
            Finger mid = new Finger(3, 720, 405);
            send(ACTION_DOWN, 0, start);
            send(ACTION_MOVE, 0, mid);
            send(ACTION_CANCEL, 0);
            if (Math.abs(r.centerX() - start.x()) > .01f)
                throw new AssertionError("cancel");
            send(ACTION_DOWN, 0, start);
            send(ACTION_MOVE, 0, mid);
            send(ACTION_UP, 0, mid);
            if (Math.abs(r.centerX() - 720) > .01f || Math.abs(r.centerY() - 405) > .01f)
                throw new AssertionError("drag");
            if (new Options(context).layout.snapshot()[2 * index] != -1)
                throw new AssertionError("draft leaked");
        }
        var box = edit._items.get(3).getBounds();
        var target = finger(4, edit._items.get(1).getBounds(), 0, 0);
        send(ACTION_DOWN, 0, finger(4, box, 0, 0));
        send(ACTION_UP, 0, target);
        if (rejects[0] != 1 || Math.abs(box.centerX() - 720) > .1f)
            throw new AssertionError("overlap");
        initial.layout.restore(edit.layout.snapshot());
        if (!initial.save())
            throw new AssertionError("position save");
        var resized = new Options(context).layout.positions(new RectF(0, 0, 900, 900), 2, 1);
        if (Math.abs(resized[3].centerX() - 450) > .1f || Math.abs(resized[3].centerY() - 450) > .1f)
            throw new AssertionError("relative restore");
        edit.resetLayout();
        if (edit.layout.snapshot()[6] != -1)
            throw new AssertionError("reset");
        System.out.println("Passed all four drags, cancel, rejection, resize, save, reset");
    }

    public static void main(String[] args) throws Exception {
        Context context = checkOptions();
        int count = checkLayouts(context);
        checkEditor(context);
        if (count != 405)
            throw new AssertionError("Incomplete device matrix");
        System.out.println("Passed " + count + " layout combinations and multi-pointer sequences");
    }
}
