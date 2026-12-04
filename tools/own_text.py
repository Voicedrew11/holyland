#!/usr/bin/env python3
"""Holyland's own words and their translations (port/include/port/own_text.h, port/text/, docs/port/DISCS.md
"Holyland's own words").

The English is in the code. This finds it, so that every language's file can be checked against it:

    python3 tools/own_text.py check              every word translated into every language, formats alike (a test)
    python3 tools/own_text.py list               the words, one per line, with where each was found
    python3 tools/own_text.py missing fr > a.json   the words French lacks, as {"English": ""} to fill in
    python3 tools/own_text.py merge fr a.json    the filled-in words written into port/text/fr.inc
    python3 tools/own_text.py tidy               every language's file rewritten in the words' order, unused ones out

Where the words are found (SOURCES):
- "shown" files: the player menu's, the setup's and the launcher's C++ and RML, whose text goes through RmlUi's
  TranslateString (port/ui/player_ui.cpp, launcher/window.cpp): every string literal and RML text that reads as
  words, less the ones NOT_WORDS names;
- "marked" files: only the words in port_own_text("..."), own_text_in("...", ...), and OWN_WORD("..."); the
  game patches (patches/) are marked files too, the lines they add.

A word with a format's conversions (%d, %s) or that the code joins to other text with + in a "shown" file is
translated whole only if the code asks for it (port_own_text on the format): `check` names any that is not.
"""
import json
import os
import re
import sys

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
TEXT = os.path.join(ROOT, "port", "text")
LANGUAGES = ("fr", "de", "it", "es", "ja")

# (path, how its words are found): "shown" or "marked"
SOURCES = [
    ("port/ui/settings_rows.cpp", "shown"),
    ("port/ui/mods_rows.cpp", "shown"),
    ("port/ui/player_ui.cpp", "shown"),
    ("port/ui/rows_rml.cpp", "shown"),
    ("port/ui/setup_pages.cpp", "shown"),
    ("port/ui/setup_view.cpp", "shown"),
    ("port/ui/setup_model.cpp", "shown"),
    ("port/ui/emulator_saves.cpp", "shown"),
    ("port/ui/res/menu.rml", "shown"),
    ("launcher/session.cpp", "shown"),
    ("launcher/setup_pages.cpp", "shown"),
    ("launcher/setup_flow.cpp", "shown"),
    ("launcher/window.cpp", "shown"),
    ("launcher/res/home.rml", "shown"),
    ("launcher/res/setup.rml", "shown"),
    ("launcher/res/building.rml", "shown"),
    ("launcher/res/failed.rml", "shown"),
    ("launcher/res/stopped.rml", "shown"),
    ("launcher/res/updating.rml", "shown"),
    ("launcher/res/update_failed.rml", "shown"),
]
MARKED_DIRS = ["game", "port/include", "port/platform", "port/overlay", "port/ui", "port/sdk", "launcher", "port/gs/scene"]

MARKERS = ("port_own_text", "own_text_in", "OWN_WORD", "own_format", "port_own_format", "port_own_glyphs", "Smith_InfoWord")
# calls whose literals are never shown to the player
QUIET_CALLS = {"fprintf", "printf", "port_event", "getenv", "snprintf_path", "Log", "find_attribute", "tab_of",
               "set_classes", "show_page", "take_action", "scroll_to_end", "field", "set_field", "GetElementById",
               "SetAttribute", "GetAttribute", "SetClass", "IsClassSet", "LoadFontFace", "LoadDocument",
               "LoadDocumentFromMemory", "port_settings_key", "strcmp", "strncmp", "fopen", "open_file",
               "find_setting_row", "input_rml", "key_rml", "key_glyph_rml", "set_rml", "SetProperty", "RemoveProperty",
               "Dispatch", "GetParameter", "SDL_SetHint", "SDL_GetHint", "cJSON_GetObjectItem",
               "cJSON_AddStringToObject", "cJSON_AddBoolToObject", "cJSON_AddNumberToObject", "port_log"}

NOT_WORDS_FILE = os.path.join(TEXT, "not_words.txt")


