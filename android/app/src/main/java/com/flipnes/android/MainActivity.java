package com.flipnes.android;

import android.app.Activity;
import android.content.Context;
import android.content.Intent;
import android.graphics.*;
import android.media.*;
import android.os.Bundle;
import android.view.*;
import android.widget.Toast;
import java.io.*;
import java.util.Arrays;

public class MainActivity extends Activity {
    static { System.loadLibrary("flipnes"); }
    static native void init(int rate);
    static native String load(byte[] rom);
    static native int frame(int keys, Bitmap bmp, short[] out);
    static native byte[] getSram();
    static native void setSram(byte[] data);

    private final Object lock = new Object();
    private final Bitmap screen = Bitmap.createBitmap(256, 240, Bitmap.Config.ARGB_8888);
    private volatile int keys;
    private volatile boolean active;
    private boolean loaded;
    private File save;
    private Thread thread;
    private Pad view;

    @Override public void onCreate(Bundle b) {
        super.onCreate(b);
        init(48000);
        view = new Pad(this);
        setContentView(view);
    }

    @Override public void onResume() {
        super.onResume();
        active = true;
        thread = new Thread(this::run);
        thread.start();
    }

    @Override public void onPause() {
        active = false;
        try { thread.join(); } catch (InterruptedException ignored) {}
        writeSave();
        keys = 0;
        super.onPause();
    }

    // Blocking audio writes set the emulation speed.
    private void run() {
        int min = AudioTrack.getMinBufferSize(48000, AudioFormat.CHANNEL_OUT_MONO, AudioFormat.ENCODING_PCM_16BIT);
        AudioTrack track = new AudioTrack(AudioManager.STREAM_MUSIC, 48000, AudioFormat.CHANNEL_OUT_MONO,
                AudioFormat.ENCODING_PCM_16BIT, Math.max(min, 6400), AudioTrack.MODE_STREAM);
        track.play();
        short[] buf = new short[4096];
        while (active) {
            int n = 0;
            synchronized (lock) { if (loaded) n = frame(keys, screen, buf); }
            view.postInvalidate();
            if (n > 0) track.write(buf, 0, n);
            else try { Thread.sleep(16); } catch (InterruptedException e) { break; }
        }
        track.release();
    }

    private void writeSave() {
        synchronized (lock) {
            byte[] s = loaded ? getSram() : null;
            if (s == null) return;
            try (FileOutputStream o = new FileOutputStream(save)) { o.write(s); }
            catch (IOException e) { toast("Could not write the save file"); }
        }
    }

    private static byte[] readAll(InputStream in) throws IOException {
        try (InputStream i = in; ByteArrayOutputStream o = new ByteArrayOutputStream()) {
            byte[] b = new byte[65536];
            for (int n; (n = i.read(b)) > 0; ) {
                o.write(b, 0, n);
                if (o.size() > 16 << 20) throw new IOException("File is too large");
            }
            return o.toByteArray();
        }
    }

    private void toast(String s) { Toast.makeText(this, s, Toast.LENGTH_LONG).show(); }

    @Override protected void onActivityResult(int req, int res, Intent data) {
        if (res != RESULT_OK || data == null) return;
        try {
            byte[] rom = readAll(getContentResolver().openInputStream(data.getData()));
            writeSave();
            synchronized (lock) {
                String err = load(rom);
                loaded = err == null;
                if (err != null) { toast(err); return; }
                save = new File(getFilesDir(), Integer.toHexString(Arrays.hashCode(rom)) + ".sav");
                if (save.exists()) setSram(readAll(new FileInputStream(save)));
            }
        } catch (IOException e) { toast(e.getMessage()); }
    }

    // Picture plus touch controls. Button order matches the core's pad bits.
    private class Pad extends View {
        private final String[] names = {"A", "B", "SELECT", "START", "\u25B2", "\u25BC", "\u25C0", "\u25B6", "OPEN"};
        private final RectF[] r = new RectF[9];
        private final Rect dst = new Rect();
        private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG), sharp = new Paint();

        Pad(Context c) { super(c); p.setTextAlign(Paint.Align.CENTER); }

        private void put(int i, float x, float y, float w, float h) { r[i] = new RectF(x - w / 2, y - h / 2, x + w / 2, y + h / 2); }

        @Override protected void onSizeChanged(int w, int h, int ow, int oh) {
            float u = Math.min(w, h) / 8f;
            boolean tall = h > w;
            int sh = tall ? w * 240 / 256 : h, sw = tall ? w : h * 256 / 240;
            int x = (w - sw) / 2, y = tall ? (int) u : 0;
            dst.set(x, y, x + sw, y + sh);
            float cy = h - 2.5f * u, dx = 1.8f * u;
            put(0, w - u, cy - .4f * u, 1.4f * u, 1.4f * u);
            put(1, w - 2.6f * u, cy + .4f * u, 1.4f * u, 1.4f * u);
            put(2, w / 2f - .8f * u, h - .5f * u, 1.4f * u, .7f * u);
            put(3, w / 2f + .8f * u, h - .5f * u, 1.4f * u, .7f * u);
            put(4, dx, cy - u, u, u);
            put(5, dx, cy + u, u, u);
            put(6, dx - u, cy, u, u);
            put(7, dx + u, cy, u, u);
            put(8, w - u, .5f * u, 1.6f * u, .7f * u);
            p.setTextSize(u * .35f);
        }

        @Override protected void onDraw(Canvas c) {
            c.drawBitmap(screen, null, dst, sharp);
            for (int i = 0; i < 9; i++) {
                p.setColor(0x60888888);
                c.drawRoundRect(r[i], 20, 20, p);
                p.setColor(0xCCFFFFFF);
                c.drawText(names[i], r[i].centerX(), r[i].centerY() + p.getTextSize() / 3, p);
            }
        }

        @Override public boolean onTouchEvent(MotionEvent e) {
            int a = e.getActionMasked(), k = 0;
            for (int j = 0; j < e.getPointerCount(); j++) {
                boolean up = a == MotionEvent.ACTION_UP || a == MotionEvent.ACTION_CANCEL
                        || (a == MotionEvent.ACTION_POINTER_UP && j == e.getActionIndex());
                if (up) continue;
                for (int i = 0; i < 8; i++) if (r[i].contains(e.getX(j), e.getY(j))) k |= 1 << i;
            }
            keys = k;
            if (a == MotionEvent.ACTION_UP && r[8].contains(e.getX(), e.getY())) {
                Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
                i.addCategory(Intent.CATEGORY_OPENABLE);
                i.setType("*/*");
                startActivityForResult(i, 1);
            }
            return true;
        }
    }
}
