// Ordered bilingual rules extracted from the original library. See extract_pseudo.py.
#include "pseudo.h"
#include "pseudo_tables.h"
#include <cwchar>

namespace simple {
namespace {
bool member(wchar_t c, const wchar_t *set) { return c && std::wcschr(set, c); }
bool vowel(wchar_t c) { return member(c, L"AEIOU"); }
bool consonant(wchar_t c) { return c >= L'A' && c <= L'Z' && !vowel(c); }
wchar_t at(const std::wstring &s, int i) {
 return i >= 0 && (size_t)i < s.size() ? s[(size_t)i] : 0;
}
// Context matching is greedy, without backtracking. Y is a consonant here.
// # = one or more vowels, : = zero or more consonants, ^ = one consonant,
// . = voiced consonant, + = E/I/Y, % = E[LY|R|S|D] or ING (right only).
bool fits(const wchar_t *context, const std::wstring &s, int pos, int direction) {
 int count = (int)std::wcslen(context);
 for(int n = 0; n < count; ++n) {
  wchar_t c = context[direction > 0 ? n : count - n - 1];
  wchar_t value = at(s, pos);
  switch(c) {
   case L'#':
    if(!vowel(value)) return false;
    do { pos += direction; } while(vowel(at(s, pos)));
    break;
   case L':':
    while(consonant(at(s, pos))) pos += direction;
    break;
   case L'^':
    if(!consonant(value)) return false;
    pos += direction; break;
   case L'.':
    if(!member(value, L"BDVGJLMNRWZ")) return false;
    pos += direction; break;
   case L'+':
    if(!member(value, L"EIY")) return false;
    pos += direction; break;
   case L'%':
    if(direction < 0) return false;
    if(value == L'E') {
     ++pos;
     if(at(s, pos) == L'L' && at(s, pos + 1) == L'Y') pos += 2;
     else if(member(at(s, pos), L"RSD")) ++pos;
    } else if(value == L'I' && at(s, pos + 1) == L'N' && at(s, pos + 2) == L'G') pos += 3;
    else return false;
    break;
   default:
    if(c != value) return false;
    pos += direction;
  }
 }
 return true;
}
}
std::wstring pseudo(const std::wstring &word, bool ukrainian) {
 std::wstring text = L" ";
 for(wchar_t c : word) text += c >= L'a' && c <= L'z' ? (wchar_t)(c - 32) : c;
 text += L' ';
 std::wstring out;
 size_t pos = 1;
 while(pos + 1 < text.size() && text[pos] != L' ') {
  bool matched = false;
  for(const PseudoRule *rule = pseudoRules; rule->pattern; ++rule) {
   size_t length = std::wcslen(rule->pattern);
   if(text.compare(pos, length, rule->pattern) != 0) continue;
   if(!fits(rule->left, text, (int)pos - 1, -1) ||
      !fits(rule->right, text, (int)(pos + length), 1)) continue;
   out += ukrainian ? rule->uk : rule->ru;
   pos += length;
   matched = true;
   break;
  }
  if(!matched) ++pos;
 }
 return out;
}
}
