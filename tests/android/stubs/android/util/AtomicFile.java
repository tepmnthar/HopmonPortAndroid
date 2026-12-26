package android.util;

import java.io.*;

// The host exercises the options format. Crash recovery belongs to Android's AtomicFile.
public class AtomicFile {
    private final File file;
    public AtomicFile(File file) { this.file = file; }
    public InputStream openRead() throws IOException { return new FileInputStream(file); }
    public FileOutputStream startWrite() throws IOException { return new FileOutputStream(file); }
    public void finishWrite(FileOutputStream out) throws IOException { out.close(); }
    public void failWrite(FileOutputStream out) { throw new AssertionError("Options write failed"); }
}
