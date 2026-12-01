// sde/tts.cpp, carried over. See tts.h.
//
// Kept deliberately close to the original: the same function names (rcifr,
// cifrtowords, glasnaya, magk, cop, sogl1, sogl2, sogl3, fon2, glas1, glas2, tish,
// ttw, tts), the same file scope state, the same terse style. Where the add-on
// changed something after 2009 there is a DELTA comment naming the change, so the
// distance between this file and Nefedov's is always visible.
#define _CRT_SECURE_NO_WARNINGS
#include "tts.h"
// The recordings, generated from sde.7z by ../nvda/tools/generate_allophones.py.
#include "allophones.h"
#include "pseudo.h"
#include "config.h"
#include "names.h"
#include "sounds.h"
#include <cstdio>
#include <cstring>
#include <string_view>

namespace simple
{
 using captain::a;
 using captain::b;

 const unsigned char *recording(int index) {return a[index];}
 int length(int index) {return b[index];}

 namespace
 {
  // tts.cpp's own constants.
  const int dlinapaus = 600;
  const int dop1 = 6;

  // The original's globals. One utterance at a time, as in the editor it came from;
  // the DLL layer serializes on a lock.
  const std::wstring *sText;
  std::vector<Step> *out;
  size_t i;
  int fl1;
  int dop = dop1;
  int dop3;
  int dlpaus = dlinapaus;
  int _ya, _y;
  // The editable files, for the length of one utterance. The original kept its
  // state in globals and so does this.
  const Data *cfg;
  Language cfgLanguage;
  Variant cfgVariant;

  // Milliseconds become samples at 22050 Hz, and a pause is never shorter than 110.
  // DELTA 1 (2.0, "настройка грамматических пауз"): the three pauses the driver sets
  // replace the original's fixed dlinapaus in tish() and in the space branch. The
  // gaps inside a word - dop1, and dlinapaus before т, п, к, ц, ч - are untouched.
  int samples(int milliseconds)
  {
   int value = (int)(milliseconds * 22.05);
   return value < 110 ? 110 : value;
  }

  wchar_t at(size_t index)
  {return index < sText->size() ? (*sText)[index] : 0;}

  wchar_t next() {return at(i + 1);}

  void cop(int k)
  {
   Step step = {k, 0, dop3, dop};
   out->push_back(step);
  }

  void silence(int count)
  {
   Step step = {-1, count, 0, 0};
   out->push_back(step);
  }

  bool magk(wchar_t c)
  {return ((c == L'я') || (c == L'ё') || (c == L'ю') || (c == L'и') || (c == L'е')
   || (c == L'ь'));}

  int sogl1(int k)
  {
   int j;
   int fl1;
   if(magk(next()))
   {
    for(j = 0; j < 2; j++) cop(k + 4);
    cop(k + 5);
    fl1 = 1;
   }
   else
   {
    fl1 = 0;
    for(j = 0; j < 2; j++) cop(k);
    if((next() != L'а') && (next() != L'о') && (next() != L'у')) cop(k + 1);
    if(next() == L'а') cop(k + 2);
    if((next() == L'о') || (next() == L'у')) cop(k + 3);
   }
   return fl1;
  }

  int sogl2(int k)
  {
   int fl1;
   if(magk(next()))
   {
    cop(k + 3);
    fl1 = 1;
   }
   else
   {
    fl1 = 0;
    if((next() != L'а') && (next() != L'о') && (next() != L'у')) cop(k);
    if(next() == L'а') cop(k + 1);
    if((next() == L'о') || (next() == L'у')) cop(k + 2);
   }
   return fl1;
  }

  int sogl3(int k, int l)
  {
   if(l > 4) l = 4;
   int fl1, j;
   if(magk(next()))
   {
    for(j = 0; j < l; j++) cop(k + 1);
    fl1 = 1;
   }
   else
   {
    fl1 = 0;
    for(j = 0; j < l; j++) cop(k);
   }
   return fl1;
  }

  int fon2(size_t index)
  {
   int fl = 0;
   switch(at(index))
   {
    case L'г':
    case L'к':
    case L'х':
     if(magk(at(index + 1))) fl = 1;
     return fl + 6;
    case L'й': return 7;
    case L'л':
     if(magk(at(index + 1))) fl = 1;
     return fl + 9;
    case L'м':
    case L'б':
    case L'п':
    case L'в':
    case L'ф':
     if(magk(at(index + 1))) fl = 1;
     return fl + 12;
    case L'ж':
    case L'ш':
    case L'ц':
     return 15;
    case L'ч':
    case L'щ':
     return 16;
    case L'н':
    case L'д':
    case L'т':
    case L'з':
    case L'с':
    case L'р':
     if(magk(at(index + 1))) fl = 1;
     return fl + 15;
    default:
     return 0;
   }
  }

  void glas1(int k)
  {
   int j;
   switch(fl1)
   {
    case 0: cop(k); break;
    case 30: cop(k + 6); break;
    case 40: cop(k + 9); break;
    case 10: cop(k + 12); break;
    case 20:
    case 22: cop(k + 15); break;
   }
   cop(k + 1);
   cop(k + 2);
   j = fon2(i + 1);
   if((j - 1) % 3) cop(k + 3);
   else cop(k + 4);
   if(j != 0) cop(k + j);
  }

  void glas2(int k)
  {
   int j;
   switch(fl1)
   {
    case 0:
    case 1:
     cop(_y);
     cop(_y + 1);
     cop(k + 2);
     break;
    case 30: cop(k + 2); break;
    case 40: cop(k + 3); break;
    case 10: cop(k + 4); break;
    case 20:
    case 21:
     cop(k + 5);
     break;
   }
   cop(k);
   cop(k + 1);
   j = fon2(i + 1);
   if((j - 1) % 3) cop((k - _ya) * 17 / 6 + 3);
   else cop((k - _ya) * 17 / 6 + 4);
   if(j != 0) cop((k - _ya) * 17 / 6 + j);
  }

  void tish(int count) {silence(count);}

  // ------------------------------------------------------------------ the text half

  const wchar_t *bukva[32] =
  {
   L"а", L"бэ", L"вэ", L"гэ", L"дэ", L"е", L"жэ", L"зэ", L"и", L"ий", L"ка", L"эль",
   L"эм", L"эн", L"о", L"пэ", L"эр", L"эс", L"тэ", L"у", L"эф", L"ха", L"цэ", L"че",
   L"ша", L"ща", L"твёрдый", L"ы", L"мягкий", L"э", L"ю", L"я"
  };

  const wchar_t *bukvlat[26] =
  {
   L"а", L"бэ", L"цэ", L"дэ", L"е", L"эф", L"гэ", L"аш", L"и", L"йот", L"ка", L"эль",
   L"эм", L"эн", L"о", L"пэ", L"ку", L"эр", L"эс", L"тэ", L"у", L"вэ", L"дубль вэ",
   L"икс", L"игрик", L"зэд"
  };

  const wchar_t *symbol[33] =
  {
   L" пробел ", L" восклицательный ", L" кавычки ", L" диез ", L" доллар ",
   L" процент ", L" амперсант ", L" апостроф ", L" круглую открыть ",
   L" круглую закрыть ", L" звёздочка ", L" плюс ", L" запятая ", L" минус ",
   L" точка ", L" дробь ", L" двоеточие ", L" точка с запятой ", L" меньше ",
   L" равно ", L" больше ", L" вопрос ", L" знак ", L" квадратную открыть ",
   L" бэкслэж ", L" квадратную закрыть ", L" карэт ", L" подчерк ", L" грауф ",
   L" фигурнуюоткрыть ", L" вертикальная ", L" фигурнуюзакрыть ", L" тильда "
  };

