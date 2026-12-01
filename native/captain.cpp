#include "captain.h"
#include "simple/tts.h"
#include "simple/config.h"
#include <algorithm>

namespace captain {
std::wstring normalize(const std::wstring& text, const Options& options, const simple::Data& data,
                       bool spellSingleCharacter) {
    std::wstring grouped;
    int width = options.numberMode >= 1 && options.numberMode <= 3 ? options.numberMode : 0;
    if(width == 0 && (spellSingleCharacter || text.size() != 1)) {
        return simple::tts(text, options.ukrainian ? simple::uk : simple::ru,
            options.pseudoEnglish ? simple::pseudoEnglish : simple::latin, data, false);
    }
    grouped.reserve(text.size());
    for(size_t i=0;i<text.size();) {
        if(width && text[i]>=L'0' && text[i]<=L'9') {
            size_t end=i;
            while(end<text.size() && text[end]>=L'0' && text[end]<=L'9') ++end;
            while(i<end) {
                size_t count=std::min(static_cast<size_t>(width),end-i);
                grouped.append(text, i, count); i+=count;
                if(i<end) grouped+=L' ';
            }
        } else grouped+=text[i++];
    }
    if(!spellSingleCharacter && grouped.size()==1) grouped=L" "+grouped+L" ";
    return simple::tts(grouped, options.ukrainian ? simple::uk : simple::ru,
        options.pseudoEnglish ? simple::pseudoEnglish : simple::latin, data, false);
}
std::vector<int16_t> render(const std::wstring& text,const Cancelled& cancelled) {
    std::vector<int16_t> pcm;
    if(cancelled() || text.empty()) return pcm;
    std::vector<simple::Step> steps;
    simple::ttw(text,simple::defaultPauses(),steps);
    for(const auto& step:steps) {
        if(cancelled()) return {};
        if(step.allophone<0) {
            pcm.insert(pcm.end(),std::max(0,step.samples),0);
        } else {
            const auto* recording=simple::recording(step.allophone);
            const int length = simple::length(step.allophone);
            const int count = std::clamp(length - step.trim, 0, length);
            for(int i=0;i<count;++i) pcm.push_back(static_cast<int16_t>((recording[i]-128)*256));
            pcm.insert(pcm.end(),std::max(0,step.pad),0);
        }
    }
    return pcm;
}

// Explicit UTF-8 conversion avoids wchar_t width assumptions (Windows:16, Android:32).
std::wstring fromUtf8(const std::string& text) {
    std::wstring out;
    out.reserve(text.size());
    for(size_t i=0;i<text.size();) {
        uint32_t cp=static_cast<unsigned char>(text[i++]);
        int count=0;
        if(cp>=0xc2 && cp<=0xdf) {cp&=31;count=1;}
        else if(cp>=0xe0 && cp<=0xef) {cp&=15;count=2;}
        else if(cp>=0xf0 && cp<=0xf4) {cp&=7;count=3;}
        else if(cp>=128) {out+=L' ';continue;}
        bool valid=i+count<=text.size();
        for(int j=0;j<count && valid;++j) {
            uint32_t next=static_cast<unsigned char>(text[i]);
            if((next&0xc0)!=0x80) {valid=false;break;}
            ++i;cp=(cp<<6)|(next&63);
        }
        if(!valid || cp>0x10ffff || (cp>=0xd800 && cp<=0xdfff) ||
           (count==1 && cp<128) || (count==2 && cp<2048) || (count==3 && cp<65536)) cp=32;
        if(sizeof(wchar_t)==2 && cp>0xffff) {
            cp-=0x10000;out+=static_cast<wchar_t>(0xd800+(cp>>10));out+=static_cast<wchar_t>(0xdc00+(cp&1023));
        } else out+=static_cast<wchar_t>(cp);
    }
    return out;
}
std::string toUtf8(const std::wstring& text) {
    std::string out;
    out.reserve(text.size());
    for(size_t i=0;i<text.size();++i) {
        uint32_t cp=text[i];
        if(sizeof(wchar_t)==2 && cp>=0xd800 && cp<=0xdbff && i+1<text.size()) {
            uint32_t next=text[i+1];
            if(next>=0xdc00 && next<=0xdfff) {++i;cp=0x10000+((cp-0xd800)<<10)+(next-0xdc00);}
        }
        if(cp>=0xd800 && cp<=0xdfff) cp=32;
        if(cp<128) out+=static_cast<char>(cp);
        else if(cp<2048) {out+=static_cast<char>(0xc0|(cp>>6));out+=static_cast<char>(0x80|(cp&63));}
        else if(cp<65536) {out+=static_cast<char>(0xe0|(cp>>12));out+=static_cast<char>(0x80|((cp>>6)&63));out+=static_cast<char>(0x80|(cp&63));}
        else {out+=static_cast<char>(0xf0|(cp>>18));out+=static_cast<char>(0x80|((cp>>12)&63));out+=static_cast<char>(0x80|((cp>>6)&63));out+=static_cast<char>(0x80|(cp&63));}
    }
    return out;
}
}
