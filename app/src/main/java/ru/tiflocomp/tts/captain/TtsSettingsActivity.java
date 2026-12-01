package ru.tiflocomp.tts.captain;

import android.app.AlertDialog;
import android.content.ActivityNotFoundException;
import android.content.ClipData;
import android.content.Context;
import android.content.Intent;
import android.net.Uri;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.preference.ListPreference;
import android.preference.PreferenceActivity;
import android.widget.Toast;
import java.io.IOException;
import java.util.ArrayList;
import java.util.List;
import java.util.concurrent.Executor;
import java.util.concurrent.Executors;

public class TtsSettingsActivity extends PreferenceActivity {
    private static final int IMPORT_DICTIONARIES = 40;
    private static final Executor DICTIONARY_WORK = Executors.newSingleThreadExecutor();
    private static final Handler MAIN_THREAD = new Handler(Looper.getMainLooper());

    @Override protected void onCreate(Bundle savedInstanceState) {
        // The system TTS picker opens this activity. Its settings come from our XML.
        setIntent(new Intent(getIntent().getAction()));
        super.onCreate(savedInstanceState);
        addPreferencesFromResource(R.xml.preferences);
        for (String key : new String[]{"default_nummode", "default_punctuation", "espeak_language", "espeak_voice"}) {
            ListPreference list = (ListPreference) findPreference(key);
            list.setSummary("%s");
        }
        findPreference("import_dictionaries").setOnPreferenceClickListener(preference -> {
            Intent picker = new Intent(Intent.ACTION_OPEN_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE)
                .setType("*/*").putExtra(Intent.EXTRA_ALLOW_MULTIPLE, true);
            try {
                startActivityForResult(picker, IMPORT_DICTIONARIES);
            } catch (ActivityNotFoundException e) {
                showResult(this, R.string.dictionary_import_failed);
            }
            return true;
        });
        findPreference("clear_dictionaries").setOnPreferenceClickListener(preference -> {
            new AlertDialog.Builder(this).setMessage(R.string.clear_dictionaries_confirmation)
                .setNegativeButton(android.R.string.cancel, null)
                .setPositiveButton(android.R.string.ok, (dialog, which) -> clearDictionaries()).show();
            return true;
        });
    }

    @Override protected boolean isValidFragment(String fragmentName) {
        return false;
    }

    @Override protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        super.onActivityResult(requestCode, resultCode, data);
        if (requestCode != IMPORT_DICTIONARIES || resultCode != RESULT_OK || data == null) return;
        List<Uri> documents = new ArrayList<>();
        ClipData selection = data.getClipData();
        if (selection != null) {
            for (int i = 0; i < selection.getItemCount(); i++) {
                Uri uri = selection.getItemAt(i).getUri();
                if (uri != null) documents.add(uri);
            }
        } else if (data.getData() != null) {
            documents.add(data.getData());
        }
        Context context = getApplicationContext();
        DICTIONARY_WORK.execute(() -> {
            boolean success = !documents.isEmpty();
            for (Uri uri : documents) {
                try {
                    if (!DictionaryData.importFile(context, uri)) success = false;
                } catch (IOException | RuntimeException e) {
                    success = false;
                }
            }
            showResult(context, success ? R.string.dictionaries_imported : R.string.dictionary_import_failed);
        });
    }

    private void clearDictionaries() {
        Context context = getApplicationContext();
        DICTIONARY_WORK.execute(() -> {
            if (!DictionaryData.clear(context)) showResult(context, R.string.dictionary_clear_failed);
        });
    }

    private static void showResult(Context context, int message) {
        MAIN_THREAD.post(() -> Toast.makeText(context, message, Toast.LENGTH_LONG).show());
    }
}
