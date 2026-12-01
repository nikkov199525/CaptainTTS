package ru.tiflocomp.tts.captain;

import android.content.Context;
import android.content.SharedPreferences;
import android.os.Build;
import android.os.UserManager;
import org.json.JSONArray;
import org.json.JSONObject;
import java.io.File;
import java.io.ByteArrayOutputStream;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;

final class VoiceData {
    private static final char[] HEX = "0123456789abcdef".toCharArray();

    static SharedPreferences preferences(Context context) {
        return android.preference.PreferenceManager.getDefaultSharedPreferences(context);
    }

    static boolean isUserUnlocked(Context context) {
        return Build.VERSION.SDK_INT < 24 || context.getSystemService(UserManager.class).isUserUnlocked();
    }

    static File bundledRoot(Context context) {
        if (Build.VERSION.SDK_INT >= 24) context = context.createDeviceProtectedStorageContext();
        return new File(context.getFilesDir(), "bundled-voice");
    }

    static synchronized File install(Context context) throws Exception {
        File root = bundledRoot(context);
        String rootPath = root.getCanonicalPath() + File.separator;
        byte[] buffer = new byte[16384];
        MessageDigest digest = MessageDigest.getInstance("SHA-256");
        JSONArray files;
        try (InputStream in = context.getAssets().open("voice-manifest.json")) {
            ByteArrayOutputStream json = new ByteArrayOutputStream();
            int count;
            while ((count = in.read(buffer)) != -1) json.write(buffer, 0, count);
            files = new JSONArray(json.toString(StandardCharsets.UTF_8.name()));
        }
        for (int i = 0; i < files.length(); ++i) {
            JSONObject entry = files.getJSONObject(i);
            String path = entry.getString("path");
            String checksum = entry.getString("sha256");
            File target = new File(root, path);
            if (!target.getCanonicalPath().startsWith(rootPath)) throw new IOException("Invalid asset path");
            if (target.isFile()) {
                try (InputStream in = new FileInputStream(target)) {
                    if (checksum.equals(copyAndHash(in, null, buffer, digest))) continue;
                }
            }
            File parent = target.getParentFile();
            if (!parent.isDirectory() && !parent.mkdirs()) throw new IOException("Cannot create data directory");
            File temp = File.createTempFile("voice-", ".tmp", parent);
            try {
                try (InputStream in = context.getAssets().open(path); FileOutputStream out = new FileOutputStream(temp)) {
                    if (!checksum.equals(copyAndHash(in, out, buffer, digest))) {
                        throw new IOException("Corrupted voice asset: " + path);
                    }
                    out.getFD().sync();
                }
                if (!temp.renameTo(target)) throw new IOException("Cannot install voice asset: " + path);
            } finally {
                temp.delete();
            }
        }
        return root;
    }
    private static String copyAndHash(InputStream in, FileOutputStream out, byte[] buffer,
                                      MessageDigest digest) throws IOException {
        digest.reset();
        int count;
        while ((count = in.read(buffer)) != -1) {
            digest.update(buffer, 0, count);
            if (out != null) out.write(buffer, 0, count);
        }
        StringBuilder hex = new StringBuilder(64);
        for (byte value : digest.digest()) {
            hex.append(HEX[(value & 255) >>> 4]).append(HEX[value & 15]);
        }
        return hex.toString();
    }
    private VoiceData() {}
}
