// The Java half of the game on a phone. SDL's own activity does nearly everything: the window, the fingers, the sound. This
// adds what the C++ side can't do by itself: buzz, put a picture into the gallery, speak. src/platform/phone.cpp calls these
// functions by their names, always from the game's own thread.
package io.github.aarushhdixitt.tachyon;

import android.content.ContentResolver;
import android.content.ContentValues;
import android.content.Context;
import android.database.Cursor;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Environment;
import android.os.VibrationEffect;
import android.os.Vibrator;
import android.provider.MediaStore;
import android.provider.OpenableColumns;
import android.speech.tts.TextToSpeech;
import android.speech.tts.Voice;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import java.util.Locale;
import org.libsdl.app.SDLActivity;

public class Game extends SDLActivity {
    private TextToSpeech speech;
    private volatile boolean canSpeak;
    private String wearing = "?";

    @Override protected String[] getLibraries() { return new String[] {"main"}; } // SDL is inside the game's own library

    @Override protected void onCreate(Bundle saved) {
        super.onCreate(saved);
        speech = new TextToSpeech(getApplicationContext(), status -> canSpeak = status == TextToSpeech.SUCCESS); // takes a moment, so it starts early
    }

    @Override protected void onDestroy() {
        if (speech != null) speech.shutdown();
        super.onDestroy();
    }

    // How many pixels make a point. SDL only asks at the start, but it changes with Android's "Display size", or when a folding phone opens
    public float zoom() {
        return getResources().getDisplayMetrics().densityDpi / 160f;
    }

    // How long to wait, to buzz, to wait, to buzz ... in thousandths of a second
    public void buzz(long[] pattern) {
        Vibrator motor = (Vibrator) getSystemService(Context.VIBRATOR_SERVICE);
        if (motor != null && motor.hasVibrator()) motor.vibrate(VibrationEffect.createWaveform(pattern, -1));
    }

    public boolean keepPicture(String file, String name) throws Exception {
        if (Build.VERSION.SDK_INT < 29) { // older phones: into the game's own pictures folder, which needs no permission
            File folder = getExternalFilesDir(Environment.DIRECTORY_PICTURES);
            if (folder == null) return false;
            try (InputStream in = new FileInputStream(file); OutputStream out = new FileOutputStream(new File(folder, name))) { copy(in, out); }
            return true;
        }
        ContentResolver gallery = getContentResolver();
        ContentValues about = new ContentValues();
        about.put(MediaStore.MediaColumns.DISPLAY_NAME, name);
        about.put(MediaStore.MediaColumns.MIME_TYPE, "image/png");
        about.put(MediaStore.MediaColumns.RELATIVE_PATH, Environment.DIRECTORY_PICTURES + "/Schrodingers Bullet Hell");
        Uri place = gallery.insert(MediaStore.Images.Media.EXTERNAL_CONTENT_URI, about);
        if (place == null) return false;
        try (InputStream in = new FileInputStream(file); OutputStream out = gallery.openOutputStream(place)) { copy(in, out); }
        catch (Exception e) { gallery.delete(place, null, null); throw e; }
        return true;
    }

    private static void copy(InputStream in, OutputStream out) throws Exception {
        byte[] some = new byte[65536];
        for (int n; (n = in.read(some)) > 0;) out.write(some, 0, n);
    }

    public String nameOf(String address) {
        try (Cursor c = getContentResolver().query(Uri.parse(address), new String[] {OpenableColumns.DISPLAY_NAME}, null, null, null)) {
            return c != null && c.moveToFirst() ? c.getString(0) : "";
        }
    }

    // The announcer. voice: one of voices(), or "" for an English one
    public void speak(String text, String voice, float volume) {
        if (!canSpeak) return;
        if (!voice.equals(wearing)) {
            wearing = voice;
            speech.setLanguage(Locale.UK);
            for (Voice v : installed()) if (v.getName().equals(voice)) speech.setVoice(v);
            speech.setPitch(0.85f); // a little deeper than usual
        }
        Bundle how = new Bundle();
        how.putFloat(TextToSpeech.Engine.KEY_PARAM_VOLUME, volume);
        speech.speak(text, TextToSpeech.QUEUE_FLUSH, how, "cat");
    }

    public String voices() {
        StringBuilder all = new StringBuilder();
        for (Voice v : installed()) all.append(v.getName()).append('\n');
        return all.toString();
    }

    private List<Voice> installed() { // the English ones that work without the internet
        List<Voice> out = new ArrayList<>();
        if (!canSpeak || speech.getVoices() == null) return out;
        for (Voice v : speech.getVoices()) if (v.getLocale().getLanguage().equals("en") && !v.isNetworkConnectionRequired()) out.add(v);
        Collections.sort(out, (a, b) -> a.getName().compareTo(b.getName()));
        return out;
    }
}
