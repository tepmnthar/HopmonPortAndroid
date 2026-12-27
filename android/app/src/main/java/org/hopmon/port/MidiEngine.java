package org.hopmon.port;

import android.content.Context;
import android.media.AudioAttributes;
import android.media.MediaPlayer;
import android.util.Log;
import android.widget.Toast;
import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;

/** Main thread only. A delayed prepare must never start an obsolete song. */
final class MidiEngine {
    private final Context context;
    private MediaPlayer player;
    private int current=-1;
    private boolean ready,active,reported;

    MidiEngine(Context context) { this.context=context; }

    void play(int id) {
        if (id==current) return;
        release();
        if (id<0 || id>3) return;
        current=id;
        File file=new File(context.getFilesDir(),"HopmonData/Music0"+(id+1)+".mid");
        try (FileInputStream stream=new FileInputStream(file)) {
            player=new MediaPlayer();
            player.setAudioAttributes(new AudioAttributes.Builder()
                .setContentType(AudioAttributes.CONTENT_TYPE_MUSIC)
                .setUsage(AudioAttributes.USAGE_GAME).build());
            player.setDataSource(stream.getFD());
            player.setLooping(true);
            player.setOnPreparedListener(p->{
                if (p!=player) return;
                ready=true;
                setActive(active);
            });
            player.setOnErrorListener((p,what,extra)->{
                if (p==player) fail("MediaPlayer "+what+"/"+extra);
                return true;
            });
            player.prepareAsync();
        } catch (IOException | RuntimeException e) {
            fail(e.toString());
        }
    }

    void setActive(boolean running) {
        active=running;
        if (!ready || player==null) return;
        try {
            if (active && !player.isPlaying()) player.start();
            else if (!active && player.isPlaying()) player.pause();
        } catch (IllegalStateException e) {
            fail(e.toString());
        }
    }

    private void fail(String reason) {
        Log.w("Hopmon","MIDI "+current+"  "+reason);
        release();
        if (!reported) Toast.makeText(context,R.string.failed_music,Toast.LENGTH_LONG).show();
        reported=true;
    }

    void release() {
        ready=false;
        current=-1;
        if (player!=null) { player.release(); player=null; }
    }
}
