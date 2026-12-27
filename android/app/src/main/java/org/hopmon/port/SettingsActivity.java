package org.hopmon.port;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.*;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.view.*;
import android.widget.*;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.util.function.IntConsumer;

/** The single front end for launcher setup, the shortcut, and the pause menu. */
public final class SettingsActivity extends Activity {
    private static final int PICK_ZIP = 42;
    private static final int[] TABS={R.string.language,R.string.display,R.string.audio,
        R.string.controller,R.string.touch,R.string.files,R.string.credits};
    private static final String ZIP="Hopmon_v2.0_Win_Preinstalled_EN.zip";
    private static final int ZIP_SIZE=2650145;
    private static native String importZip(String absoluteZipPath);

    private Style ui;
    private Options options;
    private final Button[] tabs=new Button[TABS.length];
    private LinearLayout panel;
    private ScrollView scroll;
    private TextView heading;
    private Button back;
    private int page;
    private boolean importing, first;
    private String error;
    private Button firstControl, editorButton, confirmDown;
    private int confirmKey;
    private int editorScroll=-1;

    @Override protected void attachBaseContext(Context base) {
        super.attachBaseContext(Options.localized(base));
    }

    @Override protected void onCreate(Bundle state) {
        super.onCreate(state);
        first = getIntent().getBooleanExtra("first",false);
        error = getIntent().getStringExtra("error");
        page=first || error!=null || !new File(getFilesDir(),"HopmonData").isDirectory()
            ? R.string.files : R.string.language;
        if (state!=null) {
            page=state.getInt("page",page);
            editorScroll=state.getInt("editorScroll",-1);
        }
        ui=new Style(this);
        options=new Options(this);
        LinearLayout root=ui.stack(12);
        LinearLayout head=new LinearLayout(this);
        head.setGravity(Gravity.CENTER_VERTICAL);
        TextView title=ui.text(getApplicationInfo().loadLabel(getPackageManager()),19,Style.ACCENT);
        title.setLetterSpacing(.08f);
        title.setPadding(ui.dp(4),0,ui.dp(14),0);
        head.addView(title);
        heading=ui.text("",15,Style.TEXT);
        head.addView(heading,new LinearLayout.LayoutParams(0,-2,1));
        back=ui.button("",this::finish);
        head.addView(back);
        root.addView(head);
        LinearLayout body=new LinearLayout(this);
        LinearLayout.LayoutParams bodyParams=new LinearLayout.LayoutParams(-1,0,1);
        bodyParams.topMargin=ui.dp(10);
        root.addView(body,bodyParams);
        LinearLayout nav=ui.stack(0);
        ScrollView rail=ui.scroll();
        rail.addView(nav);
        body.addView(rail,new LinearLayout.LayoutParams(0,-1,29));
        for (int i=0;i<TABS.length;i++) {
            final int index=i;
            Button tab=ui.button(getString(TABS[i]),()->{
                if (!importing) {
                    page=TABS[index];
                    render();
                    focusControl(firstControl);
                }
            });
            tabs[i]=tab;
            tab.setGravity(Gravity.START|Gravity.CENTER_VERTICAL);
            ui.row(nav,tab,i==0?0:7);
        }
        panel=ui.stack(14);
        scroll=ui.scroll();
        scroll.setBackground(ui.panel(Style.PANEL));
        scroll.addView(panel);
        LinearLayout.LayoutParams params=new LinearLayout.LayoutParams(0,-1,71);
        params.leftMargin=ui.dp(10);
        body.addView(scroll,params);
        setContentView(root);
        // Keep controls reachable in edge-to-edge mode on Android 15+.
        if (Build.VERSION.SDK_INT>=30) {
            getWindow().setDecorFitsSystemWindows(false);
            root.setOnApplyWindowInsetsListener((v,insets)->{
                android.graphics.Insets i=insets.getInsets(WindowInsets.Type.systemBars()|WindowInsets.Type.displayCutout());
                int p=ui.dp(12);
                v.setPadding(p+i.left,p+i.top,p+i.right,p+i.bottom);
                return insets;
            });
        }
    }

    @Override protected void onSaveInstanceState(Bundle state) {
        state.putInt("page",page);
        state.putInt("editorScroll",editorScroll);
        super.onSaveInstanceState(state);
    }

