# Text preparation for the reconstructed SDE/NVDA bridge.
# Dictionary formats and limits follow the original add-on's help.html.
import re
from pathlib import Path

from ._sde_tables import TABLES

LEVELS = {"none": 0, "some": 1, "most": 2, "all": 3}
CYRILLIC = "абвгдеёжзийклмнопрстуфхцчшщъыьэюя"
LATIN = "abcdefghijklmnopqrstuvwxyz"
TRANSLIT = "а б ц д е ф г х и ж к л м н о п к р с т у в в кс ы з".split()
ENGLISH_NAMES = "эй би си ди и эф джи эйч ай джей кей эл эм эн оу пи кью ар эс ти ю ви даблъю экс уай зи".split()
RU_UNITS = "ноль один два три четыре пять шесть семь восемь девять".split()
UK_UNITS = "нуль один два три чотири п'ять шість сім вісім дев'ять".split()


def number(text, language="ru", max_digits=12):
    uk = language == "uk"
    units = UK_UNITS if uk else RU_UNITS
    if len(text) > max_digits:
        return " ".join(units[int(c)] for c in text)
    if not text.strip("0"):
        return " ".join([units[0]] * len(text))
    result = []
    while text.startswith("0"):
        result.append(units[0])
        text = text[1:]
    teens = ("десять одинадцять дванадцять тринадцять чотирнадцять п'ятнадцять шістнадцять сімнадцять вісімнадцять дев'ятнадцять" if uk else
             "десять одиннадцать двенадцать тринадцать четырнадцать пятнадцать шестнадцать семнадцать восемнадцать девятнадцать").split()
    tens = ("двадцять тридцять сорок п'ятдесят шістдесят сімдесят вісімдесят дев'яносто" if uk else
            "двадцать тридцать сорок пятьдесят шестьдесят семьдесят восемьдесят девяносто").split()
    hundreds = ("сто двісті триста чотириста п'ятсот шістсот сімсот вісімсот дев'ятсот" if uk else
                "сто двести триста четыреста пятьсот шестьсот семьсот восемьсот девятьсот").split()
    scales = ([(), ("тисяча", "тисячі", "тисяч"), ("мільйон", "мільйони", "мільйонів"), ("мільярд", "мільярди", "мільярдів")] if uk else
              [(), ("тысяча", "тысячи", "тысяч"), ("миллион", "миллиона", "миллионов"), ("миллиард", "миллиарда", "миллиардов")])
    groups = [text[max(0, end-3):end] for end in range(len(text), 0, -3)][::-1]
    for pos, digits in enumerate(groups):
        n = int(digits)
        if not n:
            continue
        scale = len(groups)-pos-1
        if n >= 100:
            result.append(hundreds[n//100-1])
        rest = n % 100
        if 10 <= rest < 20:
            result.append(teens[rest-10])
        else:
            if rest >= 20:
                result.append(tens[rest//10-2])
            if rest % 10:
                u = rest % 10
                result.append(("одна" if u == 1 else "дві" if uk else "две") if scale == 1 and u in (1, 2) else units[u])
        if scale:
            form = 2 if 11 <= n % 100 <= 14 else 0 if n % 10 == 1 else 1 if 2 <= n % 10 <= 4 else 2
            result.append(scales[scale][form])
    return " ".join(result)


def _lines(path):
    try:
        text = path.read_text(encoding="utf-8-sig")
    except (OSError, UnicodeError):
        return []
    return [line for line in text.splitlines() if line and not line.startswith(("#", ";"))]


class TextProcessor:
    def __init__(self, directory):
        self.directory = Path(directory)
        self.config = {}
        for line in _lines(self.directory / "config.txt"):
            if "=" in line:
                key, value = line.split("=", 1)
                self.config[key.strip()] = value.strip()
        self.tables = {}
        for language in ("ru", "uk"):
            for variant in ("latin", "pseudo"):
                self.tables[language, variant] = self._load(language, variant)

    def integer(self, key, default, low=0, high=1000):
        try:
            return max(low, min(high, int(self.config.get(key, str(default)).split(";")[0])))
        except ValueError:
            return default

    def _load(self, language, variant):
        prefix = ("en_" if variant == "pseudo" else "") + language
        names = dict(zip("абвгдежзийклмнопрстуфхцчшщъыьэюя", TABLES["bukva"]))
        names["ё"] = "ё"
        names.update(zip(LATIN, ENGLISH_NAMES if variant == "pseudo" else TABLES["bukvlat"]))
        sounds = dict(zip(LATIN, TRANSLIT))
        sounds.update({c: c for c in CYRILLIC})
        sounds.update({"і": "и", "ї": "йи", "є": "е", "ґ": "г"})
        names.update({"і": "и", "ї": "йи", "є": "е", "ґ": "гэ"})
        vowels = set("аеёиоуыэюяъьіїєaeiouy")
        if language == "uk":
            sounds.update({"г": "х", "ґ": "г", "и": "ы", "і": "и", "ї": "йи", "є": "йэ", "е": "э", "щ": "шч"})
            names.update({"г": "хэ", "ґ": "гэ", "и": "ы", "і": "и", "ї": "йи", "є": "йэ", "е": "э", "щ": "шча"})
            vowels.update("іїє")
        for line in _lines(self.directory / (prefix + "_letters.txt"))[:512]:
            fields = line[1:].split(line[0])
            if len(fields) < 5:
                continue
            upper, lower, name, sound, vowel = fields[:5]
            if len(upper) != 1 or len(lower) != 1:
                continue
            for char in (upper, lower):
                names[char] = name[:32]
                sounds[char] = sound[:8]
                if vowel == "1":
                    vowels.add(char)
                else:
                    vowels.discard(char)
        symbols = {}
        punctuation = " !\"#$%&'()*+,-./:;<=>?@[\\]^_`{|}~"
        for char, name in zip(punctuation, TABLES["symbol"]):
            level = 1 if char in ".,!?;:" else 2 if char in "()[]{}\"'-" else 3
            symbols[char] = (name.strip(), level)
        for line in _lines(self.directory / (language + "_symbols.txt"))[:512]:
            fields = line[1:].split(line[0])
            if len(fields) >= 3 and len(fields[0]) == 1:
                symbols[fields[0]] = (fields[1], LEVELS.get(fields[2], 3))
        dictionary = []
        for line in _lines(self.directory / (prefix + "_dict.txt"))[:5000]:
            fields = line[1:].split(line[0])
            if len(fields) < 2 or not fields[0]:
                continue
            source, replacement = fields[0][:64], fields[1][:64]
            core = source.strip("*")
            if not core:
                continue
            pattern = ("" if source.startswith("*") else r"(?<!\w)") + re.escape(core) + ("" if source.endswith("*") else r"(?!\w)")
            flags = re.IGNORECASE if len(fields) > 2 and "i" in fields[2] else 0
            dictionary.append((re.compile(pattern, flags), replacement))
        return names, sounds, vowels, symbols, dictionary

    def prepare(self, text, language="ru", variant="latin", use_dictionary=True):
        language = "uk" if language and language.lower().startswith("uk") else "ru"
        variant = "pseudo" if variant == "pseudo" else "latin"
        names, sounds, vowels, symbols, dictionary = self.tables[language, variant]
        if use_dictionary:
            for pattern, replacement in dictionary:
                text = pattern.sub(lambda match: replacement, text)
        text = text.lower()
        level = LEVELS.get(self.config.get("punctuation", "none"), 0)
        single = len(text) == 1
        output = []
        # Keep punctuation as boundaries, so the SDE engine can apply intonation.
        for token in re.findall(r"[^\W\d_]+|[0-9]+|[\s\S]", text, re.UNICODE):
            if token.isascii() and token.isdigit():
                spoken = number(token, language, self.integer("number_size", 12, 1, 12))
                output.append(" " + "".join(sounds.get(c, c) for c in spoken) + " ")
            elif all(c in sounds for c in token):
                spell = single or (len(token) == 1 and token in LATIN) or (len(token) == 1 and not self.integer("single_preposition", 1, 0, 1))
                spell |= len(token) > 1 and self.integer("abbreviations", 1, 0, 1) and not any(c in vowels for c in token)
                output.append(" ".join(names.get(c, c) for c in token) if spell else "".join(sounds[c] for c in token))
            elif token in symbols:
                name, required = symbols[token]
                if level >= required or (single and self.integer("single_punctuation", 0, 0, 1)):
                    output.append(" " + name + " ")
                if token in ".,!?;:":
                    output.append(token)
                elif token.isspace() or token in "-_":
                    output.append(" ")
            elif token.isspace() or token in "–—":
                output.append(" ")
            else:
                output.append("".join(sounds.get(c, "") for c in token))
        return "".join(c for c in "".join(output) if c in CYRILLIC or c in " .,!?:;")
