package ru.tiflocomp.tts.captain;

import android.app.Activity;
import android.content.Intent;
import android.os.Bundle;
import android.speech.tts.TextToSpeech;
import java.util.ArrayList;
import java.util.Arrays;

public class CheckVoiceData extends Activity {
    @Override protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        Intent result = new Intent()
            .putExtra(TextToSpeech.Engine.EXTRA_VOICE_DATA_ROOT_DIRECTORY, VoiceData.bundledRoot(this).getAbsolutePath())
            .putStringArrayListExtra(TextToSpeech.Engine.EXTRA_AVAILABLE_VOICES,
                new ArrayList<>(Arrays.asList("rus", "eng", "ukr")))
            .putStringArrayListExtra(TextToSpeech.Engine.EXTRA_UNAVAILABLE_VOICES, new ArrayList<>());
        setResult(TextToSpeech.Engine.CHECK_VOICE_DATA_PASS, result);
        finish();
    }
}