def c_unescape(body):
    out, i = [], 0
    while i < len(body):
        c = body[i]
        if c != "\\":
            out.append(c)
            i += 1
            continue
        n = body[i + 1]
        i += 2
        if n == "n":
            out.append("\n")
        elif n == "t":
            out.append("\t")
        elif n in "\\\"'?":
            out.append(n)
        elif n == "x":
            m = re.match(r"[0-9a-fA-F]+", body[i:])
            out.append(chr(int(m.group(0), 16)))
            i += len(m.group(0))
        elif n in "01234567":
            m = re.match(r"[0-7]{0,2}", body[i:])
            out.append(chr(int(n + m.group(0), 8)))
            i += len(m.group(0))
        else:
            out.append(n)
    # (UTF-8 bytes written as \x escapes are rare here; the files are UTF-8)
    return "".join(out)


def c_escape(text):
    out = text.replace("\\", "\\\\").replace("\"", "\\\"").replace("\n", "\\n").replace("\t", "\\t")
    return out


class Literal:
    def __init__(self, text, line, call, joined, prefix):
        self.text = text      # the adjacent literals joined
        self.line = line
        self.call = call      # the function whose argument it is ("" when none)
        self.joined = joined  # + before or after it
        self.prefix = prefix  # u8, L, R ... (a raw string is skipped)


def c_literals(source):
    """The string literals of C or C++ source, adjacent ones joined, with the call each is an argument of"""
    out = []
    i, n, line = 0, len(source), 1
    stack = []  # for each open paren: the identifier before it
    last_ident = ""
    pending = None  # [texts, line, call, joined_before]
    last_sig = ""   # the last significant character before a literal group

    def flush(next_char):
        nonlocal pending
        if pending is not None:
            texts, ln, call, before = pending
            out.append(Literal("".join(texts), ln, call, before or next_char == "+", ""))
            pending = None

    while i < n:
        c = source[i]
        if c == "\n":
            line += 1
            i += 1
            continue
        if c.isspace():
            i += 1
            continue
        if source.startswith("//", i):
            j = source.find("\n", i)
            i = n if j < 0 else j
            continue
        if source.startswith("/*", i):
            j = source.find("*/", i + 2)
            j = n if j < 0 else j + 2
            line += source.count("\n", i, j)
            i = j
            continue
        if c == "#" and (i == 0 or source[source.rfind("\n", 0, i) + 1:i].strip() == ""):
            # a preprocessor line (#include "x.h"): to its end, with continuations
            j = i
            while True:
                k = source.find("\n", j)
                if k < 0:
                    j = n
                    break
                if source[k - 1] == "\\":
                    j = k + 1
                    continue
                j = k
                break
            line += source.count("\n", i, j)
            i = j
            continue
        if c == "'":
            j = i + 1
            while j < n and source[j] != "'":
                j += 2 if source[j] == "\\" else 1
            i = j + 1
            last_sig = "'"
            continue
        m = re.match(r'(u8|u|U|L)?(R)?"', source[i:i + 4])
        if m and (i == 0 or not (source[i - 1].isalnum() or source[i - 1] == "_")):
            start = i + len(m.group(0))
            if m.group(2):
                d_end = source.index("(", start)
                delim = source[start:d_end]
                end = source.index(")" + delim + "\"", d_end)
                flush("")
                out.append(Literal(source[d_end + 1:end], line, "", False, "R"))
                line += source.count("\n", i, end)
                i = end + len(delim) + 2
                continue
            j = start
            while source[j] != "\"":
                j += 2 if source[j] == "\\" else 1
            text = c_unescape(source[start:j])
            if pending is None:
                call = stack[-1] if stack and last_sig in "(," else ""
                pending = [[text], line, call, last_sig == "+"]
            else:
                pending[0].append(text)
            i = j + 1
            continue
        if pending is not None:
            flush(c)
        if c.isalpha() or c == "_":
            m = re.match(r"[A-Za-z_][A-Za-z_0-9]*", source[i:])
            last_ident = m.group(0)
            i += len(last_ident)
            last_sig = "a"
            continue
        if c == "(":
            stack.append(last_ident)
        elif c == ")":
            if stack:
                stack.pop()
        if c not in "(,+":
            last_ident = "" if c not in ":" else last_ident
        last_sig = c
        i += 1
    flush("")
    return out