  // tts.cpp had this table inline in tts(), one if per letter. Same entries, plus
  // DELTA 3: Ukrainian replaces three of them. One of the three is empty - the
  // library drops a Latin "a" rather than transliterating it, so "mama" comes out
  // "мм" and "nvda" "нвд". A slip in the original table, but it is what the shipped
  // library says.
  const wchar_t *translit(wchar_t c, Language language, Variant variant)
  {
   // DELTA 16: pseudo-English has its own values for four of these, and they are used
   // even where the Latin does not open the word and so is not read as English at all:
   // "омjом" is "омджом" and "омqом" "омкуом", and in Ukrainian "омaом" is "омаом"
   // where the Latin table drops the a and "омeом" is "омєом" rather than "омеом".
   if(variant == pseudoEnglish)
   {
    if(c == L'j') return L"дж";
    if(c == L'q') return L"ку";
    if(language == uk && c == L'a') return L"а";
    if(language == uk && c == L'e') return L"є";
   }
   if(language == uk)
    switch(c)
    {
     case L'a': return L"";
     case L'i': return L"і";
     case L'y': return L"й";
     default: break;
    }
   switch(c)
   {
    case L'a': return L"а"; case L'b': return L"б"; case L'c': return L"ц";
    case L'd': return L"д"; case L'e': return L"е"; case L'f': return L"ф";
    case L'g': return L"г"; case L'h': return L"х"; case L'i': return L"и";
    // j and q are not what the first tree's table says: "jа" is read "йа" and "aq" is
    // "акв", so the two of them transliterate to й and кв. Both are named the ordinary
    // way when they stand alone - "j" is "йот" - which is why the corpus never showed
    // it: it has no j or q inside a word.
    case L'j': return L"й"; case L'k': return L"к"; case L'l': return L"л";
    case L'm': return L"м"; case L'n': return L"н"; case L'o': return L"о";
    case L'p': return L"п"; case L'q': return L"кв"; case L'r': return L"р";
    case L's': return L"с"; case L't': return L"т"; case L'u': return L"у";
    case L'v': return L"в"; case L'w': return L"в"; case L'x': return L"кс";
    case L'y': return L"ы"; case L'z': return L"з";
    default: return 0;
   }
  }

  // DELTA 3 (1.0 and 2.0, "добавлена/улучшена поддержка украинского языка"): the
  // four letters 1251 does not have, folded onto letters ttw() knows, and the two
  // more folds Ukrainian takes. One pass, so і stays и rather than going on to ы.
  // г does not become х and щ does not become шч: measured, not assumed.
  const wchar_t *substitute(wchar_t c, Language language)
  {
   switch(c)
   {
    case L'і': return L"и";
    case L'ї': return L"йи";
    case L'є': return L"е";
    case L'ґ': return L"г";
    case L'е': return language == uk ? L"э" : 0;
    case L'и': return language == uk ? L"ы" : 0;
    default: return 0;
   }
  }

  // Text taken from the editable files is already written in the language of the file,
  // so the substitution must not touch it: a Ukrainian ru_letters.txt entry called
  // "жэтест" is said as written, not folded again. It is marked off with a pair of
  // private-use characters while it travels, and the marks come off here.
  const wchar_t verbatimOpen = 0xE000;
  const wchar_t verbatimClose = 0xE001;
  // A space that came from a name rather than from the text. It pauses like any other
  // but neither falls together with the space beside it nor is swallowed by the mark
  // that follows, the way the space a number leaves behind is not.
  const wchar_t heldSpace = 0xE002;

  bool apostrophe(wchar_t c);

  std::wstring verbatim(const std::wstring &text)
  {
   // An apostrophe written in one of the files is not the hard sign it would be in
   // Ukrainian text: uk_symbols.txt calls U+2810 "п'ята брайлівська крапка" and the
   // library says "пята", with the п soft.
   std::wstring bare;
   for(size_t n = 0; n < text.size(); n++)
    if(!apostrophe(text[n])) bare += text[n];
   return verbatimOpen + bare + verbatimClose;
  }

  std::wstring fold(const std::wstring &s, Language language)
  {
   std::wstring out;
   bool inside = false;
   for(size_t n = 0; n < s.size(); n++)
   {
    if(s[n] == verbatimOpen) {inside = true; continue;}
    if(s[n] == verbatimClose) {inside = false; continue;}
    const wchar_t *replacement = inside ? 0 : substitute(s[n], language);
    if(replacement) out += replacement;
    else out += s[n];
   }
   return out;
  }

  // The marks that swallow the space in front of them, and a second copy of
  // themselves with it: "ом . ом" is read exactly as "ом. ом", and "ом .. ом" as
  // "ом. ом" again. The semicolon and the colon do neither - "ом ;; ом" says both of
  // them, and keeps the space - and neither do the three marks outside ASCII: "ом —"
  // keeps its space where "ом ," does not. Measured over every ordered pair.
  bool absorbing(wchar_t c)
  {return c == L'.' || c == L'!' || c == L'?' || c == L',';}

  // The characters that end a clause. tts.cpp knew the six ASCII ones; the add-on
  // added three that are outside 1251 and are never named, only paused for - an
  // ellipsis like a full stop, both dashes like a comma.
  bool _Let(wchar_t c)
  {return ((c == L'.') || (c == L'!') || (c == L'?') || (c == L';') || (c == L':')
   || (c == L',') || (c == L'…') || (c == L'—') || (c == L'–'));}

  // ------------------------------------------------------------ DELTA 7: the numbers
  //
  // 2.0 "реализовано чтение чисел на украинском", and the Russian tables were redone
  // with it. tts.cpp spells the hundreds phonetically ("пятсот", "шессот") and never
  // agrees the scale word - it says "тысяч" whatever the count. The add-on writes
  // them properly and agrees them; the Ukrainian forms are the ones the library says
  // rather than the ones a dictionary would give.
  struct Numbers
  {
   const wchar_t *units[9];
   const wchar_t *feminine[2];
   const wchar_t *teens[10];
   const wchar_t *tens[8];
   const wchar_t *hundreds[9];
   const wchar_t *zero;
   const wchar_t *scales[3][3];
  };

  const Numbers numbers[2] =
  {
   {
    {L"один", L"два", L"три", L"четыре", L"пять", L"шесть", L"семь", L"восемь", L"девять"},
    {L"одна", L"две"},
    {L"десять", L"одиннадцать", L"двенадцать", L"тринадцать", L"четырнадцать",
     L"пятнадцать", L"шестнадцать", L"семнадцать", L"восемнадцать", L"девятнадцать"},
    {L"двадцать", L"тридцать", L"сорок", L"пятьдесят", L"шестьдесят", L"семьдесят",
     L"восемьдесят", L"девяносто"},
    {L"сто", L"двести", L"триста", L"четыреста", L"пятьсот", L"шестьсот", L"семьсот",
     L"восемьсот", L"девятьсот"},
    L"ноль",
    {{L"тысяча", L"тысячи", L"тысяч"}, {L"миллион", L"миллиона", L"миллионов"},
     {L"миллиард", L"миллиарда", L"миллиардов"}}
   },
   {
    {L"один", L"два", L"три", L"чотири", L"пъять", L"шість", L"сім", L"вісім", L"девъять"},
    {L"одна", L"дві"},
    {L"десять", L"одинадцять", L"дванадцять", L"тринадцять", L"чотирнадцять",
     L"пъятнадцять", L"шістнадцять", L"сімнадцять", L"вісімнадцять", L"девъятнадцять"},
    {L"двадцять", L"тридцять", L"сорок", L"пъятдесят", L"шістдесят", L"сімдесят",
     L"вісімдесят", L"девъяносто"},
    {L"сто", L"двісті", L"триста", L"чотириста", L"пъятсот", L"шістсот", L"сімсот",
     L"вісімсот", L"девъятсот"},
    L"нуль",
    {{L"тисячу", L"тисячі", L"тисяч"}, {L"мільйон", L"мільйоні", L"мільйонів"},
     {L"мілйард", L"мілйарді", L"мілйардів"}}
   }
  };

  const wchar_t *plural(int count, const wchar_t *const forms[3])
  {
   if(count % 100 >= 11 && count % 100 <= 14) return forms[2];
   if(count % 10 == 1) return forms[0];
   if(count % 10 >= 2 && count % 10 <= 4) return forms[1];
   return forms[2];
  }

  void append(std::wstring &s, const wchar_t *word)
  {
   if(!s.empty()) s += L' ';
   s += word;
  }

