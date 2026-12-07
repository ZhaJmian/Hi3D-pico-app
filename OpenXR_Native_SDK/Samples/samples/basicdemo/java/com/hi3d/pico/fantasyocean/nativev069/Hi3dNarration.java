package com.hi3d.pico.fantasyocean.nativev069;

import android.content.Context;
import android.content.SharedPreferences;
import android.content.res.AssetFileDescriptor;
import android.media.AudioAttributes;
import android.media.MediaPlayer;
import android.os.Handler;
import android.os.Looper;
import android.util.Log;
import java.io.IOException;
import java.util.concurrent.atomic.AtomicInteger;

/** Keeps an active line and its transport position across XR lifecycle interruptions. */
public final class Hi3dNarration {
    private static final String TAG = "Hi3dNarration";
    private static final Handler main = new Handler(Looper.getMainLooper());
    private static final AtomicInteger submitted = new AtomicInteger();
    private static final Runnable heartbeat = Hi3dNarration::heartbeat;
    private static MediaPlayer player;
    private static Context assets;
    private static String active, pending;
    private static volatile boolean busy;
    private static boolean paused = true, prepared, seeking, started;
    private static int offsetMs, retries;
    private Hi3dNarration() {}

    private static void submit(Runnable action) {
        submitted.incrementAndGet();
        if (!main.post(() -> {
            try { action.run(); } finally { submitted.decrementAndGet(); }
        })) submitted.decrementAndGet();
    }

    private static SharedPreferences journal(Context c) {
        return c.getSharedPreferences("hi3d-narration-resume", Context.MODE_PRIVATE);
    }

    public static String restore(Context context) {
        final Context app = context.getApplicationContext();
        final SharedPreferences state = journal(app);
        final String path = state.getString("clip", "");
        if (!path.matches("ocean/hi3d-guide-[a-z-]+\\.wav")) return "";
        final int saved = Math.max(0, state.getInt("position", 0));
        submit(() -> {
            assets = app;
            if (active != null) return;
            active = path;
            offsetMs = saved;
            retries = 0;
            busy = true;
            if (!paused) open();
        });
        return path;
    }

    public static void play(Context context, String path) {
        submit(() -> {
            assets = context.getApplicationContext();
            pending = path;
            busy = true;
            if (active == null) advance();
        });
    }

    public static boolean isBusy() { return busy || submitted.get() > 0; }

    public static void setPaused(boolean value) {
        main.post(() -> {
            if (paused == value) return;
            paused = value;
            if (active == null) return;
            if (paused) {
                main.removeCallbacks(heartbeat);
                if (player != null && started) {
                    samplePosition();
                    try {
                        player.pause();
                        started = false;
                        samplePosition();
                    } catch (IllegalStateException ex) {
                        recover(ex);
                    }
                }
                checkpoint();
            } else if (player == null) {
                open();
            } else {
                startIfReady();
            }
        });
    }

    public static void stop(Context context) {
        submit(() -> {
            assets = context.getApplicationContext();
            clearPlayer();
            active = pending = null;
            offsetMs = 0;
            busy = false;
            checkpoint();
        });
    }

    private static void checkpoint() {
        if (assets == null) return;
        SharedPreferences.Editor e = journal(assets).edit();
        if (active == null) e.remove("clip").remove("position");
        else e.putString("clip", active).putInt("position", offsetMs);
        e.apply();
    }

    private static void samplePosition() {
        if (player == null || !prepared || seeking) return;
        try { offsetMs = Math.max(0, player.getCurrentPosition()); }
        catch (IllegalStateException ignored) { }
    }

    private static void heartbeat() {
        if (!started || paused || active == null) return;
        samplePosition();
        checkpoint();
        main.postDelayed(heartbeat, 1250);
    }

    private static void clearPlayer() {
        main.removeCallbacks(heartbeat);
        if (player != null) { player.release(); player = null; }
        started = prepared = seeking = false;
    }

    private static void advance() {
        clearPlayer();
        active = pending;
        pending = null;
        offsetMs = retries = 0;
        busy = active != null;
        checkpoint();
        if (busy && !paused) open();
    }

    private static void recover(RuntimeException error) {
        Log.w(TAG, "Reopening narration at " + offsetMs + " ms", error);
        clearPlayer();
        checkpoint();
        if (retries++ == 0) { if (!paused) open(); }
        else advance();
    }

    private static void startIfReady() {
        if (paused || !prepared || seeking || started || player == null) return;
        try {
            player.start();
            started = true;
            Log.i(TAG, "Narration playing from " + offsetMs + " ms");
            main.removeCallbacks(heartbeat);
            main.postDelayed(heartbeat, 1250);
        } catch (IllegalStateException ex) {
            recover(ex);
        }
    }

    private static void open() {
        if (paused || active == null || player != null) return;
        try (AssetFileDescriptor afd = assets.getAssets().openFd(active)) {
            player = new MediaPlayer();
            player.setAudioAttributes(new AudioAttributes.Builder()
                    .setUsage(AudioAttributes.USAGE_MEDIA)
                    .setContentType(AudioAttributes.CONTENT_TYPE_SPEECH).build());
            player.setDataSource(afd.getFileDescriptor(), afd.getStartOffset(), afd.getLength());
            player.setOnPreparedListener(p -> {
                if (p != player) return;
                prepared = true;
                try {
                    offsetMs = Math.min(offsetMs, Math.max(0, p.getDuration() - 120));
                    if (offsetMs > 0) {
                        seeking = true;
                        p.seekTo(offsetMs, MediaPlayer.SEEK_CLOSEST);
                    } else startIfReady();
                } catch (IllegalStateException ex) { recover(ex); }
            });
            player.setOnSeekCompleteListener(p -> {
                if (p != player) return;
                seeking = false;
                startIfReady();
            });
            player.setOnCompletionListener(p -> { if (p == player) advance(); });
            player.setOnErrorListener((p, what, extra) -> {
                if (p == player) recover(new IllegalStateException(what + "/" + extra));
                return true;
            });
            player.prepareAsync();
        } catch (IOException | RuntimeException ex) {
            Log.e(TAG, "Could not load narration asset", ex);
            advance();
        }
    }
}