def rml_texts(source):
    """An RML document's text: what is between its tags (the title's too), trimmed"""
    body = re.sub(r"<!--.*?-->", "", source, flags=re.S)
    body = re.sub(r"<style>.*?</style>", "", body, flags=re.S)
    out = []
    for m in re.finditer(r">([^<]+)<", body):
        text = " ".join(m.group(1).split())
        text = text.replace("&amp;", "&").replace("&lt;", "<").replace("&gt;", ">").replace("&quot;", "\"")
        if text:
            out.append(Literal(text, body.count("\n", 0, m.start()) + 1, "", False, ""))
    return out


def not_words():
    if not os.path.exists(NOT_WORDS_FILE):
        return set()
    out = set()
    for raw in open(NOT_WORDS_FILE, encoding="utf-8"):
        raw = raw.rstrip("\n")
        if raw and not raw.startswith("#"):
            out.add(c_unescape(raw))
    return out


def reads_as_words(text):
    """A literal that a player could read: letters, and not code (RML, a key, an id, a file name, a format alone)"""
    if not re.search(r"[A-Za-z]{2}", text):
        return False
    if re.search(r"[<>{}=]|&[a-z]+;", text):
        return False
    if re.fullmatch(r"[a-z0-9_.\-/:]+", text):  # an id, a key in settings.json, a file name, a path
        return False
    if re.fullmatch(r"[A-Za-z0-9_\-]+\.[a-z0-9]{1,5}", text):  # a file
        return False
    if re.fullmatch(r"(%[-+ 0-9.]*[a-z]+|[^A-Za-z])*", text):
        return False
    return True


CONVERSION = re.compile(r"%[-+ #0]*[0-9*]*(\.[0-9*]+)?(hh|h|ll|l|z|j|t)?[diouxXeEfgGcsp%]")


def conversions(text):
    return [m.group(0)[-1] for m in CONVERSION.finditer(text) if not m.group(0).endswith("%%")]


def marked_files():
    shown = {p for p, _ in SOURCES}
    for d in MARKED_DIRS:
        for base, _, names in os.walk(os.path.join(ROOT, d)):
            for name in sorted(names):
                if name.endswith((".c", ".cpp", ".h", ".hpp")):
                    path = os.path.relpath(os.path.join(base, name), ROOT).replace(os.sep, "/")
                    if path not in shown and not path.startswith(("launcher/tests/", "launcher/build/")):
                        yield path


def words(warnings=None):
    """{english: [where, ...]}, in the order found"""
    found = {}
    skip = not_words()

    def add(text, where):
        found.setdefault(text, []).append(where)

    for path, how in SOURCES:
        full = os.path.join(ROOT, path)
        source = open(full, encoding="utf-8").read()
        lits = rml_texts(source) if path.endswith(".rml") else c_literals(source)
        expanded = []
        for lit in lits:  # (a raw string of RML: its text, as RmlUi reads it)
            if lit.prefix == "R" or (path.endswith(".cpp") and re.search(r"<[a-z]+[ >]", lit.text)):
                expanded += [Literal(t.text, lit.line + t.line - 1, "", False, "") for t in rml_texts(lit.text)]
            else:
                expanded.append(lit)
        for lit in expanded:
            where = "%s:%d" % (path, lit.line)
            if lit.call in MARKERS:
                add(lit.text, where)
                continue
            if lit.call in QUIET_CALLS or lit.text in skip or not reads_as_words(lit.text):
                continue
            add(lit.text, where)
            if warnings is not None and (conversions(lit.text) or lit.joined):
                warnings.append("%s: \"%s\" is %s: translated only as port_own_text(...) on the whole" % (
                    where, c_escape(lit.text), "a format" if conversions(lit.text) else "joined to other text"))
    for path in marked_files():
        source = open(os.path.join(ROOT, path), encoding="utf-8", errors="replace").read()
        if not any(m + "(" in source for m in MARKERS):
            continue
        for lit in c_literals(source):
            if lit.call in MARKERS and lit.prefix != "R":
                add(lit.text, "%s:%d" % (path, lit.line))
    for path in patch_files():  # the game code's PC edits: the lines they add (a removed or kept line: blank)
        lines = open(os.path.join(ROOT, path), encoding="utf-8", errors="replace").read().split("\n")
        added = "\n".join(l[1:] if l.startswith("+") and not l.startswith("+++") else "" for l in lines)
        for lit in c_literals(added):
            if lit.call in MARKERS and lit.prefix != "R":
                add(lit.text, "%s:%d" % (path, lit.line))
    return found