  // rcifr(): one group of up to three digits, as in tts.cpp. `clipped` comes back true
  // when the last word appended was a teen or a tens word: those two Russian tables
  // are the ones stored without a trailing space, which is why "10 1" is one pause
  // apart where "0 1" is two.
  void rcifr(const std::wstring &group, const Numbers &n, bool feminine,
   std::wstring &out, bool &clipped)
  {
   std::wstring u = std::wstring(3 - group.size(), L'0') + group;
   if(u[0] != L'0') {append(out, n.hundreds[u[0] - L'1']); clipped = false;}
   if(u[1] == L'1') {append(out, n.teens[u[2] - L'0']); clipped = true; return;}
   if(u[1] > L'1') {append(out, n.tens[u[1] - L'2']); clipped = true;}
   if(u[2] > L'0')
   {
    int unit = u[2] - L'0';
    if(feminine && unit <= 2) append(out, n.feminine[unit - 1]);
    else append(out, n.units[unit - 1]);
    clipped = false;
   }
  }

  // cifrtowords(): each leading zero is said, then the rest in groups of three.
  // tts.cpp counted the zeros out ("два ноля"); the library repeats "ноль" instead,
  // and past number_size digits it stops treating the run as a number at all and
  // reads the digits one by one.
  std::wstring cifrtowords(const std::wstring &digits, Language language,
   int numberSize, bool &clipped)
  {
   const Numbers &n = numbers[language];
   std::wstring out;
   clipped = false;
   if((int)digits.size() > numberSize)
   {
    for(size_t d = 0; d < digits.size(); d++)
     append(out, digits[d] == L'0' ? n.zero : n.units[digits[d] - L'1']);
    return out;
   }
   size_t zeros = 0;
   while(zeros < digits.size() && digits[zeros] == L'0') {append(out, n.zero); zeros++;}
   std::wstring rest = digits.substr(zeros);
   size_t groups = (rest.size() + 2) / 3;
   size_t position = 0;
   size_t leading = rest.size() % 3;
   for(size_t index = 0; index < groups; index++)
   {
    size_t take = index == 0 && leading ? leading : 3;
    std::wstring group = rest.substr(position, take);
    position += take;
    int count = 0;
    for(size_t d = 0; d < group.size(); d++) count = count * 10 + (group[d] - L'0');
    if(!count) continue;
    size_t scale = groups - index - 1;
    rcifr(group, n, scale == 1, out, clipped);
    if(scale >= 1 && scale <= 3)
    {
     append(out, plural(count, n.scales[scale - 1]));
     clipped = false;
    }
   }
   // Only the Russian tables are missing the trailing space; the Ukrainian ones all
   // have it, so a Ukrainian "10 1" is two pauses apart where the Russian is one.
   if(language == uk) clipped = false;
   return out;
  }

  // ------------------------------------------------------- DELTA 4: the letter names
  //
  // 2.1 "исправлены фонетические значения 15 букв кириллицы" and "для украинского
  // языка исправлены названия мягкого и твёрдого знаков", plus the four names the
  // 2009 tables never had. Recovered from the audio rather than guessed.
  struct Renamed {wchar_t character; const wchar_t *ru; const wchar_t *uk;};
  const Renamed renamed[] =
  {
   {L'й', L"и краткое", L"іот"},
   {L'л', L"эл", 0},
   {L'ъ', L"твёрдый знак", L"твердый знак"},
   {L'ь', L"мягкий знак", L"м'який знак"},
   {L'ч', 0, L"чє"},
   {L'y', L"игрек", L"іґрек"},
   {L'z', L"зэт", L"зет"},
   {L'i', 0, L"і"},
   {L'x', 0, L"ікс"},
   {L'і', L"и украинская ", L"і"},
   {L'є', L"е украинская", L"є"},
   {L'ї', L"йи украинская ", L"ї"},
   {L'ґ', L"гэ украинское ", L"ґе тверде "},
   // Letters Ukrainian does not have are named as the Russian ones they are.
   {L'ы', 0, L"ы російське"},
   {L'э', 0, L"э російське"},
   {L'ё', 0, L"ё російське"},
   {0, 0, 0}
  };

  // When a word is spelled out letter by letter, Ukrainian uses the Russian names and
  // lets the language substitution do the rest - "чл" is spelled "чэ эл", not "чє эл",
  // and "jx" ends "ыкс" rather than "ікс". The same is already true of the English
  // names for a Latin letter.
  const wchar_t *renameOf(wchar_t c, Language language, bool spelling)
  {
   // Spelled out in a Ukrainian word, й is "иот" - neither the "и краткое" it is
   // called on its own nor the "ий" of the 2009 table. Russian spells it "и краткое"
   // as usual.
   if(spelling && language == uk && c == L'й') return L"иот";
   if(spelling) language = ru;
   // The table is written in lower case, and a capital is named the same way as its
   // small letter: "Z" is "зэт" as "z" is, "Й" is "и краткое" as "й" is, and Ukrainian
   // calls both "I" and "i" "і".
   if(c >= L'A' && c <= L'Z') c = (wchar_t)(c + 32);
   if(c >= L'А' && c <= L'Я') c = (wchar_t)(c + 32);
   if(c == L'Ё') c = L'ё';
   for(const Renamed *r = renamed; r->character; r++)
    if(r->character == c)
    {
     if(language == uk && r->uk) return r->uk;
     return r->ru;
    }
   return 0;
  }

  bool apostrophe(wchar_t c);

  // DELTA 12 (2.0, "расширенный набор буквенных символов: вся кириллица, латиница и
  // греческий алфавит"): the names for everything outside the 1251 alphabet the 2009
  // tables held. Read off the library rather than invented - see tools/generate_names.py.
  int column(Language language, Variant variant)
  {return (language == uk ? 2 : 0) + (variant == pseudoEnglish ? 1 : 0);}

  const wchar_t *given(wchar_t c, Language language, Variant variant)
  {
   for(const Named *n = named; n->character; n++)
    if(n->character == c)
    {
     const wchar_t *say = n->say[column(language, variant)];
     return say && *say ? say : 0;
    }
   return 0;
  }

  // The same letter inside a word is not named but sounded: α on its own is "альфа",
  // and in "αβγ" it is only "а". A row that is there but null means the engine already
  // sounds the character right; an empty string means the library drops it.
  const wchar_t *sound(wchar_t c, Language language, Variant variant)
  {
   for(const Sounded *n = sounded; n->character; n++)
    if(n->character == c) return n->say[column(language, variant)];
   // The characters dropped in every mode are listed apart rather than given a row of
   // four empty strings each; for them the answer is the same empty string.
   for(const wchar_t *d = dropped; *d; d++)
    if(*d == c) return L"";
   return 0;
  }

  // Unicode blocks the rules treat as a whole, by their first and last code points.
  const wchar_t greekFirst = 0x0370, greekLast = 0x03FF;          // Greek and Coptic
  const wchar_t combiningFirst = 0x0300, combiningLast = 0x036F;  // Combining Diacritical Marks
  const wchar_t cyrillicFirst = 0x0400, cyrillicLast = 0x052F;    // Cyrillic and Cyrillic Supplement

  bool greek(wchar_t c) {return c >= greekFirst && c <= greekLast;}

  // The marks that hang on the letter in front of them rather than standing for a
  // sound of their own.
  bool combining(wchar_t c) {return c >= combiningFirst && c <= combiningLast;}

  // tts.cpp's single character branch, with the renamed letters in front of it. It is
  // no longer reached only when the whole text is one character: see DELTA 5.
  std::wstring name(wchar_t c, Language language, bool spelling)
  {
   const wchar_t *renamedTo = renameOf(c, language, spelling);
   if(renamedTo) return renamedTo;
   if(c == L'ё' || c == L'Ё') return L"ё";
   // All three apostrophes are called what the typewriter one is called.
   if(apostrophe(c)) return symbol[L'\'' - L' '];
   if(c >= L'а' && c <= L'я') return bukva[c - L'а'];
   if(c >= L'А' && c <= L'Я') return bukva[c - L'А'];
   if(c >= L'a' && c <= L'z') return bukvlat[c - L'a'];
   if(c >= L'A' && c <= L'Z') return bukvlat[c - L'A'];
   bool clipped = false;
   if(c >= L'0' && c <= L'9')
    return cifrtowords(std::wstring(1, c), language, 12, clipped);
   if(c >= L' ' && c < L'0') return symbol[c - L' '];
   if(c > L'9' && c < L'A') return symbol[c - 42];
   if(c > L'Z' && c < L'a') return symbol[c - 68];
   if(c > L'z' && c <= L'~') return symbol[c - 94];
   return std::wstring(1, c);
  }

