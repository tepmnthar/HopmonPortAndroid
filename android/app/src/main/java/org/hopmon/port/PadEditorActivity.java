package org.hopmon.port;

import android.app.Activity;
import android.content.Context;
import android.os.*;
import android.view.*;
import android.widget.*;

/** Edit a private draft in the same available window as SDL. Back discards it. */
public final class PadEditorActivity extends Activity {
    private PadEditorView editor;
    private LinearLayout toolbar;

    @Override protected void attachBaseContext(Context base) {
        super.attachBaseContext(Options.localized(base));
    }

    @Override protected void onCreate(Bundle state) {
        super.onCreate(state);
        if(Build.VERSION.SDK_INT>=30) getWindow().setDecorFitsSystemWindows(false);
        Style style=new Style(this);
        FrameLayout root=new FrameLayout(this);
        root.setMotionEventSplittingEnabled(false);
        toolbar=style.stack(5);
        toolbar.setOrientation(LinearLayout.HORIZONTAL);
        toolbar.setBackground(style.panel(Style.PANEL));
        Options options=new Options(this);
        if(state!=null) options.layout.restore(state.getFloatArray("draft"));
        editor=new PadEditorView(this,options,getString(R.string.editor_title),getString(R.string.editor_hint),
                ()->Toast.makeText(this,R.string.editor_overlap,Toast.LENGTH_SHORT).show(),
                ()->toolbar.setVisibility(toolbar.getVisibility()==View.VISIBLE?View.INVISIBLE:View.VISIBLE));
        root.addView(editor,new FrameLayout.LayoutParams(-1,-1));
        Button cancel=style.button(getString(R.string.cancel),this::finish);
        Button reset=style.button(getString(R.string.editor_reset),editor::resetLayout);
        Button save=style.button(getString(R.string.editor_save),this::commit);
        save.setSelected(true);
        for(Button b:new Button[]{cancel,reset,save}){
            b.setFocusableInTouchMode(false);
            b.setTextSize(14);
            b.setSingleLine();
            b.setPadding(style.dp(10),0,style.dp(10),0);
            LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(-2,style.dp(42));
            if(b!=cancel)lp.leftMargin=style.dp(5);
            toolbar.addView(b,lp);
        }
        FrameLayout.LayoutParams lp=new FrameLayout.LayoutParams(-2,-2,Gravity.TOP|Gravity.CENTER_HORIZONTAL);
        lp.topMargin=style.dp(10);
        root.addView(toolbar,lp);
        root.setOnApplyWindowInsetsListener((v,insets)->{
            int t=0,l=0,r=0;
            if(Build.VERSION.SDK_INT>=28 && insets.getDisplayCutout()!=null){
                DisplayCutout cutout=insets.getDisplayCutout();
                t=cutout.getSafeInsetTop();l=cutout.getSafeInsetLeft();r=cutout.getSafeInsetRight();
            }
            if(Build.VERSION.SDK_INT>=29) {
                android.graphics.Insets edges=insets.getSystemGestureInsets();
                t=Math.max(t,edges.top);l=Math.max(l,edges.left);r=Math.max(r,edges.right);
            }
            int top=t+style.dp(10);
            if(lp.topMargin!=top || lp.leftMargin!=l || lp.rightMargin!=r) {
                lp.topMargin=top;lp.leftMargin=l;lp.rightMargin=r;
                toolbar.setLayoutParams(lp);
            }
            return insets;
        });
        setContentView(root);
    }

    private void commit(){
        Options latest=new Options(this);
        latest.layout.restore(editor.layout.snapshot());
        if(latest.save())finish();
        else Toast.makeText(this,R.string.failed_save,Toast.LENGTH_SHORT).show();
    }

    @Override protected void onSaveInstanceState(Bundle out) {
        out.putFloatArray("draft",editor.layout.snapshot());
        super.onSaveInstanceState(out);
    }

    @Override public void onWindowFocusChanged(boolean focus) {
        super.onWindowFocusChanged(focus);
        if(!focus){editor.clearTouches();return;}
        if(Build.VERSION.SDK_INT>=30) {
            WindowInsetsController c=getWindow().getInsetsController();
            if(c!=null) {
                c.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
                c.hide(WindowInsets.Type.systemBars());
            }
        } else getWindow().getDecorView().setSystemUiVisibility(
                View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION |
                View.SYSTEM_UI_FLAG_LAYOUT_STABLE | View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY);
    }
}
