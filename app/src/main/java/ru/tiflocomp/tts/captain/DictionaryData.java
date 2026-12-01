package ru.tiflocomp.tts.captain;

import android.content.ContentResolver;
import android.content.Context;
import android.database.Cursor;
import android.net.Uri;
import android.provider.OpenableColumns;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.util.Arrays;
import java.util.HashSet;
import java.util.Set;

final class DictionaryData {
    private static final Set<String> FILES = new HashSet<>(Arrays.asList(
        "config.txt", "ru_dict.txt", "uk_dict.txt", "en_ru_dict.txt", "en_uk_dict.txt",
        "ru_letters.txt", "uk_letters.txt", "en_ru_letters.txt", "en_uk_letters.txt",
        "ru_symbols.txt", "uk_symbols.txt"));
    private static volatile long revision;

    static long revision() { return revision; }

    static File root(Context context) {
        return new File(context.getFilesDir(), "dictionaries");
    }

    static boolean importFile(Context context, Uri uri) throws IOException {
        ContentResolver resolver = context.getContentResolver();
        String name;
        try (Cursor cursor = resolver.query(uri, new String[]{OpenableColumns.DISPLAY_NAME}, null, null, null)) {
            if (cursor == null || !cursor.moveToFirst()) return false;
            name = cursor.getString(0);
        }
        if (!FILES.contains(name)) return false;
        try (InputStream in = resolver.openInputStream(uri)) {
            if (in == null) throw new IOException("Cannot open dictionary");
            install(context, name, in);
        }
        return true;
    }

    static synchronized void install(Context context, String name, InputStream in) throws IOException {
        if (!FILES.contains(name)) throw new IllegalArgumentException("Unknown dictionary name");
        File root = root(context);
        if (!root.isDirectory() && !root.mkdirs()) throw new IOException("Cannot create dictionary directory");
        File temp = File.createTempFile("dictionary-", ".tmp", root);
        try {
            try (FileOutputStream out = new FileOutputStream(temp)) {
                byte[] buffer = new byte[16384];
                int count;
                while ((count = in.read(buffer)) != -1) out.write(buffer, 0, count);
                out.getFD().sync();
            }
            if (!temp.renameTo(new File(root, name))) throw new IOException("Cannot install dictionary");
            revision++;
        } finally {
            temp.delete();
        }
    }

    static synchronized boolean clear(Context context) {
        File root = root(context);
        boolean cleared = true;
        for (String name : FILES) {
            File file = new File(root, name);
            if (file.exists()) {
                if (file.delete()) revision++;
                else cleared = false;
            }
        }
        return cleared;
    }

    private DictionaryData() {}
}
