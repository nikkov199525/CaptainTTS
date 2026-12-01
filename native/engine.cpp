#include "captain.h"
#include "simple/config.h"
#include <espeak-ng/espeak_ng.h>
#include <sonic.h>
#include <algorithm>
#include <memory>
#include <string_view>

namespace captain {
namespace {
struct NgRequest { const AudioCallback* callback; const Cancelled* cancelled; bool failed=false; };
// Synchronous eSpeak NG callbacks run on the calling synthesis thread.
thread_local NgRequest* ngRequest=nullptr;
int ngCallback(short* wav,int count,espeak_EVENT*) {
    if(!ngRequest || (*ngRequest->cancelled)()) return 1;
    if(!wav || count<=0) return 0;
    if(!(*ngRequest->callback)(wav,static_cast<size_t>(count))) {ngRequest->failed=true;return 1;}
    return 0;
}
bool latin(wchar_t c) {return (c>=L'a' && c<=L'z') || (c>=L'A' && c<=L'Z');}
int speakNg(const std::wstring& text,const Options& options,
            const Cancelled& cancelled,const AudioCallback& callback) {
    if(cancelled()) return 1;
    // Preferences are deliberately restricted to the English data shipped in the APK.
    std::string voice=options.ngLanguage=="en-US" ? "en-us" : "en";
    if(options.ngVoice=="m1" || options.ngVoice=="m2" ||
       options.ngVoice=="f1" || options.ngVoice=="f2") voice+="+"+options.ngVoice;
    if(espeak_ng_SetVoiceByName(voice.c_str())!=ENS_OK) return -1;
    espeak_ng_SetParameter(espeakRATE,std::clamp(options.rate*175/100,80,700),0);
    espeak_ng_SetParameter(espeakPITCH,std::clamp(options.pitch/2,0,100),0);
    espeak_ng_SetParameter(espeakVOLUME,100,0);
    espeak_ng_SetParameter(espeakPUNCTUATION,options.punctuation==0 ? espeakPUNCT_NONE : options.punctuation>=3 ? espeakPUNCT_ALL : espeakPUNCT_SOME,0);
    espeak_ng_SetPunctuationList(options.punctuation==1 ? L"@#%&*+=" : L"'\"()[]{}<>/\\@#%&*+=_");
    auto utf8=toUtf8(text);
    NgRequest request{&callback,&cancelled};
    ngRequest=&request;
    auto result=espeak_ng_Synthesize(utf8.c_str(),utf8.size()+1,0,POS_CHARACTER,0,espeakCHARS_UTF8|espeakENDPAUSE,nullptr,nullptr);
    ngRequest=nullptr;
    if(cancelled()) return 1;
    return result==ENS_OK && !request.failed ? 0 : -1;
}
int speakCaptain(const std::wstring& text,const Options& options,const simple::Data& data,
                 const Cancelled& cancelled,const AudioCallback& callback,bool spellSingleCharacter=true) {
    const bool adjustAudio = options.rate != 100 || options.pitch != 100;
    using Stream=std::unique_ptr<sonicStreamStruct,decltype(&sonicDestroyStream)>;
    Stream stream(adjustAudio ? sonicCreateStream(sampleRate,1) : nullptr,sonicDestroyStream);
    if(adjustAudio) {
        if(!stream) return -1;
        sonicSetSpeed(stream.get(),std::clamp(options.rate/100.0f,0.2f,5.0f));
        sonicSetPitch(stream.get(),std::clamp(options.pitch/100.0f,0.5f,2.0f));
    }
    auto drain=[&]() {
        int16_t buffer[2048];
        int count;
        while((count=sonicReadShortFromStream(stream.get(),buffer,2048))>0) {
            if(cancelled() || !callback(buffer,count)) return false;
        }
        return true;
    };
    // Bounded clauses keep the first audio chunk and cancellation responsive.
    for(size_t pos=0;pos<text.size();) {
        if(cancelled()) return 1;
        size_t end=std::min(pos+64,text.size());
        if(end<text.size()) {
            auto clause = std::wstring_view(text).substr(pos,end-pos);
            auto split=clause.find_last_of(L" \n\r\t.,!?;:");
            if(split!=std::wstring_view::npos) end=pos+split+1;
        }
        auto normalized=normalize(text.substr(pos,end-pos),options,data,spellSingleCharacter && text.size()==1);
        auto pcm=render(normalized,cancelled);
        pos=end;
        if(cancelled()) return 1;
        if(pcm.empty()) continue;
        if(adjustAudio) {
            if(!sonicWriteShortToStream(stream.get(),pcm.data(),static_cast<int>(pcm.size()))) return -1;
            if(!drain()) return cancelled()?1:-1;
        } else {
            for(size_t offset=0;offset<pcm.size();offset+=2048) {
                if(cancelled() || !callback(pcm.data()+offset,std::min(pcm.size()-offset,size_t{2048}))) {
                    return cancelled()?1:-1;
                }
            }
        }
    }
    if(!adjustAudio) return cancelled()?1:0;
    if(!sonicFlushStream(stream.get())) return -1;
    return drain()?0:cancelled()?1:-1;
}
}
bool Engine::initialize(const std::string& dataPath) {
    std::lock_guard<std::mutex> lock(mutex);
    if(initialized) return true;
    espeak_ng_InitializePath(dataPath.c_str());
    espeak_ng_ERROR_CONTEXT error=nullptr;
    auto status=espeak_ng_Initialize(&error);
    espeak_ng_ClearErrorContext(&error);
    if(status!=ENS_OK) return false;
    if(espeak_ng_InitializeOutput(ENOUTPUT_MODE_SYNCHRONOUS,40,nullptr)!=ENS_OK || espeak_ng_GetSampleRate()!=sampleRate) {
        espeak_ng_Terminate();return false;
    }
    espeak_SetSynthCallback(ngCallback);
    initialized=true;
    return true;
}
int Engine::speak(const std::string& text,const std::string& voice,const Options& requestedOptions,
                  uint64_t requestToken,const AudioCallback& callback) {
    std::lock_guard<std::mutex> lock(mutex);
    Cancelled cancelled=[&] {return generation.load()!=requestToken;};
    if(cancelled()) return 1;
    Options options=requestedOptions;
    options.ukrainian=voice=="captain-uk";
    auto wide=fromUtf8(text);
    if(voice=="espeak-en") return initialized ? speakNg(wide,options,cancelled,callback) : -1;
    if(voice!="captain-ru" && voice!="captain-uk") return -1;
    simple::Data defaults;
    simple::Data& data = options.dictionaryPath.empty() ? defaults : dictionaries;
    if(!options.dictionaryPath.empty()) {
        if(dictionaryPath!=options.dictionaryPath || dictionaryRevision!=options.dictionaryRevision) {
            simple::Data loaded;
            loaded.load(fromUtf8(options.dictionaryPath));
            dictionaries=std::move(loaded);
            dictionaryPath=options.dictionaryPath;
            dictionaryRevision=options.dictionaryRevision;
        }
        const auto& entries=data.entries(options.ukrainian ? simple::uk : simple::ru, options.pseudoEnglish);
        if(!entries.empty()) wide=simple::applyDictionary(wide,entries);
    }
    data.config.punctuation=options.punctuation;
    if(!options.englishThroughNg || !initialized) return speakCaptain(wide,options,data,cancelled,callback);
    for(size_t pos=0;pos<wide.size();) {
        bool english=latin(wide[pos]);
        size_t end=pos+1;
        while(end<wide.size()) {
            if(latin(wide[end])==english) {++end;continue;}
            // Keep English words and spaces in one NG clause.
            if(english && (wide[end]==L' ' || wide[end]==L'\'') && end+1<wide.size() && latin(wide[end+1])) {++end;continue;}
            break;
        }
        auto part=wide.substr(pos,end-pos);
        int status=english?speakNg(part,options,cancelled,callback)
            :speakCaptain(part,options,data,cancelled,callback,wide.size()==1);
        if(status!=0) return status;
        pos=end;
    }
    return 0;
}
}
