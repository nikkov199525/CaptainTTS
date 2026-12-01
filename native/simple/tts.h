// The synthesis core, as it is in sde.7z:sde/tts.cpp.
//
// This tree is the second attempt at Captain for 64-bit NVDA. The first one
// (../nvda) recovered the library's behaviour by measuring the shipped
// captaintts4nvda.dll; this one starts from Gennady Nefedov's own source and adds
// only what the add-on's history.txt says was added after 2009. Both are scored
// against the same corpus, reference/oracle-corpus.json, so the two routes can be
// compared rather than argued about.
//
// The file below keeps the original's names, layout and globals. The playback half
// of tts.cpp - waveOut, the WAVE header, the async callback - is gone: NVDA wants
// samples, not a sound card. Everything else is carried over as written, and every
// deviation is marked with a DELTA comment saying which one it is.
#pragma once
#include <string>
#include <vector>

namespace simple
{
 // What one character produced: a recording, or a stretch of silence. Same shape as
 // ../nvda/native/captain/rules.h, so the same scorer reads both.
 struct Step
 {
  int allophone;  // index into a[], or -1 for silence
  int samples;    // silence length, when allophone is -1
  int trim;       // samples dropped from the end of the recording (dop3)
  int pad;        // silence appended after the recording (dop)
 };

 // The editable half of the synthesizer, in config.h.
 struct Config;
 struct Data;

 enum Language { ru, uk };
 // 2.0's "режимы обработки некириллического текста": spell a Latin word out with
 // the fixed table, or read it as English. The third mode, handing the text to an
 // external synthesizer, is the driver's business and not the library's.
 enum Variant { latin, pseudoEnglish };

 // The three settable pauses, in milliseconds, as the NVDA driver passes them.
 struct Pauses
 {
  int word;   // between words
  int comma;  // between parts of a sentence
  int dot;    // between sentences
 };

 Pauses defaultPauses();

 // tts(): a lone character becomes its name, anything longer is folded,
 // transliterated and has its digits spelled out.
 std::wstring tts(const std::wstring &text, Language language, Variant variant,
  const Data &data, bool limitLength = true);

 // ttw(): the rules themselves, over already prepared text.
 void ttw(const std::wstring &t, const Pauses &pauses, std::vector<Step> &out);

 // Both together, which is what the driver asks for.
 void speak(const std::wstring &text, Language language, Variant variant,
  const Pauses &pauses, const Data &data, std::vector<Step> &out);

 // The recordings, so a caller can turn steps into samples.
 const unsigned char *recording(int index);
 int length(int index);
}