    @Override protected void onResume() {
        super.onResume();
        options=new Options(this);
        options.applyLanguage(this);
        render();
        if (page==R.string.touch && editorScroll>=0) {
            // A recreated activity must measure the panel before it can scroll.
            int position=editorScroll;
            Button target=editorButton;
            scroll.post(()->{
                if (target==editorButton) {
                    scroll.scrollTo(0,position);
                    focusControl(target);
                }
            });
        } else {
            focusControl(page==R.string.language && options.zh ? panel.getChildAt(1) : firstControl);
        }
        editorScroll=-1;
    }

    // A tap should not also move keyboard focus or scroll another button into view.
    private void focusControl(View view) {
        if (view!=null && !view.isInTouchMode()) view.requestFocus();
    }

    @Override protected void onPause() {
        confirmDown=null;
        super.onPause();
    }

    @Override public boolean dispatchKeyEvent(KeyEvent e) {
        int code=e.getKeyCode();
        if (code==KeyEvent.KEYCODE_BUTTON_B || code==KeyEvent.KEYCODE_BUTTON_SELECT) {
            if (e.getAction()==KeyEvent.ACTION_UP && !e.isCanceled()) finish();
            return true;
        }
        if (code==KeyEvent.KEYCODE_BUTTON_A || code==KeyEvent.KEYCODE_BUTTON_START) {
            View v=getCurrentFocus();
            if (e.getAction()==KeyEvent.ACTION_DOWN && e.getRepeatCount()==0) {
                confirmKey=code;
                confirmDown=(v instanceof Button && v.isEnabled()) ? (Button)v : null;
            } else if (e.getAction()==KeyEvent.ACTION_UP && code==confirmKey) {
                Button target=confirmDown;
                confirmDown=null;
                if (!e.isCanceled() && target!=null && target==v && target.isEnabled()) target.performClick();
            }
            return true;
        }
        return super.dispatchKeyEvent(e);
    }

    private Button entry(String label,Runnable click) {
        Button b=ui.button(label,click);
        b.setId(View.generateViewId());
        ui.row(panel,b,8);
        if (firstControl==null) firstControl=b;
        return b;
    }

    private void note(String s) {
        ui.row(panel,ui.text(s,14,Style.MUTED),9);
    }

    private void render() {
        setTitle(R.string.settings);
        back.setText(R.string.back);
        heading.setText(R.string.settings);
        for (int i=0;i<TABS.length;i++) {
            tabs[i].setText(TABS[i]);
            tabs[i].setSelected(page==TABS[i]);
            tabs[i].setEnabled(!importing);
            if (page==TABS[i]) tabs[i].post(this::scrollActiveTabIntoView);
        }
        panel.removeAllViews();
        scroll.scrollTo(0,0);
        firstControl=null;
        editorButton=null;
        if (page==R.string.files) {
            boolean exists=new File(getFilesDir(),"HopmonData").isDirectory();
            int heading=importing?R.string.busy:error!=null?R.string.failed:exists?R.string.ready:
                first?R.string.first:R.string.missing;
            ui.row(panel,ui.text(getString(heading),19,Style.TEXT),0);
            if (importing) {
                ProgressBar progress=new ProgressBar(this,null,android.R.attr.progressBarStyleHorizontal);
                progress.setIndeterminate(true);
                ui.row(panel,progress,12);
                return;
            }
            if (error!=null) ui.row(panel,ui.text(error,14,0xffffad8e),7);
            if (GameFiles.busy(this)) note(getString(R.string.in_use));
            else {
                if (exists && error==null) entry(getString(R.string.launch),this::launch);
                entry(getString(exists?R.string.repair:R.string.choose),this::choose);
                if (exists && error!=null) entry(getString(R.string.launch),this::launch);
                note(getString(exists?R.string.help_ready:R.string.help));
            }
            ui.row(panel,ui.text(ZIP,13,Style.ACCENT),6);
            note(getString(R.string.source_help));
            entry(getString(R.string.oldgames),()->openSite("https://oldgamesdownload.com/game/hopmon-t1z/"));
            entry(getString(R.string.saito),()->openSite("https://saitogames.com/hopmon/main.htm"));
        } else if (page==R.string.language) {
            language(getString(R.string.native_english),false);
            language(getString(R.string.native_chinese),true);
            note(getString(R.string.language_help));
        } else if (page==R.string.display) {
            String[] modes={getString(R.string.auto),getString(R.string.original),"1:1","4:3","16:9"};
            choice(R.string.mode,modes,options.display,i->{options.display=i; save(0);});
            toggle(R.string.fps,options.fps,()->{options.fps=!options.fps; save(1);});
            note(getString(R.string.mode_help));
        } else if (page==R.string.controller) {
            entry(getString(R.string.fire)+"      "+(options.fireB?"B":"A"),()->{
                options.fireB=!options.fireB;
                save(0);
            });
            note(getString(R.string.inputs,options.fireB?"A":"B"));
            note(getString(R.string.inputs_menu));
        } else if (page==R.string.touch) {
            toggle(R.string.touch_enabled,options.touch,()->{options.touch=!options.touch;save(0);});
            String[] sizes={getString(R.string.small),getString(R.string.normal),getString(R.string.large)};
            choice(R.string.touch_size,sizes,options.touchSize,i->{options.touchSize=i;save(1);});
            editorButton=entry(getString(R.string.editor_title),()->{
                editorScroll=scroll.getScrollY();
                startActivity(new Intent(this,PadEditorActivity.class));
            });
            note(getString(R.string.touch_help));
            note(getString(R.string.touch_menu));
        } else if (page==R.string.credits) {
            credits();
        } else {
            toggle(R.string.music,options.music,()->{options.music=!options.music; save(0);});
            toggle(R.string.sound,options.sound,()->{options.sound=!options.sound; save(1);});
        }
    }

