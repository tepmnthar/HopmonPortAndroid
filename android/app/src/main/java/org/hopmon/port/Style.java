package org.hopmon.port;
import android.content.Context;
import android.content.res.ColorStateList;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.graphics.drawable.StateListDrawable;
import android.view.Gravity;
import android.view.View;
import android.widget.*;

final class Style {
    static final int INK=0xff0e1625, PANEL=0xff182638, ACCENT=0xff64f0cc, TEXT=0xffedf5fa, MUTED=0xffbbcbdb;
    private final Context context;
    Style(Context c) { context=c; }
    int dp(int n) { return Math.round(n*context.getResources().getDisplayMetrics().density); }
    GradientDrawable panel(int color) {
        GradientDrawable bg = new GradientDrawable();
        bg.setCornerRadius(dp(10));
        bg.setColor(color);
        return bg;
    }
    LinearLayout stack(int inset) {
        LinearLayout layout=new LinearLayout(context);
        layout.setOrientation(LinearLayout.VERTICAL);
        int p=dp(inset);
        layout.setPadding(p,p,p,p);
        return layout;
    }
    ScrollView scroll() {
        ScrollView view=new ScrollView(context);
        // Don't animate controller focus changes through the next tap. A real
        // drag still belongs to ScrollView, which cancels the child click.
        view.setSmoothScrollingEnabled(false);
        view.setOverScrollMode(View.OVER_SCROLL_NEVER);
        return view;
    }
    TextView text(CharSequence title,int size,int color) {
        TextView view=new TextView(context);
        view.setText(title);
        view.setTextSize(size);
        view.setTextColor(color);
        view.setLineSpacing(0,1.1f);
        if (size>=19) view.setTypeface(Typeface.DEFAULT_BOLD);
        return view;
    }
    Button button(CharSequence caption, Runnable callback) {
        Button button = new Button(context);
        button.setText(caption);
        button.setFocusable(true);
        button.setFocusableInTouchMode(false);
        button.setAllCaps(false);
        button.setTextSize(15);
        button.setLetterSpacing(0);
        button.setGravity(Gravity.CENTER);
        button.setMinWidth(0);
        button.setMinimumWidth(0);
        button.setMinHeight(dp(42));
        button.setMinimumHeight(dp(42));
        button.setPadding(dp(12),dp(7),dp(12),dp(7));
        button.setStateListAnimator(null);
        int[][] states={{-android.R.attr.state_enabled},{android.R.attr.state_pressed},
            {android.R.attr.state_focused},{android.R.attr.state_selected},{}};
        int[] colors={MUTED,INK,INK,ACCENT,TEXT};
        int[] background={PANEL,0xffa6ffe7,ACCENT,0xff164342,0xff25394f};
        StateListDrawable drawable = new StateListDrawable();
        for (int i=0;i<states.length;i++) drawable.addState(states[i],panel(background[i]));
        button.setBackground(drawable);
        button.setTextColor(new ColorStateList(states,colors));
        button.setOnClickListener(v->callback.run());
        return button;
    }
    void row(LinearLayout parent,View view,int gap) {
        LinearLayout.LayoutParams p=new LinearLayout.LayoutParams(-1,-2);
        p.topMargin=dp(gap);
        parent.addView(view,p);
    }
}