  // In pseudo-English a Latin letter is called by its English name, not its Russian
  // one: "PDF" is "пи ди эф" where transliteration says "пэ дэ эф", and a lone "d" is
  // "ди". Ukrainian spells its own names for a letter standing alone, but an
  // abbreviation is spelled from the Russian strings and left to the language
  // substitution - which is why a lone "d" is "ді" there while "PDF" is "пы ды эф".
  const wchar_t *englishName(wchar_t c, Language language, bool spelling)
  {
   static const wchar_t *russian[26] = {L"эй", L"би", L"си", L"ди", L"и", L"эф",
    L"джи", L"эйч", L"ай", L"джей", L"кей", L"эл", L"эм", L"эн", L"оу", L"пи",
    L"кью", L"ар", L"эс", L"ти", L"ю", L"ви", L"дабл ю", L"экс", L"вай", L"зэд"};
   static const wchar_t *ukrainian[26] = {L"ей", L"бі", L"сі", L"ді", L"і", L"еф",
    L"джи", L"ейч", L"ай", L"джей", L"кєй", L"ел", L"ем", L"ен", L"оу", L"пі",
    L"кью", L"ар", L"ес", L"ті", L"ю", L"ві", L"дабл ю", L"екс", L"вай", L"зед"};
   if(c >= L'A' && c <= L'Z') c = (wchar_t)(c + 32);
   if(c < L'a' || c > L'z') return 0;
   return (spelling || language != uk ? russian : ukrainian)[c - L'a'];
  }

  std::wstring letterName(wchar_t c, Language language, Variant variant, bool spelling)
  {
   // A letter the user described in one of the *_letters.txt files is called what the
   // file says.
   const Letter *described = cfg ? cfg->letter(c, language, variant) : 0;
   if(described) return verbatim(described->name);
   const wchar_t *table = given(c, language, variant);
   if(table) return table;
   if(variant == pseudoEnglish)
   {
    const wchar_t *english = englishName(c, language, spelling);
    if(english) return english;
   }
   return name(c, language, spelling);
  }

  // ------------------------------------------------- DELTA 5: which letters are named
  //
  // 1.0 "чтение слов из одних согласных букв по буквам" and the single_preposition
  // setting of 2.0. A letter standing as a word is spoken by name; the exemption is
  // for the letters that are words in their own right, and only while such a letter
  // still has something to govern. "в лесу" keeps в as a sound, "кот в" names it.
  // The exempt set is per language: Russian reads a lone с and names з, Ukrainian
  // the reverse.
  // ------------------------------------------------ DELTA 11: the symbol names
  //
  // 2.0's "настройки произнесения ... прочих неалфавитных символов". tts.cpp named a
  // symbol only when it stood entirely alone; the add-on names them in a stream, at a
  // level the driver sets, and renamed a dozen of them. Which character is spoken at
  // which level was measured one character at a time.
  // Which symbols are spoken at which punctuation level, measured one character at a
  // time. These ten wait for "most"; every other symbol the table knows is spoken even
  // at "none", and a space is never spoken. The names come from symbol[] in tts.cpp and
  // already carry a space on each side.
  bool symbolSpoken(wchar_t c, int level, Language language)
  {
   const Symbol *described = cfg ? cfg->symbol(c, language) : 0;
   if(described) return described->level <= level;
   // Measured one character at a time: these are named whatever the level is set to, and
   // every other symbol waits for "most". A space is never named.
   if(std::wstring_view(L"#$%&*+/=@_№€").find(c) != std::wstring_view::npos) return true;
   if(c == L' ') return false;
   return level >= 2 && c >= L'!' && c <= L'~' && !((c >= L'0' && c <= L'9')
    || (c >= L'A' && c <= L'Z') || (c >= L'a' && c <= L'z'));
  }

  // Symbols the add-on renamed, recovered from the audio by tools/solve_name.py the same
  // way the letters were. The rest keep the names tts.cpp gives them.
  const wchar_t *renamedSymbol(wchar_t c, Language language)
  {
   // Ukrainian keeps its own names for some of them, and says nothing at all for a star
   // or an equals sign. The spellings are the ones that reproduce what the library says
   // rather than the ones a dictionary would give - "вєдсоткєв", not "відсотків".
   if(language == uk)
    switch(c)
    {
     case L'#': return L" решеєтка ";
     case L'$': return L" долар ";
     case L'%': return L" вєдсоткєв ";
     case L'@': return L" єт ";
     case L'_': return L" підкрєслення ";
     case L'€': return L" євро ";
     case L'*':
     case L'=': return L"";
     default: break;
    }
   switch(c)
   {
    case L'#': return L" решетка ";
    case L'*': return L" звезда ";
    case L'/': return L" слэш ";
    case L'@': return L" собака ";
    case L'-': return L" дефис ";
    case L'{': return L" фигурную открыть ";
    case L'}': return L" фигурную закрыть ";
    case L'^': return L" крышка ";
    case L'`': return L" акцент ";
    case L'\\': return L" бэкслэш ";
    // Outside ASCII, and so outside the table the names are indexed from. These two are
    // spoken whatever the level; the dashes and the ellipsis only pause.
    case L'№': return L" номер ";
    case L'€': return L" евро ";
    default: return 0;
   }
  }

  const wchar_t *symbolName(wchar_t c, Language language)
  {
   const Symbol *described = cfg ? cfg->symbol(c, language) : 0;
   if(described)
   {
    // Marked verbatim, as the letter names are: the file is already in its language.
    static std::wstring held;
    held = verbatim(described->name);
    return held.c_str();
   }
   const wchar_t *given = renamedSymbol(c, language);
   if(given) return given;
   if(c >= L' ' && c < L'0') return symbol[c - L' '];
   if(c > L'9' && c < L'A') return symbol[c - 42];
   if(c > L'Z' && c < L'a') return symbol[c - 68];
   if(c > L'z' && c <= L'~') return symbol[c - 94];
   return 0;
  }