    private void scrollActiveTabIntoView() {
        for (Button tab:tabs) if (tab.isSelected()) {
            tab.requestRectangleOnScreen(new android.graphics.Rect(0,0,tab.getWidth(),tab.getHeight()),true);
        }
    }

    private void language(String label,boolean chinese) {
        boolean current=options.zh==chinese;
        Button option=entry(current?"✓   "+label:label,()->{
            options.zh=chinese;
            save(chinese?1:0);
        });
        option.setSelected(current);
    }

    private void choice(int title,String[] labels,int index,IntConsumer choose) {
        entry(getString(title)+"      "+labels[index],()->{
            AlertDialog list=new AlertDialog.Builder(this).setTitle(title)
                .setSingleChoiceItems(labels,index,(dialog,which)->{
                    dialog.dismiss();
                    choose.accept(which);
                }).setNegativeButton(R.string.cancel,null).create();
            list.setOnKeyListener((dialog,key,event)->{
                boolean ok=key==KeyEvent.KEYCODE_BUTTON_A || key==KeyEvent.KEYCODE_BUTTON_START;
                if (!ok && key!=KeyEvent.KEYCODE_BUTTON_B && key!=KeyEvent.KEYCODE_BUTTON_SELECT) return false;
                if (event.getAction()==KeyEvent.ACTION_UP && !event.isCanceled()) {
                    int selected=list.getListView().hasFocus()
                        ?list.getListView().getSelectedItemPosition():-1;
                    dialog.dismiss();
                    if (ok && selected>=0) choose.accept(selected);
                }
                return true;
            });
            list.show();
        });
    }

    private void openSite(String url) {
        try {
            startActivity(new Intent(Intent.ACTION_VIEW,Uri.parse(url)).addCategory(Intent.CATEGORY_BROWSABLE));
        } catch (ActivityNotFoundException | SecurityException ex) {
            Toast.makeText(this,R.string.no_browser,Toast.LENGTH_LONG).show();
        }
    }

    private void credits() {
        ui.row(panel,ui.text("Hopmon 2.0 · Saito Games",19,Style.TEXT),0);
        note(getString(R.string.original_credits));
        note(getString(R.string.port_credits));
        try {
            String version=getPackageManager().getPackageInfo(getPackageName(),0).versionName;
            note(getPackageName()+"  ·  "+version);
        } catch (android.content.pm.PackageManager.NameNotFoundException ignored) {
            note(getPackageName());
        }
        ui.row(panel,ui.text(getString(R.string.notices),17,Style.ACCENT),16);
        license("Play!",R.string.play_role,R.raw.play_license);
        license("SDL 3.4.12",R.string.sdl_role,R.raw.sdl_license);
        license("miniz",R.string.miniz_role,R.raw.miniz_license);
        license("LLVM libc++",R.string.llvm_role,R.raw.llvm_license);
        license("HIDAPI",R.string.hid_role,R.raw.hidapi_license);
        license("yuv2rgb",R.string.yuv_role,R.raw.yuv_license);
        license("SDL",R.string.components_role,R.raw.sdl_components_license);
    }

