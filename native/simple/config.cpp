// See config.h.
#include "config.h"
#include <cstdio>
#include "../captain.h"
#include <filesystem>
#include <fstream>
#include <iterator>
#include <limits>

namespace simple
{
 namespace
 {
  // The files are UTF-8, with a byte order mark on the ones shipped with the add-on.
  std::wstring readFile(const std::wstring &path)
  {
   std::ifstream file(std::filesystem::u8path(captain::toUtf8(path)), std::ios::binary);
   if(!file) return std::wstring();
   std::string raw((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
   if(raw.size() >= 3 && (unsigned char)raw[0] == 0xEF && (unsigned char)raw[1] == 0xBB
    && (unsigned char)raw[2] == 0xBF) raw.erase(0, 3);
   return captain::fromUtf8(raw);
  }

  void split(const std::wstring &text, std::vector<std::wstring> &lines)
  {
   std::wstring line;
   for(size_t i = 0; i <= text.size(); i++)
   {
    if(i == text.size() || text[i] == L'\n' || text[i] == L'\r')
    {
     if(!line.empty() && line[0] != L'#' && line[0] != L';') lines.push_back(line);
     line.clear();
     continue;
    }
    line += text[i];
   }
  }

  // config.txt values may carry a second number after a semicolon; only the first counts
  // for the settings the reconstruction uses.
  int number(const std::wstring &value, int fallback)
  {
   int result = 0;
   size_t i = 0;
   if(i >= value.size() || value[i] < L'0' || value[i] > L'9') return fallback;
   while(i < value.size() && value[i] >= L'0' && value[i] <= L'9')
   {
    const int digit = value[i++] - L'0';
    if(result > (std::numeric_limits<int>::max() - digit) / 10) return fallback;
    result = result * 10 + digit;
   }
   return result;
  }

  int level(const std::wstring &value)
  {
   if(value.compare(0, 4, L"some") == 0) return 1;
   if(value.compare(0, 4, L"most") == 0) return 2;
   if(value.compare(0, 3, L"all") == 0) return 3;
   return 0;
  }

  std::wstring lower(const std::wstring &text)
  {
   std::wstring out = text;
   for(size_t i = 0; i < out.size(); i++)
   {
    if(out[i] >= L'A' && out[i] <= L'Z') out[i] = (wchar_t)(out[i] + 32);
    else if(out[i] >= L'А' && out[i] <= L'Я') out[i] = (wchar_t)(out[i] + 32);
    else if(out[i] == L'Ё') out[i] = L'ё';
    else if(out[i] == L'І') out[i] = L'і';
    else if(out[i] == L'Ї') out[i] = L'ї';
    else if(out[i] == L'Є') out[i] = L'є';
    else if(out[i] == L'Ґ') out[i] = L'ґ';
   }
   return out;
  }

  bool wordEdge(const std::wstring &text, size_t position)
  {
   if(position >= text.size()) return true;
   wchar_t c = text[position];
   return !((c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z')
    || (c >= L'а' && c <= L'я') || (c >= L'А' && c <= L'Я')
    || c == L'ё' || c == L'Ё' || (c >= L'0' && c <= L'9')
    || c == L'і' || c == L'ї' || c == L'є' || c == L'ґ'
    || c == L'І' || c == L'Ї' || c == L'Є' || c == L'Ґ');
  }
 }

 Config::Config()
  : numberSize(12), abbreviations(true), singlePreposition(true), punctuation(0),
   singlePunctuation(false) {}

 namespace
 {
  // ".Ж.ж.имя.звук.1" - the separator is the first character, so any character can
  // stand in the fields.
  void readLetters(const std::wstring &text, std::vector<Letter> &out)
  {
   std::vector<std::wstring> lines;
   split(text, lines);
   for(size_t i = 0; i < lines.size(); i++)
   {
    const std::wstring &line = lines[i];
    if(line.size() < 2 || line[0] == L'#') continue;
    wchar_t separator = line[0];
    std::vector<std::wstring> field;
    size_t start = 1;
    for(size_t n = 1; n <= line.size(); n++)
     if(n == line.size() || line[n] == separator)
     {
      field.push_back(line.substr(start, n - start));
      start = n + 1;
     }
    if(field.size() < 4) continue;
    Letter entry;
    entry.capital = field[0].empty() ? 0 : field[0][0];
    entry.lower = field[1].empty() ? 0 : field[1][0];
    entry.name = field[2];
    entry.sound = field[3];
    entry.flag = field.size() > 4 && !field[4].empty() && field[4][0] != L'0' ? 1 : 0;
    if(entry.capital || entry.lower) out.push_back(entry);
   }
  }

  // ".~.имя.none" - the level is the lowest punctuation setting that speaks it.
  void readSymbols(const std::wstring &text, std::vector<Symbol> &out)
  {
   std::vector<std::wstring> lines;
   split(text, lines);
   for(size_t i = 0; i < lines.size(); i++)
   {
    const std::wstring &line = lines[i];
    if(line.size() < 2 || line[0] == L'#') continue;
    wchar_t separator = line[0];
    std::vector<std::wstring> field;
    size_t start = 1;
    for(size_t n = 1; n <= line.size(); n++)
     if(n == line.size() || line[n] == separator)
     {
      field.push_back(line.substr(start, n - start));
      start = n + 1;
     }
    if(field.size() < 3 || field[0].empty()) continue;
    Symbol entry;
    entry.character = field[0][0];
    entry.name = field[1];
    entry.level = field[2] == L"all" ? 3 : field[2] == L"most" ? 2
     : field[2] == L"some" ? 1 : 0;
    out.push_back(entry);
   }
  }
 }

 void Data::load(const std::wstring &directory)
 {
  *this = Data{};
  if(directory.empty()) return;
  std::wstring folder = directory;
  if(!folder.empty() && folder[folder.size() - 1] != L'\\' && folder[folder.size() - 1] != L'/')
   folder += L'/';

  std::vector<std::wstring> lines;
  split(readFile(folder + L"config.txt"), lines);
  for(size_t i = 0; i < lines.size(); i++)
  {
   size_t equals = lines[i].find(L'=');
   if(equals == std::wstring::npos) continue;
   std::wstring key = lines[i].substr(0, equals);
   std::wstring value = lines[i].substr(equals + 1);
   if(key == L"number_size") config.numberSize = number(value, config.numberSize);
   else if(key == L"abbreviations") config.abbreviations = number(value, 1) != 0;
   else if(key == L"single_preposition") config.singlePreposition = number(value, 1) != 0;
   else if(key == L"punctuation") config.punctuation = level(value);
   else if(key == L"single_punctuation")
    config.singlePunctuation = number(value, 0) != 0;
  }

  const wchar_t *names[2][2] = {{L"ru_dict.txt", L"en_ru_dict.txt"},
   {L"uk_dict.txt", L"en_uk_dict.txt"}};
  for(int language = 0; language < 2; language++)
   for(int variant = 0; variant < 2; variant++)
   {
    std::vector<Entry> &target = dictionary[language][variant];
    lines.clear();
    split(readFile(folder + names[language][variant]), lines);
    for(size_t i = 0; i < lines.size(); i++)
    {
     // The first character is the separator, so any character can appear in the words.
     const std::wstring &line = lines[i];
     wchar_t separator = line[0];
     std::vector<std::wstring> fields;
     std::wstring field;
     for(size_t n = 1; n <= line.size(); n++)
     {
      if(n == line.size() || line[n] == separator) {fields.push_back(field); field.clear();}
      else field += line[n];
     }
     if(fields.size() < 2 || fields[0].empty()) continue;
     Entry entry;
     entry.from = fields[0];
     entry.to = fields[1];
     entry.ignoreCase = fields.size() > 2 && fields[2].find(L'i') != std::wstring::npos;
     entry.anythingBefore = entry.from[0] == L'*';
     if(entry.anythingBefore) entry.from.erase(0, 1);
     entry.anythingAfter = !entry.from.empty()
      && entry.from[entry.from.size() - 1] == L'*';
     if(entry.anythingAfter) entry.from.erase(entry.from.size() - 1);
     if(entry.from.empty()) continue;
     if(entry.ignoreCase) entry.from = lower(entry.from);
     target.push_back(entry);
    }
   }
  // The editable descriptions of letters and of symbols, which the driver's service
  // menu offers for editing and restoring.
  const wchar_t *letterFiles[2][2] = {{L"ru_letters.txt", L"en_ru_letters.txt"},
   {L"uk_letters.txt", L"en_uk_letters.txt"}};
  const wchar_t *symbolFiles[2] = {L"ru_symbols.txt", L"uk_symbols.txt"};
  for(int language = 0; language < 2; language++)
  {
   for(int variant = 0; variant < 2; variant++)
    readLetters(readFile(folder + letterFiles[language][variant]),
     letters[language][variant]);
   readSymbols(readFile(folder + symbolFiles[language]), symbols[language]);
  }
 }
 const Letter *Data::letter(wchar_t c, Language language, int variant) const
 {
  const std::vector<Letter> &table = letters[language][variant ? 1 : 0];
  for(size_t i = 0; i < table.size(); i++)
   if(table[i].capital == c || table[i].lower == c) return &table[i];
  return 0;
 }

 const Symbol *Data::symbol(wchar_t c, Language language) const
 {
  const std::vector<Symbol> &table = symbols[language];
  for(size_t i = 0; i < table.size(); i++)
   if(table[i].character == c) return &table[i];
  return 0;
 }

 const std::vector<Entry> &Data::entries(Language language, int variant) const
 {
  return dictionary[language == uk ? 1 : 0][variant ? 1 : 0];
 }

 std::wstring applyDictionary(const std::wstring &text, const std::vector<Entry> &entries)
 {
  std::wstring out = text;
  std::wstring lowercase;
  bool lowercaseValid = false;
  for(size_t e = 0; e < entries.size(); e++)
  {
   const Entry &entry = entries[e];
   if(entry.ignoreCase && !lowercaseValid)
   {
    lowercase = lower(out);
    lowercaseValid = true;
   }
   const std::wstring &haystack = entry.ignoreCase ? lowercase : out;
   const std::wstring &needle = entry.from;
   size_t position = 0;
   // An entry does not see its own replacement. Later entries see the updated text.
   std::wstring result;
   size_t copied = 0;
   while((position = haystack.find(needle, position)) != std::wstring::npos)
   {
    bool left = entry.anythingBefore || position == 0 || wordEdge(out, position - 1);
    bool right = entry.anythingAfter || wordEdge(out, position + needle.size());
    if(left && right)
    {
     result.append(out, copied, position - copied);
     result += entry.to;
     position += needle.size();
     copied = position;
    }
    else position++;
   }
   if(copied)
   {
    result.append(out, copied, std::wstring::npos);
    out.swap(result);
    lowercaseValid = false;
   }
  }
  return out;
 }
}
