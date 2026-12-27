package android.content;

import android.content.res.Configuration;
import android.content.res.Resources;
import java.io.File;

public class Context {
    private final Resources resources = new Resources();
    public Resources getResources() { return resources; }
    public File getFilesDir() { return new File("."); }
    public Context createConfigurationContext(Configuration c) {
        Context local = new Context();
        local.resources.updateConfiguration(c, resources.getDisplayMetrics());
        return local;
    }
}
