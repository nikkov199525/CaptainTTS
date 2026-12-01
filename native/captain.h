#pragma once
#include "simple/config.h"
#include <atomic>
#include <cstdint>
#include <functional>
#include <mutex>
#include <string>
#include <vector>

namespace captain {
constexpr int sampleRate = 22050;
struct Options {
    int rate = 100;
    int pitch = 100;
    int numberMode = 0; // 0: whole, 1: digits, 2: pairs, 3: triples
    int punctuation = 0; // 0: none, 1: some, 2: most, 3: all
    bool pseudoEnglish = false;
    bool englishThroughNg = false;
    bool ukrainian = false;
    std::string dictionaryPath;
    uint64_t dictionaryRevision = 0;
    std::string ngLanguage = "en";
    std::string ngVoice;
};
using AudioCallback = std::function<bool(const int16_t*, size_t)>;
using Cancelled = std::function<bool()>;
std::wstring normalize(const std::wstring& text, const Options& options, const simple::Data& data,
                       bool spellSingleCharacter = true);
std::vector<int16_t> render(const std::wstring& text, const Cancelled& cancelled);
std::wstring fromUtf8(const std::string& text);
std::string toUtf8(const std::wstring& text);

// The application owns one engine; eSpeak NG has process-global synthesis state.
class Engine {
public:
    bool initialize(const std::string& dataPath);
    uint64_t token() const { return generation.load(); }
    void stop() { ++generation; }
    // 0: success, 1: cancelled, -1: failure
    int speak(const std::string& text, const std::string& voice, const Options& options,
              uint64_t requestToken, const AudioCallback& callback);
private:
    std::atomic<uint64_t> generation{0};
    std::mutex mutex;
    bool initialized = false;
    simple::Data dictionaries;
    std::string dictionaryPath;
    uint64_t dictionaryRevision = 0;
};
}
