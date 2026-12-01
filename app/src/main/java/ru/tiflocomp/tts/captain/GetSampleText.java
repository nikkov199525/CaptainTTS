package ru.tiflocomp.tts.captain;

import android.app.Activity;
import android.content.Intent;
import android.content.res.Configuration;
import android.os.Bundle;
import android.speech.tts.TextToSpeech;
import java.util.Locale;

public class GetSampleText extends Activity {
    @Override protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        Intent request = getIntent();
        String language = request == null ? null : request.getStringExtra("language");
        if (language == null) language = Locale.getDefault().getLanguage();
        String code = language.split("[-_]", 2)[0].toLowerCase(Locale.ROOT);
        Locale locale = new Locale("rus".equals(code) || "ru".equals(code) ? "ru"
            : "ukr".equals(code) || "uk".equals(code) ? "uk" : "en");
        Configuration config = new Configuration(getResources().getConfiguration());
        config.setLocale(locale);
        String text = createConfigurationContext(config).getString(R.string.sample_text, locale.getDisplayName(locale));
        setResult(TextToSpeech.LANG_AVAILABLE, new Intent().putExtra(TextToSpeech.Engine.EXTRA_SAMPLE_TEXT, text));
        finish();
    }
}
