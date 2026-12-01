// Phoneme selection and recordings: Gennady Nefedov, sde.7z:sde/tts.cpp.
// The Windows playback buffer is replaced with a bounded, per-request vector.
#include "renderer.h"
#include "generated/allophones.h"
#include <algorithm>
#include <stdexcept>

namespace captain {
namespace {
class Renderer {
public:
    Renderer(int word, int comma, int dot, const std::function<bool()>& cancel)
        : cancelled(cancel), wordPause(word * 22050 / 1000),
          commaPause(comma * 22050 / 1000), dotPause(dot * 22050 / 1000) {}
    std::vector<int16_t> run(std::wstring text) {
        const int length = static_cast<int>(text.size());
        text.append(3, L'\0');
        ttw(text.data(), length);
        return std::move(pcm);
    }
private:
    const std::function<bool()>& cancelled;
    int wordPause, commaPause, dotPause;
    std::vector<int16_t> pcm;
    wchar_t* s = nullptr;
    int i=0, fl1=0, dop=6, dop1=6, dop3=0, dlpaus=600, _ya=0, _y=0;
    bool _Let(wchar_t c) { return std::wstring(L".!?;:,").find(c) != std::wstring::npos; }
    void silence(int samples) { pcm.insert(pcm.end(), static_cast<size_t>(std::max(0, samples)), 0); }
    void cop(int k) {
        if (k < 0 || k >= 192) throw std::out_of_range("Captain allophone index");
        const int count = std::max(0, data::lengths[k] - dop3);
        for (int j=0; j<count; ++j)
            pcm.push_back(static_cast<int16_t>((static_cast<int>(data::allophones[k][j])-128)*256));
        silence(dop);
    }
#include "generated/phoneme_rules.inc"
};
}
std::vector<int16_t> render(const std::wstring& text, int word, int comma, int dot,
                           const std::function<bool()>& cancelled) {
    return Renderer(word, comma, dot, cancelled).run(text);
}
}
