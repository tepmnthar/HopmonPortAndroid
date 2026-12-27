package android.content.res;

import java.util.List;
import java.util.Locale;

public class Configuration {
    private Locale locale = Locale.SIMPLIFIED_CHINESE;
    public Configuration() {}
    public Configuration(Configuration c) { locale = c.locale; }
    public List<Locale> getLocales() { return List.of(locale); }
    public void setLocale(Locale l) { locale = l; }
}
