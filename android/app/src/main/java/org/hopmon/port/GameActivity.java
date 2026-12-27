package org.hopmon.port;

import android.content.Intent;
import android.content.pm.ActivityInfo;
import android.os.*;
import android.util.SparseBooleanArray;
import android.view.*;
import android.widget.*;
import org.libsdl.app.SDLActivity;
import java.io.IOException;
import java.util.concurrent.ConcurrentLinkedQueue;

/** The SDL thread polls discrete actions. All Android views and MIDI stay on the UI thread. */
public final class GameActivity extends SDLActivity {
    private static final int RESUME=1, RESTART=2, SELECT=3, REFRESH=4, BACK=5;
    private final ConcurrentLinkedQueue<Integer> actions=new ConcurrentLinkedQueue<>();
    private final Handler ui=new Handler(Looper.getMainLooper());
    private final Runnable hide=this::hideBars;
    private final SparseBooleanArray captured=new SparseBooleanArray();
    private GameFiles files;
    private volatile Options options;
    private Style style;
    private TextView fps;
    private MidiEngine midi;
    private boolean resumed, started;
    private FrameLayout pause;
    private Button[] items;
    private int choice,confirm,axis,requestedTrack=-1;
    private boolean destroyed;
    private final PadInput input=new PadInput();
    private VirtualPadView pad;
    // SDL requests a pad only for playable frames. Views stay on the UI thread.
    private volatile int requestedPad;
    private volatile boolean padReady;

    @Override protected void attachBaseContext(android.content.Context base) {
        super.attachBaseContext(Options.localized(base));
    }

    public boolean touchEnabled() { return options.touch; }

    public int touchState(int mode) {
        int next=options.touch?mode:0;
        if (next!=requestedPad) {
            padReady=false;
            requestedPad=next;
            ui.post(this::refreshPad);
            return 0;
        }
        return next!=0 && padReady ? input.poll() : 0;
    }

    private void refreshPad() {
        padReady=false;
        if (pad==null) return;
        pad.clearTouches();
        int mode=requestedPad;
        boolean show=mode!=0 && resumed && hasWindowFocus() && !destroyed &&
                pause==null && options.touch;
        if(show) pad.setMenu(mode==2);
        pad.setVisibility(show?View.VISIBLE:View.GONE);
        if (show) pad.requestApplyInsets();
        padReady=show && requestedPad==mode;
    }

    @Override protected String[] getLibraries() {
        return new String[]{"c++_shared","SDL3","main"};
    }

    @Override protected void main() {
        if (files!=null && files.acquired) super.main();
        else dataError(getString(R.string.busy));
    }

    @Override public void setOrientationBis(int w,int h,boolean resizable,String hint) {
        setRequestedOrientation(ActivityInfo.SCREEN_ORIENTATION_SENSOR_LANDSCAPE);
    }

    @Override protected void onCreate(Bundle state) {
        super.onCreate(state);
        if (mBrokenLibraries) return;
        try { files=new GameFiles(this); }
        catch (IOException e) { android.util.Log.e("Hopmon","Game files unavailable",e); }
        style=new Style(this);
        options=new Options(this);
        midi=new MidiEngine(this);
        fps=style.text("",13,0xffffffff);
        fps.setVisibility(View.GONE);
        fps.setShadowLayer(3,1,1,0xff000000);
        fps.setPadding(style.dp(6),style.dp(2),style.dp(6),style.dp(2));
        RelativeLayout.LayoutParams p=new RelativeLayout.LayoutParams(-2,-2);
        p.addRule(RelativeLayout.CENTER_HORIZONTAL);
        mLayout.addView(fps,p);
        pad=new VirtualPadView(this,options.touchScale(),input);
        mLayout.addView(pad,new RelativeLayout.LayoutParams(-1,-1));
        if (Build.VERSION.SDK_INT>=30) {
            mLayout.setOnApplyWindowInsetsListener((v,insets)->{
                if (insets.isVisible(WindowInsets.Type.statusBars()) ||
                        insets.isVisible(WindowInsets.Type.navigationBars())) scheduleHide();
                if (insets.getDisplayCutout()!=null)
                    fps.setTranslationY(insets.getDisplayCutout().getSafeInsetTop());
                return v.onApplyWindowInsets(insets);
            });
        }
        if (Build.VERSION.SDK_INT>=33) {
            getOnBackInvokedDispatcher().registerOnBackInvokedCallback(
                android.window.OnBackInvokedDispatcher.PRIORITY_DEFAULT,this::systemBack);
        }
    }

