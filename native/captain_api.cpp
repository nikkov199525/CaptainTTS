// Reconstructed NVDA transport for the supplied SDE phoneme engine.
// Text dictionaries/letter descriptions are applied by the Python driver.
#include "captain_api.h"
#include "renderer.h"
#include <sonic.h>
#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <deque>
#include <filesystem>
#include <mutex>
#include <memory>
#include <string>
#include <thread>
#include <vector>

namespace {
constexpr int sampleRate = 22050;
struct Settings {
    int rate=50, pitch=50, volume=50, word=10, comma=50, dot=100;
    int secondRate=0, secondPitch=0, secondVolume=0;
    std::wstring lang=L"ru", variant=L"latin";
};
struct Fragment {
    std::wstring text;
    int index=-1;
    bool final=false;
    unsigned long long generation=0;
    Settings settings;
};
std::mutex mutex;
std::condition_variable changed;
std::deque<Fragment> queue;
std::thread worker;
Settings settings;
bool quitting=false, paused=false, active=false, initialized=false;
std::atomic<unsigned long long> generation{0};
std::atomic<int> lastIndex{-1};
std::atomic<CaptainAudioCallback> audioCallback{nullptr};
std::atomic<CaptainIndexCallback> indexCallback{nullptr};
std::atomic<CaptainDoneCallback> doneCallback{nullptr};
std::wstring lastError;

void error(const wchar_t* message) { std::lock_guard<std::mutex> lock(mutex); lastError=message; }
bool waitReady(unsigned long long token) {
    std::unique_lock<std::mutex> lock(mutex);
    changed.wait(lock,[&]{return !paused || quitting || generation!=token;});
    return !quitting && generation==token;
}
bool sendAudio(const short* samples, int count, unsigned long long token) {
    if (!waitReady(token)) return false;
    const auto callback=audioCallback.load();
    return !callback || callback(reinterpret_cast<const char*>(samples),count*2,nullptr)==0;
}

class Processor {
    std::unique_ptr<sonicStreamStruct, decltype(&sonicDestroyStream)> stream;
    unsigned long long token;
    bool muted;
public:
    Processor(const Settings& s, unsigned long long fragmentGeneration, bool secondary)
        : stream(sonicCreateStream(sampleRate,1),sonicDestroyStream), token(fragmentGeneration) {
        if (!stream) throw std::bad_alloc();
        int rate=std::clamp(s.rate+(secondary?s.secondRate:0),0,100);
        int pitch=std::clamp(s.pitch+(secondary?s.secondPitch:0),0,100);
        int volume=std::clamp(s.volume+(secondary?s.secondVolume:0),0,100);
        sonicSetSpeed(stream.get(), std::max(0.3f, rate/50.0f));
        sonicSetPitch(stream.get(), std::max(0.5f, pitch/50.0f));
        muted = volume == 0;
        sonicSetVolume(stream.get(), volume / 100.0f);
    }
    bool drain() {
        short buffer[2048]; int count;
        while ((count=sonicReadShortFromStream(stream.get(),buffer,2048))>0) {
            // Sonic clamps gain to a positive minimum. Keep the timing when muted.
            if (muted) std::fill_n(buffer, count, short{0});
            if (!sendAudio(buffer,count,token)) return false;
        }
        return generation==token;
    }
    bool write(const short* samples, int count) {
        return waitReady(token) && sonicWriteShortToStream(stream.get(),const_cast<short*>(samples),count) && drain();
    }
    bool flush() { return sonicFlushStream(stream.get()) && drain(); }
};
void synthesize(const Fragment& f) {
    Processor output(f.settings,f.generation,false);
    for (size_t pos=0;pos<f.text.size();) {
        if (!waitReady(f.generation)) return;
        size_t end=std::min(pos+512,f.text.size());
        if (end<f.text.size()) {
            size_t split=f.text.find_last_of(L" .,!?:;",end);
            if (split!=std::wstring::npos && split>pos) end=split+1;
        }
        auto pcm=captain::render(f.text.substr(pos,end-pos),f.settings.word,f.settings.comma,f.settings.dot,
            [&]{return generation!=f.generation;});
        pos=end;
        if (!pcm.empty() && !output.write(pcm.data(),static_cast<int>(pcm.size()))) return;
    }
    output.flush();
}
void run() {
    for (;;) {
        Fragment f;
        {
            std::unique_lock<std::mutex> lock(mutex);
            changed.wait(lock,[]{return quitting || (!paused && !queue.empty());});
            if (quitting) break;
            f=std::move(queue.front()); queue.pop_front(); active=true;
        }
        try {
            if (generation==f.generation) {
                if (!f.text.empty()) synthesize(f);
                const auto index=indexCallback.load();
                if (f.index>=0 && generation==f.generation && index) {
                    lastIndex=f.index; index(f.index);
                }
                if (f.final && generation==f.generation) {
                    if (const auto done=doneCallback.load()) done();
                    if (generation==f.generation && index) index(-1);
                }
            }
        } catch (const std::exception& e) {(void)e; error(L"Captain synthesis failed");}
          catch (...) {error(L"Captain synthesis failed");}
        {
            std::lock_guard<std::mutex> lock(mutex); active=false;
        }
        changed.notify_all();
    }
}
void enqueue(const wchar_t* text,int index,bool final) {
    std::lock_guard<std::mutex> lock(mutex);
    if (!initialized) return;
    queue.push_back({text?text:L"",index,final,generation.load(),settings});
    changed.notify_all();
}
}

