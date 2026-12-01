#pragma once
#include <windows.h>
typedef int (WINAPI *CaptainAudioCallback)(const char*, int, void*);
typedef void (WINAPI *CaptainIndexCallback)(int);
typedef void (WINAPI *CaptainDoneCallback)();
typedef int (WINAPI *CaptainVoiceCallback)(const wchar_t*);
extern "C" {
int WINAPI CaptainTts_Init(const wchar_t* config, const wchar_t* sonic, const wchar_t* unused, const wchar_t* espeakData);
void WINAPI CaptainTts_Close();
void WINAPI CaptainTts_SetCallbacks(CaptainAudioCallback, CaptainIndexCallback, CaptainDoneCallback);
void WINAPI CaptainTts_AddFragment(const wchar_t*, int);
void WINAPI CaptainTts_Flush();
void WINAPI CaptainTts_Cancel();
void WINAPI CaptainTts_Pause(int);
int WINAPI CaptainTts_GetLastIndex();
const wchar_t* WINAPI CaptainTts_GetLastError();
void WINAPI CaptainTts_SetLang(const wchar_t*, const wchar_t*);
void WINAPI CaptainTts_SetSpeed(int);
void WINAPI CaptainTts_SetPitch(int);
void WINAPI CaptainTts_SetVolume(int);
void WINAPI CaptainTts_SetDictionary(int);
void WINAPI CaptainTts_SetPauses(int, int, int, int);
void WINAPI CaptainTts_SetVoiceParam(int, int, int);
void WINAPI CaptainTts_EnumSecondVoices(CaptainVoiceCallback);
}
