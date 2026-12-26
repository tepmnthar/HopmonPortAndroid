package org.hopmon.port;
import android.content.Context;
import java.io.File;
import java.io.IOException;
import java.io.RandomAccessFile;
import java.nio.channels.OverlappingFileLockException;

/** The lock spans activity changes but is released even on process death. */
final class GameFiles implements AutoCloseable {
    private final RandomAccessFile handle;
    final boolean acquired;
    GameFiles(Context context) throws IOException {
        handle = new RandomAccessFile(new File(context.getFilesDir(), ".session"), "rw");
        boolean owned;
        try {
            owned = handle.getChannel().tryLock()!=null;
        } catch (OverlappingFileLockException busy) {
            owned=false;
        } catch (IOException e) {
            close();
            throw e;
        }
        acquired=owned;
    }
    static boolean busy(Context context) {
        try (GameFiles test = new GameFiles(context)) {
            return !test.acquired;
        } catch (IOException e) {
            return true;
        }
    }
    @Override public void close() {
        try { handle.close(); } catch (IOException ignored) {}
    }
}
