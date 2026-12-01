package ru.tiflocomp.tts.captain;

final class NativeEngine {
    static { System.loadLibrary("ttscaptain"); }
    interface AudioSink { boolean audio(byte[] pcm, int length); }
    static native boolean initialize(byte[] path);
    static native long token();
    static native void stop();
    static native int synthesize(byte[] text, byte[] dictionaryPath, long dictionaryRevision, String voice, int rate, int pitch,
        int numberMode, int punctuation, boolean pseudo, boolean englishThroughNg,
        String ngLanguage, String ngVoice,
        long token, AudioSink sink);
    private NativeEngine() {}
}
