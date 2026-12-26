package org.hopmon.port;

import android.app.Activity;
import android.content.Intent;
import android.os.Bundle;
import java.io.File;

/** Normal launches and the static Settings shortcut have distinct destinations. */
public final class LauncherActivity extends Activity {
    static Intent game(Activity from) {
        return new Intent(from, GameActivity.class)
            .addFlags(Intent.FLAG_ACTIVITY_CLEAR_TOP | Intent.FLAG_ACTIVITY_SINGLE_TOP);
    }

    @Override protected void onCreate(Bundle state) {
        super.onCreate(state);
        if (new File(getFilesDir(), "HopmonData").isDirectory()) {
            startActivity(game(this));
        } else {
            startActivity(new Intent(this, SettingsActivity.class).putExtra("first", true));
        }
        finish();
    }
}
