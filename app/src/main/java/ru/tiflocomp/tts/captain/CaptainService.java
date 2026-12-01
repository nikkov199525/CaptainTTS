package ru.tiflocomp.tts.captain;

import android.content.SharedPreferences;
import android.media.AudioFormat;
import android.os.Build;
import android.speech.tts.SynthesisCallback;
import android.speech.tts.SynthesisRequest;
import android.speech.tts.TextToSpeech;
import android.speech.tts.TextToSpeechService;
import android.util.Log;
import java.io.File;
import java.nio.charset.StandardCharsets;

public final class CaptainService extends TextToSpeechService {
    private static final String TAG = "CaptainTTS";
    private volatile String[] language = {"rus", "", "latin"};
    private boolean ngReady;

    private boolean initializeNg() {
        if (ngReady) return true;
        try {
            ngReady = NativeEngine.initialize(VoiceData.install(this).getAbsolutePath().getBytes(StandardCharsets.UTF_8));
            if (!ngReady) Log.e(TAG, "eSpeak NG initialization failed");
        } catch (Exception e) {
            Log.e(TAG, "Cannot install eSpeak NG voice data", e);
        }
        return ngReady;
    }
    @Override protected String[] onGetLanguage() { return language.clone(); }
    @Override protected int onIsLanguageAvailable(String lang, String country, String variant) {
        return "rus".equals(lang) || "ukr".equals(lang) || "eng".equals(lang)
            ? TextToSpeech.LANG_AVAILABLE : TextToSpeech.LANG_NOT_SUPPORTED;
    }
    @Override protected int onLoadLanguage(String lang, String country, String variant) {
        int result = onIsLanguageAvailable(lang, country, variant);
        if (result >= 0) language = new String[]{lang, country == null ? "" : country, variant == null ? "" : variant};
        return result;
    }
    @Override protected void onStop() {
        try {
            NativeEngine.stop();
        } catch (LinkageError e) {
            Log.e(TAG, "Cannot stop the native engine", e);
        }
    }

    @Override protected void onSynthesizeText(SynthesisRequest request, SynthesisCallback callback) {
        try {
            synthesize(request, callback);
        } catch (RuntimeException | LinkageError e) {
            Log.e(TAG, "Synthesis failed", e);
            callback.error();
        } finally {
            callback.done();
        }
    }
    static int numberMode(SharedPreferences preferences) {
        if (preferences == null) return 4;
        try { return Integer.parseInt(preferences.getString("default_nummode", "4")); }
        catch (NumberFormatException | ClassCastException e) { return 4; }
    }
    static int punctuation(SharedPreferences preferences) {
        String value = preferences == null ? "none" : preferences.getString("default_punctuation", "none");
        return "all".equals(value) ? 3 : "most".equals(value) ? 2 : "some".equals(value) ? 1 : 0;
    }
    private void synthesize(SynthesisRequest request, SynthesisCallback callback) {
        final long token = NativeEngine.token();
        if (onIsLanguageAvailable(request.getLanguage(), request.getCountry(), request.getVariant()) < 0) {
            callback.error(); return;
        }
        language = new String[]{request.getLanguage(), request.getCountry(), request.getVariant()};
        // Credential-protected data becomes available after the first unlock.
        boolean unlocked = VoiceData.isUserUnlocked(this);
        SharedPreferences preferences = unlocked ? VoiceData.preferences(this) : null;
        File dictionaries = unlocked ? DictionaryData.root(this) : null;
        byte[] dictionaryPath = dictionaries != null && dictionaries.isDirectory()
            ? dictionaries.getAbsolutePath().getBytes(StandardCharsets.UTF_8) : null;
        boolean pseudo = preferences != null && preferences.getBoolean("default_pseudo", false);
        String text = Build.VERSION.SDK_INT >= 21 ? request.getCharSequenceText().toString() : request.getText();
        boolean english = "eng".equals(request.getLanguage());
        boolean englishThroughNg = preferences != null && preferences.getBoolean("english_espeak_ng", false)
            && (english || dictionaryPath != null || hasLatinText(text)) && initializeNg();
        String voice = "ukr".equals(request.getLanguage()) ? "captain-uk"
            : english && englishThroughNg ? "espeak-en" : "captain-ru";
        if (NativeEngine.token() != token) return;
        if (callback.start(22050, AudioFormat.ENCODING_PCM_16BIT, 1) != TextToSpeech.SUCCESS) return;
        final int max = callback.getMaxBufferSize() & ~1;
        if (max <= 0) { callback.error(); return; }
        int status = NativeEngine.synthesize(text.getBytes(StandardCharsets.UTF_8), dictionaryPath, DictionaryData.revision(), voice,
                Math.max(20, Math.min(500, request.getSpeechRate())), Math.max(50, Math.min(200, request.getPitch())),
                numberMode(preferences), punctuation(preferences), pseudo, englishThroughNg,
                englishThroughNg ? preferences.getString("espeak_language", "en") : null,
                englishThroughNg ? preferences.getString("espeak_voice", "") : null,
                token, (pcm, length) -> {
                    for (int offset = 0; offset < length; offset += max) {
                        if (NativeEngine.token() != token) return false;
                        int count = Math.min(max, length - offset);
                        if (callback.audioAvailable(pcm, offset, count) != TextToSpeech.SUCCESS) return false;
                    }
                    return true;
                });
        if (NativeEngine.token() != token || status == 1) return;
        if (status != 0) callback.error();
    }

    private static boolean hasLatinText(String text) {
        for (int index = 0; index < text.length(); index++) {
            char character = text.charAt(index);
            if ((character >= 'A' && character <= 'Z') || (character >= 'a' && character <= 'z')) return true;
        }
        return false;
    }
}