  bool letter(wchar_t c)
  {
   // Anything one of the *_letters.txt files describes is a letter, whatever block it
   // comes from: the shipped files describe two Glagolitic ones.
   if(cfg && cfg->letter(c, cfgLanguage, cfgVariant)) return true;
   return (c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z')
    || (c >= L'а' && c <= L'я') || (c >= L'А' && c <= L'Я')
    || c == L'ё' || c == L'Ё'
    // DELTA 12: the whole of Cyrillic, not just the 1251 alphabet. One of these
    // standing as a word is named - "Ђ" is "дже" - and inside a word it is sounded,
    // so "оЂо" is "оджо". Greek is deliberately not here: it follows its own rule,
    // in the copy loop.
    || (c >= cyrillicFirst && c <= cyrillicLast);
  }

  // What counts as "not a consonant" when deciding whether a word is an abbreviation
  // to be spelled out. The soft and hard signs count: "кт" is read "ка тэ" but "кть",
  // "нь" and "къ" are read as they are written. Measured word by word - the first
  // tree has the same list without them and spells all three.
  bool vowel(wchar_t c)
  {
   return std::wstring_view(L"аоуыэяёюиеіїєьъАОУЫЭЯЁЮИЕІЇЄЬЪaeiouyAEIOUY").find(c)
    != std::wstring_view::npos;
  }

  // The typewriter apostrophe, the typographic one and the modifier letter, which the
  // library treats alike - Ukrainian is written with all three.
  // The grave accent is the fourth of these: "ом`ом" in Ukrainian is read the way
  // "ом'ом" is, with the hard sign and the iotated vowel behind it.
  bool apostrophe(wchar_t c)
  {return c == L'\'' || c == L'’' || c == L'ʼ' || c == L'`';}

  // The typewriter apostrophe and the modifier letter one are apostrophes wherever they
  // stand. The curly one and the grave accent are apostrophes only where they touch a
  // letter: "ом ’ ом" pauses twice, as anything unspoken does, where "ом ' ом" is read
  // with the hard sign and "`ом" opens with one.
  bool apostropheHere(const std::wstring &s, size_t position)
  {
   if(!apostrophe(s[position])) return false;
   if(s[position] == L'\'' || s[position] == L'ʼ') return true;
   return (position && letter(s[position - 1]))
    || (position + 1 < s.size() && letter(s[position + 1]));
  }

  bool preposition(wchar_t c, Language language, Variant variant)
  {
   if(c >= L'А' && c <= L'Я') c = (wchar_t)(c + 32);
   if(c >= L'A' && c <= L'Z') c = (wchar_t)(c + 32);
   if(c == L'Ё') c = L'ё';
   if(c == L'І') c = L'і'; if(c == L'Ї') c = L'ї';
   if(c == L'Є') c = L'є'; if(c == L'Ґ') c = L'ґ';
   // The Latin "a" counts too, and it is the only Latin letter that does: measured
   // over all 26 of them, standing between two words in both variants. Everywhere
   // else a lone Latin letter is named even when the Cyrillic one it transliterates
   // to would not be - "м b м" is "эм би эм", but "м a м" is "м а м".
   // Measured: in pseudo-English Russian does not exempt і, so "ом І ом" names it
   // there and reads it as a sound in the transliterating mode. Ukrainian keeps it in
   // both, where the name and the sound are the same letter anyway.
   const wchar_t *set = language == uk ? L"aавезикоуюяії"
    : variant == pseudoEnglish ? L"aабвежикосуыэюяё" : L"aабвежикосуыэюяёі";
   // The set is matched before the language substitution, so both cases of the
   // Latin letter reach it as themselves.
   return c && std::wstring(set).find(c) != std::wstring::npos;
  }

  std::wstring spell(const std::wstring &word, Language language, Variant variant)
  {
   std::wstring out;
   for(size_t n = 0; n < word.size(); n++)
   {
    // The Ukrainian apostrophe rides along inside the word, and a word read out letter
    // by letter says nothing for it: "нм'" is "эн эм", exactly as "нм" is.
    if(apostrophe(word[n])) continue;
    out += letterName(word[n], language, variant, true);
    out += L' ';
   }
   return out;
  }

  bool latinLetter(wchar_t c)
  {return (c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z');}

  // DELTA 13: in pseudo mode a word that *begins* with a Latin letter is read as one
  // English word rather than transliterated letter by letter, so it is replaced before
  // the copy loop below. Measured against the original: the Latin has to open the word.
  // "омcat" and "катcat" come out exactly as they do in Latin mode, and only "cat",
  // "cat1" and ".cat" are read as English. The reading is made from the whole word, and
  // the English rules pass over anything that is not a Latin letter without saying it,
  // so "catом" is "кэт" and the tail is lost - which is what the original does too.
  std::wstring readEnglish(const std::wstring &text)
  {
   std::wstring out;
   size_t position = 0;
   while(position < text.size())
   {
    if(!letter(text[position])) {out += text[position++]; continue;}
    size_t end = position;
    while(end < text.size() && letter(text[end])) end++;
    std::wstring word = text.substr(position, end - position);
    if(latinLetter(text[position]) && word.size() > 1) {
     std::wstring spoken = pseudo(word, cfgLanguage == uk);
     // The original names the input letter when conversion leaves just one sound.
     // For example, tо (Latin t, Cyrillic о) is "ти", and ah is "эй".
     bool apostrophePiece = cfgLanguage == uk &&
      ((position && apostrophe(text[position - 1])) || (end < text.size() && apostrophe(text[end])));
     if(spoken.size() == 1 && !apostrophePiece) {
      bool clear = end == text.size() || text[end] == L' ' || text[end] == L'-';
      bool governs = clear && end < text.size() && text.find_first_not_of(L' ', end) != std::wstring::npos;
      if(position == 0 && end == text.size())
       out += letterName(word[0], cfgLanguage, pseudoEnglish, false);
      else if(governs && cfg->config.singlePreposition && preposition(spoken[0], cfgLanguage, pseudoEnglish))
       out += spoken;
      else out += letterName(spoken[0], cfgLanguage, pseudoEnglish, false);
     } else out += spoken;
    } else out += word;
    position = end;
   }
   return out;
  }

  // Whether a word is read as sounds or spelled out letter by letter is decided for
  // each piece of it between apostrophes, not for the word as a whole: "мг’з" is
  // "эм гэ з", the two consonants spelled and the single letter sounded, and "ы’зh" is
  // "ы зэ аш". The apostrophe itself stays where it is, for the copy loop to turn into
  // the hard sign.
  std::wstring readWord(const std::wstring &core, Language language, Variant variant,
   const Config &config)
  {
   std::wstring out;
   size_t at = 0;
   while(at <= core.size())
   {
    size_t stop = at;
    while(stop < core.size() && !apostrophe(core[stop])) stop++;
    std::wstring piece = core.substr(at, stop - at);
    size_t letters = 0;
    bool hasVowel = false;
    for(size_t n = 0; n < piece.size(); n++)
    {
     const Letter *entry = cfg ? cfg->letter(piece[n], language, variant) : 0;
     if(letter(piece[n])) letters++;
     if(vowel(piece[n]) || (entry && entry->flag)) hasVowel = true;
    }
    // A word with no vowel in it at all is spelled out - 1.0's "чтение слов из одних
    // согласных букв по буквам".
    if(config.abbreviations && letters > 1 && !hasVowel)
     out += spell(piece, language, variant);
    else
     // Inside a word a described letter is the sound the file gives it. The swap
     // happens here rather than in the copy loop below, so that a name which contains
     // the letter itself - "ж" called "жэтест" - is not swapped a second time.
     for(size_t n = 0; n < piece.size(); n++)
     {
      const Letter *say = cfg ? cfg->letter(piece[n], language, variant) : 0;
      if(say) out += verbatim(say->sound);
      else out += piece[n];
     }
    if(stop < core.size()) out += core[stop];
    at = stop + 1;
   }
   return out;
  }

  std::wstring words(const std::wstring &s, Language language, Variant variant,
   const Config &config)
  {
   // A word, for the purposes of naming and spelling, is a run of letters: it ends at
   // anything that is not one, not only at a space. "ж9ы" is read "жэ девять ы" and
   // "g$h" is "гэ доллар аш", so the ж and the g are each a letter standing alone even
   // though a digit or a sign is stuck to them. In Ukrainian the apostrophe counts as
   // part of the run, being a letter there; in Russian it ends it, which is why
   // "п'ять" comes out "пэ ять".
   std::wstring out;
   size_t position = 0;
   while(position < s.size())
   {
    bool inWord = letter(s[position]) || (language == uk && apostropheHere(s, position));
    if(!inWord)
    {
     // single_punctuation names a mark that is the whole of what was asked for,
     // whatever the punctuation level says: with it on, "!" on its own is read out
     // and still pauses as a full stop afterwards.
     const wchar_t *mark = config.singlePunctuation && position == 0 && s.size() == 1
      ? symbolName(s[position], language) : 0;
     if(mark && *mark)
     {
      std::wstring named = mark;
      // The character itself is kept only where it still has to pause: a full stop
      // named this way pauses after its name, a dollar sign has nothing to add. It
      // goes on the end of the name with nothing between, and the name loses the
      // space it carries: ttw() scans backwards for the mark and stops at the first
      // space, so a space in front of it would put the widened gap at the end of the
      // name instead of at its beginning. The original reads "!" as " восклицатель-
      // ный!", with every gap widened from the first letter.
      if(_Let(s[position]))
      {
       while(!named.empty() && named[named.size() - 1] == L' ')
        named.erase(named.size() - 1);
       named += s[position];
       // The space the name carries is not lost, it moves behind the mark, where it
       // is worth one more word pause: the original's "!" ends 220 samples - the ten
       // milliseconds of word_pause - after ours did without it.
       named += heldSpace;
      }
      out += named;
      position++;
      continue;
     }
     out += s[position++];
     continue;
    }
    size_t end = position;
    std::wstring core;
    while(end < s.size() && (letter(s[end]) || (language == uk && apostropheHere(s, end))))
     core += s[end++];
    // The letters that are words in their own right keep their sound only while they
    // stand clear - with a space on each side - and still have something to govern.
    // "в лесу" keeps в; "кот в" names it, and so does "в (к) м", where к is no longer
    // a bare letter standing between two words.
    // Only what follows decides it. Anything at all in front of the letter leaves it
    // standing clear - a quote, a bracket, a digit, a mark - because the run of letters
    // began here and so whatever is in front is not one: ""в "" is read "в" the way
    // "кот в лесу" is. What comes after has to be a space or nothing, which is why
    // ""в"" is named and "в (к) м" names its к.
    // A hyphen behind it does not take that away either: "в-" and "в-кот" read the
    // в the way "в лесу" does, where "в)" and "в\"" name it.
    bool clear = end == s.size() || s[end] == L' ' || s[end] == L'-';
    bool governs = clear && end < s.size()
     && s.find_first_not_of(L' ', end) != std::wstring::npos;
    // A letter the files describe behaves like a letter that is a word in its own
    // right: standing between two words it keeps its sound, and only at the end of
    // everything is it called by its name.
    // A described Latin letter is still named where it stands alone, as any Latin
    // letter is; only a described Cyrillic one takes the exemption.
    const Letter *described = cfg ? cfg->letter(core.empty() ? 0 : core[0],
     language, variant) : 0;
    if(described && !core.empty() && latinLetter(core[0])) described = 0;
    if(core.size() == 1 && letter(core[0])
      && !(governs && (described
       || (config.singlePreposition && preposition(core[0], language, variant)))))
     out += letterName(core[0], language, variant, false);
    else if(core.size() == 1 && governs && described)
     out += verbatim(described->sound);
    else if(core.size() == 1 && governs && config.singlePreposition
      && preposition(core[0], language, variant) && latinLetter(core[0]))
     // An exempt Latin letter keeps its sound rather than its name, and the sound is
     // the Russian transliteration whatever the language: "a" between two words is "а"
     // in Ukrainian too, where the table would otherwise drop it altogether.
     out += translit((wchar_t)(core[0] >= L'A' && core[0] <= L'Z'
      ? core[0] + 32 : core[0]), ru, variant);
    else
     out += readWord(core, language, variant, config);
    position = end;
   }
   return out;
  }
 }

 Pauses defaultPauses()
 {
  // The values the NVDA driver sets when it starts. DELTA 1.
  Pauses p;
  p.word = 10;
  p.comma = 50;
  p.dot = 100;
  return p;
 }

 void ttw(const std::wstring &t, const Pauses &pauses, std::vector<Step> &result)
 {
  sText = &t;
  out = &result;
  size_t length = t.size();
  // The original sized these length/2, which a line of nothing but full stops
  // overruns. Same code, a safe bound.
  std::vector<size_t> bum1(length + 1, 0);
  std::vector<int> bum2(length + 1, 0);
  int bum = 0;
  for(size_t n = length; n-- > 0;)
  {
   if(t[n] == L'.' || t[n] == L';' || t[n] == L':' || t[n] == L'!') {bum2[bum] = 1; continue;}
   if(t[n] == L',') {bum2[bum] = 2; continue;}
   if(t[n] == L'?') {bum2[bum] = 5; continue;}
   if(bum2[bum] > 0 && (t[n] == L' ' || _Let(t[n]) || n == 0)) bum1[bum++] = n;
   // tts.cpp had "if(_Let(t[i])) i++;" here, undoing the loop's own step. For the six
   // marks it knew it was dead code - every one of them takes a continue above - but
   // the ellipsis and the two dashes reach it, and there it spins forever.
  }
  --bum;
  dop = dop1;
  dop3 = 0;
  fl1 = 0;

  int j = 0;
  int _a = j; j += 17;
  int _o = j; j += 17;
  int _u = j; j += 17;
  int __y = j; j += 17;
  int __e = j; j += 17;
  int _yaLocal = j; j += 6;
  _ya = _yaLocal;
  int _yo = j; j += 6;
  int _yu = j; j += 6;
  int _i = j; j += 17;
  int _e = j; j += 15;
  int _m = j; j += 2;
  int _b = j; j += 6;
  int _p = j; j += 4;
  int _v = j; j += 2;
  int _f = j; j += 2;
  int _n = j; j += 2;
  int _d = j; j += 6;
  int _t = j; j += 4;
  int _j = j++;
  int _sh = j++;
  int _z = j; j += 2;
  int _s = j; j += 2;
  int _r = j; j += 2;
  int _c = j++;
  int _ch = j++;
  int _shh = j++;
  int _g = j; j += 6;
  int _k = j; j += 4;
  int _h = j; j += 4;
  int _yLocal = j; j += 2;
  _y = _yLocal;
  int _l = j; j += 2;

  for(i = 0; i < length; i++)
  {
   if(_Let(t[i])) {dop = dop1; dop3 = 0;}
   if(bum >= 0)
   {
    if(i == bum1[bum])
    {
     if(bum2[bum] == 1 || bum2[bum] == 3 || bum2[bum] == 4 || bum2[bum] == 6) dop = dop1 * 3;
     if(bum2[bum] == 2) dop = 0;
     if(bum2[bum] == 5) {dop = 0; dop3 = dop1 * 2;}
     --bum;
    }
   }
   switch(t[i])
   {
    case L'б': fl1 = sogl1(_b) + 10; break;
    case L'д': fl1 = sogl1(_d) + 20; break;
    case L'г': fl1 = sogl1(_g) + 30; break;
    case L'т': silence(dlpaus); fl1 = sogl2(_t) + 20; break;
    case L'п': silence(dlpaus); fl1 = sogl2(_p) + 10; break;
    case L'к': silence(dlpaus * 2 / 3); fl1 = sogl2(_k) + 30; break;
    case L'х': fl1 = sogl2(_h) + 30; break;
    case L'м': fl1 = sogl3(_m, 3) + 10; break;
    case L'н': fl1 = sogl3(_n, 3) + 20; break;
    case L'л': fl1 = sogl3(_l, 3) + 40; break;
    case L'в': fl1 = sogl3(_v, 1) + 10; break;
    case L'ф': fl1 = sogl3(_f, 1) + 10; break;
    case L'з': fl1 = sogl3(_z, 1) + 20; break;
    case L'с': fl1 = sogl3(_s, 1) + 20; break;
    case L'р': fl1 = sogl3(_r, 1) + 20; break;
    case L'ж': cop(_j); fl1 = 22; break;
    case L'ш': cop(_sh); fl1 = 22; break;
    case L'ц': silence(dlpaus); cop(_c); fl1 = 22; break;
    case L'ч': silence(dlpaus); cop(_ch); fl1 = 23; break;
    case L'щ': cop(_shh); fl1 = 23; break;
    case L'й': cop(_y); cop(_y + 1); fl1 = 33; break;
    case L'ъ': fl1 = 0; break;
    case L'ь': fl1 = 1; break;
    case L' ':
     // DELTA 1: the original had dlpaus/10 here.
     silence(samples(pauses.word));
     fl1 = 0;
     break;
    case L'а':
     if((fl1 != 23) && (fl1 != 33)) glas1(_a);
     else
     {
      if(fl1 == 33) fl1 = 30;
      else fl1 = 21;
      glas2(_ya);
     }
     fl1 = 0;
     break;
    case L'о':
     if(i > 0 && (t[i - 1] == L'ь' || t[i - 1] == L'ъ')) {cop(_y); cop(_y + 1);}
     if((fl1 != 23) && (fl1 != 33)) glas1(_o);
     else
     {
      if(fl1 == 33) fl1 = 30;
      else fl1 = 21;
      glas2(_yo);
     }
     fl1 = 0;
     break;
    case L'у':
     // DELTA 2: the original tests fl1 != 31 here where а and о test 33, so у after
     // й was not iotated - "ойуо" came out with а35 а36 а37 where the library says
     // а99 а97 а98 а37. A typo in 2009, fixed by the add-on.
     if((fl1 != 23) && (fl1 != 33)) glas1(_u);
     else
     {
      if(fl1 == 33) fl1 = 30;
      else fl1 = 21;
      glas2(_yu);
     }
     fl1 = 0;
     break;
    case L'ы': glas1(__y); fl1 = 0; break;
    case L'э': glas1(__e); fl1 = 0; break;
    case L'я':
     if(fl1 == 33) fl1 = 31;
     if(fl1 != 22) glas2(_ya);
     else {fl1 = 20; glas1(_a);}
     fl1 = 0;
     break;
    case L'ё':
     if(fl1 == 33) fl1 = 31;
     if(fl1 != 22) glas2(_yo);
     else {fl1 = 20; glas1(_o);}
     fl1 = 0;
     break;
    case L'ю': glas2(_yu); break;
    case L'и':
     if(fl1 == 22) {fl1 = 20; glas1(__y);}
     else
     {
      switch(fl1)
      {
       case 1: cop(_y); cop(_y + 1); cop(_i + 5); break;
       case 0: cop(_i); break;
       case 30: cop(_i + 5); break;
       case 40: cop(_i + 8); break;
       case 10: cop(_i + 11); break;
       case 20: cop(_i + 14); break;
      }
      cop(_i + 1);
      cop(_i + 2);
      j = fon2(i + 1);
      if((((j - 1) % 3) == 0) || (j == 0)) cop(_i + 3);
      else cop(_i + 4);
      if(j != 0) cop(_i + j);
      else cop(_i + 3);
     }
     fl1 = 0;
     break;
    case L'е':
     if(fl1 == 22) {fl1 = 20; glas1(__e);}
     else
     {
      switch(fl1)
      {
       case 0:
       case 1: cop(_y); cop(_y + 1); cop(_e + 3); break;
       case 30: cop(_e + 3); break;
       case 40: cop(_e + 6); break;
       case 10: cop(_e + 9); break;
       case 20: cop(_e + 12); break;
      }
      cop(_e);
      cop(_e + 1);
      cop(_e + 2);
      j = fon2(i + 1);
      if(j != 0) cop(_e + j - 2);
      else cop(_e + 2);
     }
     fl1 = 0;
     break;
    // DELTA 1: tish() took dlinapaus for every mark; the driver now sets three, and
    // the marks split between two of them. The semicolon and the colon pause as a
    // comma does even though the backwards scan above groups them with the full stop
    // - they close the intonation like a sentence but stop like a clause. Brackets
    // pause like a comma even when the punctuation level does not name them.
    case L',':
    case L';':
    case L':':
    case L'—':
    case L'–':
    case L'(':
    case L')':
    case L'[':
    case L']': tish(samples(pauses.comma)); break;
    case L'.':
    case L'!':
    case L'…':
    case L'?': tish(samples(pauses.dot)); break;
   }
   (void)_a; (void)__e;
  }
 }

 std::wstring tts(const std::wstring &text, Language language, Variant variant,
  const Data &data, bool limitLength)
 {
  cfg = &data;
  cfgLanguage = language;
  cfgVariant = variant;
  const Config &config = data.config;
  // DELTA 6: tts.cpp had a branch of its own for a single character, and the library
  // has none. A lone "." only pauses instead of saying "точка", a lone "-" says
  // nothing at all, and a lone letter is named by the same rule that names it in the
  // middle of a sentence. The ordinary path gets all of them right.
  // A no-break space is a space, and so is a tab, and neither is a symbol with a name
  // of its own.
  std::wstring plain = text;
  for(size_t n = 0; n < plain.size(); n++)
   if(plain[n] == L'\u00A0' /* no-break space */ || plain[n] == L'\t'
    || plain[n] == L'\r' || plain[n] == L'\n')
    plain[n] = L' ';
  size_t first = plain.find_first_not_of(L' ');
  if(first == std::wstring::npos) return std::wstring();
  std::wstring prepared =
   words(plain.substr(first, plain.find_last_not_of(L' ') - first + 1), language,
    variant, config);
  if(variant == pseudoEnglish) prepared = readEnglish(prepared);
  std::wstring s1;
  size_t index = 0;
  size_t l = prepared.size();
  bool afterNumber = false;
  // Set when a character was taken out of the string rather than spoken: it leaves no
  // sound but still keeps the spaces on either side of it apart.
  bool dropped = false;
  bool inVerbatim = false;
  for(; index < l; index++)
  {
   wchar_t c = prepared[index];
   // Text taken from the editable files is already final: it is not transliterated,
   // its apostrophes are not hard signs and its digits are not spelled out. Only the
   // marks around it are passed on, for fold() to step over.
   if(c == verbatimOpen) {inVerbatim = true; s1 += c; continue;}
   if(c == verbatimClose) {inVerbatim = false; s1 += c; continue;}
   if(inVerbatim) {s1 += c; dropped = false; continue;}
   if(c == heldSpace)
   {
    s1 += L' ';
    afterNumber = true;   // held open the same way a number holds its space open
    dropped = false;
    continue;
   }
   // Two spaces collapse into one only when nothing stood between them. A symbol that
   // is not spoken is taken out of the string - it has to be, or the vowel before it
   // could not reach the letter after it - but it still separates: "ом \" ом" pauses
   // twice where "ом  ом" pauses once.
   bool collapse = !s1.empty() && c == L' ' && s1[s1.size() - 1] == L' '
    && !afterNumber && !dropped;
   bool wasDropped = dropped;
   bool afterNumberBefore = afterNumber;
   afterNumber = false;
   dropped = false;
   // A leading space is dropped; a leading clause mark is not. tts.cpp dropped both,
   // and the library keeps the mark: ".кот" opens with the full stop's pause, and "."
   // on its own is nothing but that pause.
   // A leading space is dropped, unless something stood before it that was taken out
   // of the string: "- v" opens with the pause the hyphen left behind.
   if((s1.empty() && c == L' ' && !wasDropped) || collapse)
    {dropped = wasDropped; continue;}
   if(absorbing(c))
   {
    // The mark takes the space in front of it, and a second copy of itself - but not
    // the space a number leaves behind: "0," pauses once for the number and again for
    // the comma.
    // The mark swallows the space in front of it only when the space is really in
    // front of it. Something unspoken standing between the two - a quotation mark, an
    // apostrophe - keeps them apart: "ы »," pauses where "ы," does not.
    bool ateSpace = false;
    if(!s1.empty() && s1[s1.size() - 1] == L' ' && !afterNumberBefore && !wasDropped)
     {s1.erase(s1.size() - 1); ateSpace = true;}
    // A second copy of the same mark is dropped only when it really is the second in
    // a row. Anything between them separates them as it separates two spaces, and a
    // space counts even though the mark has just swallowed it: ".'." and ". ." pause
    // twice where ".." pauses once.
    if(!s1.empty() && s1[s1.size() - 1] == c && !wasDropped && !ateSpace) continue;
   }
   const wchar_t *latin = translit(c >= L'A' && c <= L'Z' ? (wchar_t)(c + 32) : c,
    language, variant);
   if(latin) {s1 += latin; continue;}
   if(c >= L'А' && c <= L'Я') {s1 += (wchar_t)(c + 32); continue;}
   if(c == L'Ё' || c == L'ё') {s1 += L'ё'; continue;}
   // DELTA 7: a plus or a minus directly in front of a digit belongs to the number
   // and is read as a word - "-5" is "минус пять". Away from a digit the same
   // characters are ordinary symbols.
   bool signed_ = (c == L'+' || c == L'-') && index + 1 < l
    && prepared[index + 1] >= L'0' && prepared[index + 1] <= L'9';
   if(signed_ || (c >= L'0' && c <= L'9'))
   {
    if(signed_) index++;
    std::wstring digits;
    while(index < l && prepared[index] >= L'0' && prepared[index] <= L'9')
     digits += prepared[index++];
    --index;
    // Every word of a number carries a leading space, and a number of more than one
    // digit carries one more in front of the lot - which is why "ом 10" is two
    // pauses where "ом 5" is one. There is a trailing space too, except in Russian
    // after a teen or a tens word: those tables are stored without one.
    bool clipped = false;
    bool own = signed_ || digits.size() > 1;
    // A single digit takes a space in front of it where something stood there, and a
    // character that was taken out of the string counts: "'4" pauses before the
    // number the way "\" 4" does.
    if(!own && (wasDropped || (!s1.empty() && s1[s1.size() - 1] != L' ')))
     s1 += L' ';
    if(own) s1 += L' ';
    if(signed_)
    {
     s1 += c == L'-' ? (language == uk ? L"мінус" : L"минус") : L"плюс";
     s1 += L' ';
    }
    s1 += cifrtowords(digits, language, config.numberSize, clipped);
    if(!clipped) s1 += L' ';
    afterNumber = true;
    if(limitLength && s1.size() >= 400) break;
    continue;
   }
   // DELTA 8: in Ukrainian the apostrophe is a letter rather than punctuation.
   // Dropping it would let the following vowel soften the consonant before it,
   // turning "м'я" into "мя"; it separates exactly as a hard sign does, so that is
   // what it becomes. In Russian it leaves nothing behind - words() has already used
   // it to split the word, which is why "п'ять" is read "пэ ять".
   // Only the typewriter apostrophe is one wherever it stands. The curly one and the
   // grave accent are apostrophes between two letters and nothing but symbols on their
   // own: "ом ’ ом" pauses twice, as anything unspoken does, where "ом ' ом" is read
   // with the hard sign.
   if(apostrophe(c) && !symbolSpoken(c, config.punctuation, language))
   {
    // Where it is not an apostrophe it is an unspoken symbol, which says nothing and
    // still keeps apart whatever stood on either side of it.
    if(language == uk && apostropheHere(prepared, index)) {
     // A standalone apostrophe between already separated items is named. At the
     // beginning/end, next to a number, or inside a sounded word it only hardens.
     wchar_t before = index ? prepared[index - 1] : 0;
     bool separated = index && !(before >= L'0' && before <= L'9') &&
      ((!s1.empty() && (s1.back() == L' ' || _Let(s1.back()) || s1.back() == L'(' || s1.back() == L')'))
       || symbolSpoken(before, config.punctuation, language));
     wchar_t following = index + 1 < l ? prepared[index + 1] : 0;
     bool more = index + 1 < l && prepared.find_first_not_of(L' ', index + 1) != std::wstring::npos;
     if(separated && more && !letter(following) && !apostrophe(following)
       && !(following >= L'0' && following <= L'9'))
      {
       if(s1.empty() || s1.back() != L' ') s1 += L' ';
       s1 += L"апостроф ";
      }
     else s1 += L'ъ';
    }
    else dropped = true;
    continue;
   }
   // A Greek letter is named unless another Greek letter stands beside it, whatever
   // else is around: "коαт" is read "ко альфа т" and "оαβо" is "оабо". The rest of the
   // extended alphabet is named only when it stands as a word, which words() above has
   // already done, so here it is only ever sounded.
   if(greek(c) && !greek(index ? prepared[index - 1] : 0)
    && !greek(index + 1 < l ? prepared[index + 1] : 0))
   {
    const wchar_t *say = given(c, language, variant);
    if(say)
    {
     // Whether the name pauses away from what stands in front of it is written into
     // the table, not decided here: "омͰом" is "ом хета ом" and "омΑом" is
     // "омальфа ом", and the difference is a space the original keeps on the front of
     // one name and not the other. Where a space already stands there, or nothing
     // does, that one is not wanted twice - the same rule the symbol names follow.
     std::wstring word = say;
     if(!word.empty() && word[0] == L' ' && !afterNumberBefore && !wasDropped
      && (s1.empty() || s1[s1.size() - 1] == L' ')) word.erase(0, 1);
     s1 += word;
     continue;
    }
   }
   // DELTA 15: Ukrainian does not merely say nothing for the two final sigmas, it
   // takes them out of the text. Every other Greek letter it says nothing for still
   // stands between the spaces around it - "ом Ͱ ом" pauses twice - where "ом Ϣ ом"
   // pauses once, the way it would with nothing there at all. The same slip as the
   // Latin "a" in translit() above, in the other alphabet.
   if(language == uk && (c == L'\u03A2' /* unassigned, capital final sigma's place */
    || c == L'ς')) continue;
   // DELTA 14: a combining mark is named only where it stands between two things.
   // "ом ̆ ом" is "ом кратко ом" and ".̆." names it too, but on its own, at either end
   // of what was asked for, or stuck to a word - "ом̆ ом", "ом ̆ом" - it says nothing.
   if(combining(c))
   {
    wchar_t before = index ? prepared[index - 1] : 0;
    wchar_t after = index + 1 < l ? prepared[index + 1] : 0;
    if(!before || !after || letter(before) || letter(after))
    {
     dropped = true;
     continue;
    }
   }
   // Something that is not a letter at all - a sign like ± or µ, a combining mark -
   // is never named by words(), so it is named here. A letter is not: words() has
   // already decided whether this one stands alone, and here it can only be sounded.
   // A letter is sounded here - words() above has already decided whether this one
   // stands alone and is to be named. Something that is not a letter is named if the
   // table has a name for it, and only otherwise sounded: № is "номер", not nothing.
   // A clause mark is neither: the em dash, the en dash and the ellipsis are silent,
   // and the tables record that silence, but they still have to reach the rules to
   // make their pause, so they are kept out of both tables here.
   const wchar_t *table = _Let(c) ? 0
    : letter(c) || greek(c) || !given(c, language, variant)
    ? sound(c, language, variant) : 0;
   if(table)
   {
    s1 += table;
    // A character the library sounds as nothing still separates the spaces on either
    // side of it, the way an unspoken symbol does: "ом Ͱ ом" pauses twice. Only a
    // letter of the alphabet proper vanishes without trace.
    if(!*table) dropped = true;
    continue;
   }
   // What the library calls this character. The measured table wins where it has an
   // entry; the spellings in it are bare, and a name is written with a space on each
   // side, so it is padded to match - "г№" is "гэ номер", not "гэномер". Something the
   // table knows is spoken whatever the punctuation level says: it is a sign with a
   // name, not a mark.
   std::wstring padded;
   const wchar_t *spoken = symbolName(c, language);
   bool named = false;
   if(!letter(c) && !greek(c) && !_Let(c))
   {
    const wchar_t *say = given(c, language, variant);
    if(say)
    {
     // The table records what is said, not how it is spaced; a name is written with a
     // space on each side, so whatever spaces the entry carries are replaced by
     // exactly one on each side.
     std::wstring bare = say;
     while(!bare.empty() && bare[0] == L' ') bare.erase(0, 1);
     while(!bare.empty() && bare[bare.size() - 1] == L' ') bare.erase(bare.size() - 1);
     if(!bare.empty())
     {
      padded = L" " + bare + L" ";
      spoken = padded.c_str();
      named = true;
     }
    }
   }
   // An empty name means the language says nothing for this one, and it is dropped
   // like any symbol that is not spoken.
   if(spoken && *spoken && (named || symbolSpoken(c, config.punctuation, language)))
   {
    std::wstring word = spoken;
    // The names are written with a space on each side. At the start of the string
    // the leading one would be a pause before anything has been said, and where the
    // string already ends in a space it would be a second pause - unless something
    // unspoken stood between the two, which separates them as it does any pair.
    // The space a number leaves behind it does not collapse with the one a symbol
    // name brings: "5&" pauses twice between "пять" and "амперсант", where a spelled
    // letter before the same name pauses once.
    if(!word.empty() && word[0] == L' ' && !afterNumberBefore && !wasDropped
     && (s1.empty() || s1[s1.size() - 1] == L' ')) word.erase(0, 1);
    // Before a mark that also shapes the intonation the trailing space moves to the
    // other side, so that ttw()'s backwards scan finds the name as the word before
    // the mark rather than whatever follows it.
    if(_Let(c) && !word.empty() && word[word.size() - 1] == L' ')
    {
     word.erase(word.size() - 1);
     s1 += word;
     s1 += c;
     s1 += L' ';
     continue;
    }
    s1 += word;
    // The character itself is not kept once its name has been said: leaving it in
    // would put a second pause between the name and whatever follows.
    if(!_Let(c)) continue;
   }
   else if(spoken && !_Let(c) && c != L' '
    && std::wstring_view(L"()[]").find(c) == std::wstring_view::npos)
   {
    // Not spoken, and not kept either: the vowel before it looks straight through to
    // the next letter, which it could not do if the character stayed in the string.
    // It still counts as something having been there, so the spaces around it do not
    // fall together.
    dropped = true;
    continue;
   }
   s1 += c;
   if(limitLength && ((s1.size() > 500 && c == L' ') || (s1.size() > 400 && _Let(c)))) break;
  }
  return fold(s1, language);
 }

 void speak(const std::wstring &text, Language language, Variant variant,
  const Pauses &pauses, const Data &data, std::vector<Step> &result)
 {
  result.clear();
  ttw(tts(text, language, variant, data), pauses, result);
 }
}