extern "C" {
int WINAPI CaptainTts_Init(const wchar_t* config,const wchar_t* sonic,const wchar_t*,const wchar_t*) {
    (void)config; (void)sonic;
    if (initialized) return 0;
    try {
        settings={}; quitting=false; paused=false; lastIndex=-1; lastError.clear(); initialized=true;
        worker=std::thread(run);
        return 0;
    } catch (...) {initialized=false; return 1;}
}
void WINAPI CaptainTts_SetCallbacks(CaptainAudioCallback a,CaptainIndexCallback i,CaptainDoneCallback d) {
    audioCallback=a; indexCallback=i; doneCallback=d;
}
void WINAPI CaptainTts_AddFragment(const wchar_t* text,int index) {enqueue(text,index,false);}
void WINAPI CaptainTts_Flush() {enqueue(L"",-1,true);}
void WINAPI CaptainTts_Cancel() {
    std::unique_lock<std::mutex> lock(mutex);
    ++generation; queue.clear(); paused=false; lastIndex=-1;
    changed.notify_all();
    // A notification handler can cancel synchronously on this worker.
    if (worker.get_id()==std::this_thread::get_id()) return;
    changed.wait(lock,[]{return !active;});
}
void WINAPI CaptainTts_Close() {
    if (!initialized) return;
    CaptainTts_Cancel();
    {std::lock_guard<std::mutex> lock(mutex); quitting=true;}
    changed.notify_all();
    if (worker.joinable()) worker.join();
    initialized=false; audioCallback=nullptr; indexCallback=nullptr; doneCallback=nullptr;
}
void WINAPI CaptainTts_Pause(int value) {
    {std::lock_guard<std::mutex> lock(mutex); paused=value!=0;}
    changed.notify_all();
}
int WINAPI CaptainTts_GetLastIndex() {return lastIndex;}
const wchar_t* WINAPI CaptainTts_GetLastError() {
    thread_local std::wstring copy;
    std::lock_guard<std::mutex> lock(mutex); copy=lastError; return copy.c_str();
}
void WINAPI CaptainTts_SetLang(const wchar_t* lang,const wchar_t* variant) {
    std::lock_guard<std::mutex> lock(mutex);
    settings.lang=lang?lang:L"ru"; settings.variant=variant?variant:L"latin";
}
void WINAPI CaptainTts_SetSpeed(int value) {std::lock_guard<std::mutex> lock(mutex);settings.rate=std::clamp(value,0,100);}
void WINAPI CaptainTts_SetPitch(int value) {std::lock_guard<std::mutex> lock(mutex);settings.pitch=std::clamp(value,0,100);}
void WINAPI CaptainTts_SetVolume(int value) {std::lock_guard<std::mutex> lock(mutex);settings.volume=std::clamp(value,0,100);}
void WINAPI CaptainTts_SetDictionary(int) {} // The Python text layer applies the configured dictionaries.
void WINAPI CaptainTts_SetPauses(int word,int,int dot,int comma) {
    std::lock_guard<std::mutex> lock(mutex);
    if (word>=0) settings.word=std::clamp(word,0,1000);
    if (dot>=0) settings.dot=std::clamp(dot,0,2000);
    if (comma>=0) settings.comma=std::clamp(comma,0,2000);
}
void WINAPI CaptainTts_SetVoiceParam(int voice,int parameter,int value) {
    if (voice!=1) return;
    std::lock_guard<std::mutex> lock(mutex);
    if (parameter==0) settings.secondVolume=std::clamp(value,-100,100);
    if (parameter==256) settings.secondRate=std::clamp(value,-100,100);
    if (parameter==512) settings.secondPitch=std::clamp(value,-100,100);
}
void WINAPI CaptainTts_EnumSecondVoices(CaptainVoiceCallback) {
    // Captain has no external voices. Kept for compatibility with the old ABI.
}
}