def patch_files():
    for base, _, names in os.walk(os.path.join(ROOT, "patches")):
        for name in sorted(names):
            if name.endswith(".patch"):
                yield os.path.relpath(os.path.join(base, name), ROOT)


INC_LINE = re.compile(r'^\s*\{\s*"((?:[^"\\]|\\.)*)"\s*,\s*"((?:[^"\\]|\\.)*)"\s*\},\s*$')


def read_language(language):
    path = os.path.join(TEXT, language + ".inc")
    out = {}
    if not os.path.exists(path):
        return out
    for raw in open(path, encoding="utf-8"):
        m = INC_LINE.match(raw)
        if m:
            out[c_unescape(m.group(1))] = c_unescape(m.group(2))
    return out


LANGUAGE_NAMES = {"fr": "French", "de": "German", "it": "Italian", "es": "Spanish", "ja": "Japanese"}


def write_language(language, table, order):
    path = os.path.join(TEXT, language + ".inc")
    lines = ["// Holyland's own words in %s: {English, %s}, one a line, in the order tools/own_text.py finds the"
             % (LANGUAGE_NAMES[language], LANGUAGE_NAMES[language]),
             "// English in the code. Written by tools/own_text.py (merge, tidy); port/include/port/own_text.h. UTF-8.",
             "// Terms as the disc of this language has them (tools/text_glossary.py)."]
    for english in order:
        if english in table:
            lines.append('{"%s", "%s"},' % (c_escape(english), c_escape(table[english])))
    open(path, "w", encoding="utf-8").write("\n".join(lines) + "\n")


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    command = sys.argv[1]
    if command == "list":
        for english, where in words().items():
            print("%s\t%s" % (c_escape(english), " ".join(where)))
        return
    if command == "missing":
        language = sys.argv[2]
        have = read_language(language)
        missing = {e: "" for e in words() if e not in have}
        json.dump(missing, sys.stdout, ensure_ascii=False, indent=1)
        print()
        return
    if command == "merge":
        language, file = sys.argv[2], sys.argv[3]
        table = read_language(language)
        new = json.load(open(file, encoding="utf-8"))
        known = words()
        for english, text in new.items():
            if text and english in known:
                table[english] = text
        write_language(language, table, list(known))
        return
    if command == "tidy":
        order = list(words())
        for language in LANGUAGES:
            write_language(language, read_language(language), order)
        return
    if command == "check":
        warnings = []
        known = words(warnings)
        problems = []
        for language in LANGUAGES:
            table = read_language(language)
            for english in known:
                if english not in table:
                    problems.append("%s: no translation of \"%s\" (%s)" % (language, c_escape(english),
                                                                            known[english][0]))
                elif conversions(english) != conversions(table[english]):
                    problems.append("%s: \"%s\" has other conversions than \"%s\"" % (
                        language, c_escape(table[english]), c_escape(english)))
            for english in table:
                if english not in known:
                    problems.append("%s: \"%s\" is not used (tools/own_text.py tidy)" % (language, c_escape(english)))
        for line in warnings + problems:
            print(line)
        print("%d words, %d problems, %d warnings" % (len(known), len(problems), len(warnings)))
        sys.exit(1 if problems or warnings else 0)
    sys.exit(__doc__)


if __name__ == "__main__":
    main()
