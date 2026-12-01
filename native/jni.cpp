#include "captain.h"
#include <jni.h>
#include <exception>

namespace {
captain::Engine engine;
std::string bytes(JNIEnv* env,jbyteArray array) {
    if(!array) return {};
    jsize count=env->GetArrayLength(array);
    std::string result(static_cast<size_t>(count),'\0');
    env->GetByteArrayRegion(array,0,count,reinterpret_cast<jbyte*>(result.data()));
    return result;
}
}
extern "C" JNIEXPORT jboolean JNICALL
Java_ru_tiflocomp_tts_captain_NativeEngine_initialize(JNIEnv* env,jclass,jbyteArray path) {
    try {return engine.initialize(bytes(env,path));} catch(...) {return false;}
}
extern "C" JNIEXPORT jlong JNICALL
Java_ru_tiflocomp_tts_captain_NativeEngine_token(JNIEnv*,jclass) {return static_cast<jlong>(engine.token());}
extern "C" JNIEXPORT void JNICALL
Java_ru_tiflocomp_tts_captain_NativeEngine_stop(JNIEnv*,jclass) {engine.stop();}
extern "C" JNIEXPORT jint JNICALL
Java_ru_tiflocomp_tts_captain_NativeEngine_synthesize(JNIEnv* env,jclass,jbyteArray text,jbyteArray dictionaryPath,
    jlong dictionaryRevision,jstring voice,
    jint rate,jint pitch,jint numberMode,jint punctuation,jboolean pseudo,jboolean englishThroughNg,
    jstring ngLanguage,jstring ngVoice,jlong token,jobject sink) {
    try {
        const char* voiceChars=env->GetStringUTFChars(voice,nullptr);
        if(!voiceChars) return -1;
        std::string voiceName(voiceChars);
        env->ReleaseStringUTFChars(voice,voiceChars);
        auto cls=env->GetObjectClass(sink);
        if(!cls) return -1;
        auto method=env->GetMethodID(cls,"audio","([BI)Z");
        env->DeleteLocalRef(cls);
        if(!method) return -1;
        captain::Options options{rate,pitch,numberMode,punctuation,pseudo!=0,englishThroughNg!=0};
        auto setting=[&](jstring value) {
            if(!value) return std::string();
            const char* chars=env->GetStringUTFChars(value,nullptr);
            if(!chars) return std::string();
            std::string result(chars);
            env->ReleaseStringUTFChars(value,chars);
            return result;
        };
        options.ngLanguage=setting(ngLanguage);
        options.ngVoice=setting(ngVoice);
        options.dictionaryPath=bytes(env,dictionaryPath);
        options.dictionaryRevision=static_cast<uint64_t>(dictionaryRevision);
        std::string utterance=bytes(env,text);
        if(env->ExceptionCheck()) return -1;
        jbyteArray audio=nullptr;
        jsize capacity=0;
        return engine.speak(utterance,voiceName,options,static_cast<uint64_t>(token),[&](const int16_t* pcm,size_t count) {
            const auto length=static_cast<jsize>(count*sizeof(*pcm));
            if(length>capacity) {
                if(audio) env->DeleteLocalRef(audio);
                audio=env->NewByteArray(length);
                if(!audio) return false;
                capacity=length;
            }
            // Both supported Android ABIs are little-endian PCM16.
            env->SetByteArrayRegion(audio,0,length,reinterpret_cast<const jbyte*>(pcm));
            bool ok=!env->ExceptionCheck() && env->CallBooleanMethod(sink,method,audio,length);
            return ok && !env->ExceptionCheck();
        });
    } catch(const std::exception&) {return -1;}
}
