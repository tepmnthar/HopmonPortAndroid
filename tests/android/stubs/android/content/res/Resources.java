package android.content.res;

public class Resources {
    private Configuration config = new Configuration();
    public Configuration getConfiguration() { return config; }
    public void updateConfiguration(Configuration c, Resources metrics) {
        config = c;
        density = metrics.density;
    }
    public float density = 2;
    public Resources getDisplayMetrics() { return this; }
}
