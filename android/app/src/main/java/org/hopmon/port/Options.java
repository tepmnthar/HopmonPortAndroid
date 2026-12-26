package org.hopmon.port;

import android.content.Context;
import android.content.res.Configuration;
import android.content.res.Resources;
import android.util.AtomicFile;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.util.Properties;
import java.util.Locale;

/** One writer in the settings process. The SDL process reads a snapshot on resume. */
final class Options {
    static final String[] MODES = {"auto", "original", "1:1", "4:3", "16:9"};
    private static final String[] SIZES = {"small", "normal", "large"};
    private static final float[] SCALES = {.85f, 1f, 1.15f};
    int display = 0;
    int touchSize = 1;
    final PadLayout layout=new PadLayout();
    boolean zh, touch;
    boolean fireB, fps, sound = true, music = true;
    private final AtomicFile file;

    Options(Context context) {
        file = new AtomicFile(new File(context.getFilesDir(), "options.properties"));
        try (java.io.InputStream in = file.openRead()) {
            Properties p = new Properties();
            p.load(in);
            layout.read(p);
            for (int i = 0; i < MODES.length; ++i)
                if (MODES[i].equals(p.getProperty("display"))) display = i;
            fireB = "B".equals(p.getProperty("fire"));
            fps = Boolean.parseBoolean(p.getProperty("fps"));
            sound = Boolean.parseBoolean(p.getProperty("sound", "true"));
            music = Boolean.parseBoolean(p.getProperty("music", "true"));
            zh = "zh-CN".equals(p.getProperty("language"));
            touch = Boolean.parseBoolean(p.getProperty("touch"));
            String size=p.getProperty("touch.size");
            if (size==null) {
                // 0.2.1 stored two sizes. Keep the only customized size, or their
                // common choice. Conflicting custom choices fall back to Medium.
                String a=p.getProperty("touch.square","normal");
                String b=p.getProperty("touch.wide","normal");
                if (a.equals(b) || "normal".equals(b)) size=a;
                else if ("normal".equals(a)) size=b;
            }
            for (int i=0; i<SIZES.length; i++)
                if (SIZES[i].equals(size)) touchSize=i;
        } catch (IOException | IllegalArgumentException ignored) {
            // The first launch uses the default settings.
        }
    }

    float touchScale() {
        return SCALES[touchSize];
    }

    private Locale language() { return zh ? Locale.SIMPLIFIED_CHINESE : Locale.US; }

    // Both Android processes choose the same explicit locale, even on the first run.
    static Context localized(Context base) {
        Configuration override = new Configuration();
        override.setLocale(new Options(base).language());
        return base.createConfigurationContext(override);
    }

    // Only update this activity's localized resources. Recreating SDLActivity
    // would destroy the level being played in the other process.
    @SuppressWarnings("deprecation")
    boolean applyLanguage(Context context) {
        Resources res = context.getResources();
        Configuration config = new Configuration(res.getConfiguration());
        if (language().equals(config.getLocales().get(0))) return false;
        config.setLocale(language());
        res.updateConfiguration(config,res.getDisplayMetrics());
        return true;
    }

    boolean save() {
        Properties p = new Properties();
        p.setProperty("display", MODES[display]);
        p.setProperty("fire", fireB ? "B" : "A");
        p.setProperty("fps", Boolean.toString(fps));
        p.setProperty("sound", Boolean.toString(sound));
        p.setProperty("music", Boolean.toString(music));
        p.setProperty("language", zh ? "zh-CN" : "en");
        p.setProperty("touch", Boolean.toString(touch));
        layout.write(p);
        p.setProperty("touch.size", SIZES[touchSize]);
        FileOutputStream out = null;
        try {
            out = file.startWrite();
            p.store(out, "Hopmon");
            file.finishWrite(out);
            return true;
        } catch (IOException e) {
            if (out != null) file.failWrite(out);
            return false;
        }
    }
}
