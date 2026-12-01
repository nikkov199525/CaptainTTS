// Pseudo-English, the second way the synthesizer reads non-cyrillic text.
//
// Transliteration spells a Latin word out letter by letter with a fixed table; this reads
// it as English and writes the result using the selected language, which is what the library does
// in the "pseudo" variant. See pseudo.cpp.
#pragma once
#include <string>

namespace simple
{
 std::wstring pseudo(const std::wstring &word, bool ukrainian);
}