    // JNI entry points from the game loop.
    public String displayMode() { return Options.MODES[options.display]; }
    public boolean fireB() { return options.fireB; }
    public boolean soundEnabled() { return options.sound; }
    public int pollAction() {
        Integer action=actions.poll();
        return action==null?0:action;
    }

    public void dataError(String message) {
        runOnUiThread(()->{
            if (destroyed) return;
            if (files!=null) { files.close(); files=null; }
            startActivity(new Intent(this,SettingsActivity.class)
                .putExtra("first",true).putExtra("error",message)
                .addFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_CLEAR_TOP));
            finish();
        });
    }

    public void playMusic(int id) {
        runOnUiThread(()->{
            if (destroyed) return;
            requestedTrack=id;
            midi.play(options.music?requestedTrack:-1);
        });
    }

    public void showFps(int value) {
        if (!options.fps) return;
        runOnUiThread(()->{
            if (destroyed || !options.fps) return;
            fps.setText(Integer.toString(value));
            fps.setVisibility(View.VISIBLE);
        });
    }

    public void showPause() {
        runOnUiThread(()->{
            if (destroyed || pause!=null || isFinishing()) return;
            pause=new FrameLayout(this);
            refreshPad();
            pause.setBackgroundColor(0x70050a14);
            pause.setClickable(true);
            mLayout.addView(pause,new RelativeLayout.LayoutParams(-1,-1));
            menu(0);
            updateMusic();
        });
    }

    private void updateMusic() {
        if (midi!=null) midi.setActive(resumed && hasWindowFocus() && pause==null && options.music);
    }

    @Override protected void onResume() {
        if (!mBrokenLibraries) {
            options=new Options(this);
            if (options.applyLanguage(this) && pause!=null) menu(confirm);
            pad.configure(options);
            midi.play(options.music?requestedTrack:-1);
            if (!options.fps) fps.setVisibility(View.GONE);
            resumed=true;
            refreshPad();
            if (started) actions.add(REFRESH);
            started=true;
            updateMusic();
        }
        super.onResume();
    }

    @Override protected void onPause() {
        resumed=false;
        refreshPad();
        captured.clear();
        axis=0;
        updateMusic();
        ui.removeCallbacks(hide);
        super.onPause();
    }

    @Override protected void onDestroy() {
        destroyed=true;
        refreshPad();
        ui.removeCallbacks(hide);
        if (midi!=null) midi.release();
        super.onDestroy();
        if (files!=null) files.close();
        // The game owns a private :game process. SDL cannot re-enter a finished
        // SDL_main with stale native state. Leave the separate settings process intact.
        ui.post(()->android.os.Process.killProcess(android.os.Process.myPid()));
    }

    private void menu(int pending) {
        confirm=pending;
        choice=0;
        pause.removeAllViews();
        ScrollView scroll=style.scroll();
        scroll.setBackground(style.panel(Style.INK));
        FrameLayout.LayoutParams p=new FrameLayout.LayoutParams(
            Math.min(style.dp(330),Math.max(1,getResources().getDisplayMetrics().widthPixels-style.dp(28))),
            -2,Gravity.CENTER);
        p.setMargins(0,style.dp(6),0,style.dp(6));
        pause.addView(scroll,p);
        LinearLayout content=style.stack(13);
        scroll.addView(content);
        int heading=pending==0?R.string.pause:pending==RESTART?R.string.confirm_restart:R.string.confirm_select;
        TextView title=style.text(getString(heading),19,Style.ACCENT);
        title.setGravity(Gravity.CENTER);
        style.row(content,title,0);
        if (pending!=0) style.row(content,style.text(getString(R.string.lose),14,Style.MUTED),6);
        int[] labels=pending==0?new int[]{R.string.resume,R.string.restart,R.string.select,R.string.settings}
            :new int[]{R.string.cancel,pending==RESTART?R.string.restart:R.string.select};
        items=new Button[labels.length];
        for (int i=0;i<labels.length;i++) {
            int index=i;
            Button button=style.button(getString(labels[i]),()->activate(index));
            // A touch-focusable Button can consume the first tap just to take focus.
            // Controller navigation still explicitly moves keyboard focus in shift().
            button.setFocusableInTouchMode(false);
            button.setOnFocusChangeListener((v,focus)->{ if (focus) choice=index; });
            items[i]=button;
            style.row(content,button,5);
        }
        if (!items[0].isInTouchMode()) items[0].requestFocus();
    }

    private void activate(int at) {
        if (confirm!=0) {
            if (at==0) menu(0);
            else closePause(confirm);
        } else if (at==0) closePause(RESUME);
        else if (at==1) menu(RESTART);
        else if (at==2) menu(SELECT);
        else startActivity(new Intent(this,SettingsActivity.class));
    }

    private void closePause(int action) {
        mLayout.removeView(pause);
        pause=null;
        items=null;
        axis=0;
        mSurface.requestFocus();
        actions.add(action);
        updateMusic();
    }

    private void shift(int delta) {
        choice=(choice+items.length+delta)%items.length;
        if (!items[choice].requestFocus()) items[choice].requestFocusFromTouch();
    }

    private void systemBack() {
        if (pause==null) actions.add(BACK);
        else if (confirm!=0) menu(0);
        else closePause(RESUME);
    }

    @Override public void onBackPressed() { systemBack(); }

    @Override public boolean dispatchKeyEvent(KeyEvent e) {
        int key=e.getKeyCode();
        if (key==KeyEvent.KEYCODE_BACK) {
            if (e.getAction()==KeyEvent.ACTION_UP && !e.isCanceled()) systemBack();
            return true;
        }
        // Route the release of the button that originally opened the menu to SDL.
        // Buttons pressed inside the menu must never leak into resumed gameplay.
        if (captured.get(key)) {
            if (e.getAction()==KeyEvent.ACTION_UP) captured.delete(key);
            return true;
        }
        if (pause==null) return super.dispatchKeyEvent(e);
        if (e.getAction()!=KeyEvent.ACTION_DOWN || e.getRepeatCount()!=0) {
            // A button has focus instead of SDLSurface while the menu is visible.
            // Give SDL the release of the physical Start/Select that opened it.
            if (!e.isSystem()) return mSurface.dispatchKeyEvent(e);
            return super.dispatchKeyEvent(e);
        }
        switch (key) {
            case KeyEvent.KEYCODE_DPAD_UP: shift(-1); break;
            case KeyEvent.KEYCODE_DPAD_DOWN: shift(1); break;
            case KeyEvent.KEYCODE_BUTTON_START: closePause(RESUME); break;
            case KeyEvent.KEYCODE_BUTTON_A:
            case KeyEvent.KEYCODE_DPAD_CENTER:
            case KeyEvent.KEYCODE_ENTER: activate(choice); break;
            case KeyEvent.KEYCODE_BUTTON_B:
            case KeyEvent.KEYCODE_BUTTON_SELECT:
            case KeyEvent.KEYCODE_ESCAPE: systemBack(); break;
            default: return e.isSystem()?super.dispatchKeyEvent(e):mSurface.dispatchKeyEvent(e);
        }
        captured.put(key,true);
        return true;
    }

    @Override public boolean dispatchGenericMotionEvent(MotionEvent e) {
        if (pause!=null && e.isFromSource(InputDevice.SOURCE_CLASS_JOYSTICK)) {
            float y=e.getAxisValue(MotionEvent.AXIS_HAT_Y);
            if (y==0) y=e.getAxisValue(MotionEvent.AXIS_Y);
            int direction=y<-.55f?-1:y>.55f?1:0;
            if (direction!=0 && direction!=axis) shift(direction);
            axis=direction;
            // Send axis changes, including the return to neutral, to SDL as well.
            mSurface.dispatchGenericMotionEvent(e);
            return true;
        }
        return super.dispatchGenericMotionEvent(e);
    }

    @Override public void onWindowFocusChanged(boolean focus) {
        super.onWindowFocusChanged(focus);
        refreshPad();
        updateMusic();
        ui.removeCallbacks(hide);
        if (focus) {
            hideBars();
            if (pause!=null && !items[choice].isInTouchMode()) items[choice].requestFocus();
        }
    }

    @Override public void onSystemUiVisibilityChange(int visibility) {
        if ((visibility & View.SYSTEM_UI_FLAG_FULLSCREEN)==0 ||
                (visibility & View.SYSTEM_UI_FLAG_HIDE_NAVIGATION)==0) scheduleHide();
    }

    private void scheduleHide() {
        if (!hasWindowFocus()) return;
        ui.removeCallbacks(hide);
        ui.postDelayed(hide,2000);
    }

    private void hideBars() {
        if (!hasWindowFocus() || destroyed || isFinishing()) return;
        if (Build.VERSION.SDK_INT>=30) {
            WindowInsetsController c=getWindow().getInsetsController();
            if (c!=null) {
                c.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_DEFAULT);
                c.hide(WindowInsets.Type.systemBars());
            }
        } else {
            getWindow().getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_LAYOUT_STABLE |
                View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION |
                View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_IMMERSIVE);
        }
    }
}
