package ru.tiflocomp.tts.captain;

import android.app.Activity;
import android.content.ActivityNotFoundException;
import android.content.Intent;
import android.os.Bundle;
import android.widget.Toast;

public class CaptainActivity extends Activity {
    private static final String ACTION_TTS_SETTINGS = "com.android.settings.TTS_SETTINGS";

    @Override public void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.main);
        findViewById(R.id.engineSettings).setOnClickListener(view ->
            startActivity(new Intent(this, TtsSettingsActivity.class)));
        findViewById(R.id.ttsSettings).setOnClickListener(view -> {
            try {
                startActivity(new Intent(ACTION_TTS_SETTINGS));
            } catch (ActivityNotFoundException e) {
                Toast.makeText(this, R.string.no_settings, Toast.LENGTH_LONG).show();
            }
        });
    }
}
