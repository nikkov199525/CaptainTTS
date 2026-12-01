// The editable part of the synthesizer: config.txt and the dictionaries beside it.
//
// The library reads these itself - the driver never touches them - so the reconstruction
// has to as well. What each setting does was measured against the original rather than
// taken from the comments in config.txt.
#pragma once
#include "tts.h"
#include <string>
#include <vector>

namespace simple
{
 struct Entry
 {
  std::wstring from;
  std::wstring to;
  bool ignoreCase;
  bool anythingBefore;  // the pattern started with *
  bool anythingAfter;   // the pattern ended with *
 };

 struct Config
 {
  int numberSize;          // longest run of digits still read as a number
  bool abbreviations;      // spell out words made only of consonants
  bool singlePreposition;  // read one-letter words as sounds rather than by name
  int punctuation;         // 0 none, 1 some, 2 most, 3 all
  bool singlePunctuation;  // name a punctuation mark that stands as a word

  Config();
 };

 // A line of one of the *_letters.txt files: the capital, the small letter, what the
 // letter is called, what it sounds like inside a word, and a flag.
 struct Letter
 {
  wchar_t capital;
  wchar_t lower;  // "small" is a macro in the Windows headers
  std::wstring name;
  std::wstring sound;
  int flag;
 };

 // A line of one of the *_symbols.txt files: the character, its name, and the lowest
 // punctuation level at which it is spoken - "none" is spoken at every level, "all"
 // only at the highest.
 struct Symbol
 {
  wchar_t character;
  std::wstring name;
  int level;
 };

 struct Data
 {
  Config config;
  std::vector<Entry> dictionary[2][2];  // [language][variant]
  std::vector<Letter> letters[2][2];    // [language][variant]
  std::vector<Symbol> symbols[2];       // [language]

  // What the files say about one character, or null where they say nothing.
  const Letter *letter(wchar_t c, Language language, int variant) const;
  const Symbol *symbol(wchar_t c, Language language) const;

  // Reads config.txt and the four dictionaries from the directory the driver passes.
  // A missing or unreadable file leaves the defaults in place, as the library does.
  void load(const std::wstring &directory);
  const std::vector<Entry> &entries(Language language, int variant) const;
 };

 // Whole-word replacement, honouring the flags. Applied before anything else.
 std::wstring applyDictionary(const std::wstring &text, const std::vector<Entry> &entries);
}