    private void license(String name,int role,int raw) {
        Button button=entry(name+"  ·  "+getString(role),()->{
            StringBuilder text=new StringBuilder();
            try (Reader reader=new InputStreamReader(getResources().openRawResource(raw),StandardCharsets.UTF_8)) {
                char[] buffer=new char[2048];
                int count;
                while ((count=reader.read(buffer))!=-1) text.append(buffer,0,count);
            } catch (IOException ex) {
                Toast.makeText(this,R.string.notice_error,Toast.LENGTH_LONG).show();
                return;
            }
            AlertDialog notice=new AlertDialog.Builder(this).setTitle(name).setMessage(text)
                .setPositiveButton(R.string.back,null).create();
            notice.setOnKeyListener((dialog,key,event)->{
                if (key!=KeyEvent.KEYCODE_BUTTON_B && key!=KeyEvent.KEYCODE_BUTTON_SELECT
                    && key!=KeyEvent.KEYCODE_BUTTON_A && key!=KeyEvent.KEYCODE_BUTTON_START) return false;
                if (event.getAction()==KeyEvent.ACTION_UP && !event.isCanceled()) dialog.dismiss();
                return true;
            });
            notice.show();
        });
        button.setGravity(Gravity.START|Gravity.CENTER_VERTICAL);
    }

    private void toggle(int label,boolean on,Runnable click) {
        Button b=entry(getString(label)+"      "+getString(on?R.string.on:R.string.off),click);
        b.setSelected(on);
    }

    private void save(int index) {
        int position=scroll.getScrollY();
        if (!options.save()) {
            Toast.makeText(this,R.string.failed_save,Toast.LENGTH_SHORT).show();
            options=new Options(this);
        }
        options.applyLanguage(this);
        render();
        scroll.scrollTo(0,position);
        focusControl(panel.getChildAt(index));
    }

    private void choose() {
        Intent picker=new Intent(Intent.ACTION_OPEN_DOCUMENT)
            .addCategory(Intent.CATEGORY_OPENABLE).setType("*/*")
            .addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
        try {
            startActivityForResult(picker,PICK_ZIP);
        } catch (ActivityNotFoundException e) {
            error=e.getMessage();
            render();
        }
    }

    private void launch() {
        if (GameFiles.busy(this)) { render(); return; }
        startActivity(LauncherActivity.game(this));
        finish();
    }

    @Override protected void onActivityResult(int request,int result,Intent data) {
        super.onActivityResult(request,result,data);
        if (request!=PICK_ZIP || result!=RESULT_OK || data==null || data.getData()==null || importing) return;
        Uri uri=data.getData();
        if (!ContentResolver.SCHEME_CONTENT.equals(uri.getScheme())) {error=getString(R.string.wrong_zip); render(); return;}
        importing=true;
        error=null;
        render();
        new Thread(()->{
            String resultMessage=install(uri);
            runOnUiThread(()->{
                importing=false;
                if (isFinishing()||isDestroyed()) return;
                if (!"".equals(resultMessage)) error=resultMessage==null?getString(R.string.failed):resultMessage;
                render();
                if (first && error==null && hasWindowFocus()) launch();
                else focusControl(firstControl);
            });
        },"Hopmon import").start();
    }

    // Read the app-scoped grant while it is valid. Bound even non-seekable providers.
    private String install(Uri uri) {
        try (GameFiles session=new GameFiles(this)) {
            if (!session.acquired) return getString(R.string.in_use);
            File tmp=new File(getFilesDir(),".import.zip");
            try {
                try (InputStream in=getContentResolver().openInputStream(uri);
                        OutputStream out=new FileOutputStream(tmp)) {
                    if (in==null) return getString(R.string.failed);
                    byte[] buf=new byte[64*1024];
                    int n,total=0;
                    while ((n=in.read(buf))!=-1) {
                        total+=n;
                        if (total>ZIP_SIZE || n==0) return getString(R.string.wrong_zip);
                        out.write(buf,0,n);
                    }
                    if (total!=ZIP_SIZE) return getString(R.string.wrong_zip);
                }
                System.loadLibrary("c++_shared");
                System.loadLibrary("SDL3");
                System.loadLibrary("main");
                String result=importZip(tmp.getAbsolutePath());
                if (result!=null && result.startsWith("ZIP SHA-1 mismatch")) return getString(R.string.wrong_zip);
                return result;
            } finally {
                if (tmp.exists() && !tmp.delete()) android.util.Log.w("Hopmon","Cannot clear temporary ZIP");
            }
        } catch (IOException | RuntimeException | LinkageError e) {
            return e.toString();
        }
    }
}
