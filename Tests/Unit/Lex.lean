/-
  Tests.Unit.Lex — unit test group "lex". pp-tokenizer (phases 1-3) and UTF-8/UTF-16 vectors.
  OWNER: see tasks_manifest.json (Wave 1 writes the vectors; Wave 2 implementations must pass them).

  Conventions used by the vectors below:
  - `spellings` compares the exact spelling (`text`) of every pp-token; on a lexing error the
    result is a single `"ERROR: ..."` entry, so error cases are tested with `isError` instead.
  - Expected values follow ISO/IEC 9899:2024 §5.1.1.2 (phases 1-3) and §6.4:
    * maximal munch for punctuators (digraphs keep their digraph spelling),
    * pp-numbers absorb `e+`, `E-`, `p+` ... sign pairs and C23 digit separators `'`,
    * header-names are NOT produced by a context-free pp-tokenizer (only in #include/#embed).
  - UTF-8/UTF-16 vectors pin the exact byte/unit sequences and the rejection of overlong forms,
    surrogates, values > U+10FFFF and truncated input.
-/
import C23.Test.Unit
import C23.Lex.PPTok
import C23.Lex.Utf8

namespace Tests.Unit.Lex
open C23 C23.Test
open Lex.Utf8

/-- Spellings of the pp-tokens of `src`. -/
def spellings (src : String) : List String :=
  match Lex.ppTokenize "t.c" src with
  | .ok ts => ts.toList.map (·.text)
  | .error d => ["ERROR: " ++ d.msg]

/-- `true` iff `src` fails to tokenize (any diagnostic). -/
def isError (src : String) : Bool :=
  match Lex.ppTokenize "t.c" src with
  | .error _ => true
  | .ok _ => false

/-- Kind names of the pp-tokens of `src` (or `["error"]`). -/
def kinds (src : String) : List String :=
  match Lex.ppTokenize "t.c" src with
  | .ok ts => ts.toList.map (fun t =>
      match t.kind with
      | .ident => "ident"
      | .number => "number"
      | .charConst => "char"
      | .strLit => "str"
      | .punct => "punct"
      | .headerName => "header"
      | .other => "other")
  | .error _ => ["error"]

/-- `spaceBefore` flag of every pp-token of `src`. -/
def spaceFlags (src : String) : List Bool :=
  match Lex.ppTokenize "t.c" src with
  | .ok ts => ts.toList.map (·.spaceBefore)
  | .error _ => []

/-- `bol` flag of every pp-token of `src`. -/
def bolFlags (src : String) : List Bool :=
  match Lex.ppTokenize "t.c" src with
  | .ok ts => ts.toList.map (·.bol)
  | .error _ => []

def cases : List Case := [
  -- ## identifiers and keywords
  eq "lex: ident simple" (fun _ => spellings "abc") ["abc"],
  eq "lex: ident with digits" (fun _ => spellings "abc123") ["abc123"],
  eq "lex: ident leading underscore" (fun _ => spellings "_foo1") ["_foo1"],
  eq "lex: ident double underscore" (fun _ => spellings "__x__") ["__x__"],
  eq "lex: two idents" (fun _ => spellings "a b") ["a", "b"],
  eq "lex: keyword is an ident here" (fun _ => spellings "int") ["int"],

  -- ## punctuation, maximal munch
  eq "lex: seed simple tokens" (fun _ => spellings "int x=1;") ["int", "x", "=", "1", ";"],
  eq "lex: seed maximal munch" (fun _ => spellings "a+++b") ["a", "++", "+", "b"],
  eq "lex: minus minus minus" (fun _ => spellings "a---b") ["a", "--", "-", "b"],
  eq "lex: six pluses" (fun _ => spellings "x+++++y") ["x", "++", "++", "+", "y"],
  eq "lex: shift assign" (fun _ => spellings "a<<=2") ["a", "<<=", "2"],
  eq "lex: shift right assign" (fun _ => spellings "a>>=1") ["a", ">>=", "1"],
  eq "lex: shift shift le" (fun _ => spellings "a<<<=b") ["a", "<<", "<=", "b"],
  eq "lex: shift shift shift assign" (fun _ => spellings "a>>>=b") ["a", ">>", ">=", "b"],
  eq "lex: ellipsis" (fun _ => spellings "f(...)") ["f", "(", "...", ")"],
  eq "lex: four dots" (fun _ => spellings "....") ["...", "."],
  eq "lex: two dots" (fun _ => spellings "..") [".", "."],
  eq "lex: scope C23" (fun _ => spellings "a::b") ["a", "::", "b"],
  eq "lex: arrow" (fun _ => spellings "p->m") ["p", "->", "m"],
  eq "lex: not equal" (fun _ => spellings "a!=b") ["a", "!=", "b"],
  eq "lex: and and" (fun _ => spellings "a&&b") ["a", "&&", "b"],
  eq "lex: ternary" (fun _ => spellings "a?b:c") ["a", "?", "b", ":", "c"],
  eq "lex: hash hash" (fun _ => spellings "a##b") ["a", "##", "b"],
  eq "lex: caret assign" (fun _ => spellings "a^=1") ["a", "^=", "1"],
  eq "lex: lone backslash is other" (fun _ => spellings "a\\") ["a", "\\"],
  eq "lex: at sign is other" (fun _ => spellings "@") ["@"],

  -- ## digraphs (spellings keep the digraph text)
  eq "lex: digraph brackets" (fun _ => spellings "<:x:>") ["<:", "x", ":>"],
  eq "lex: digraph braces" (fun _ => spellings "<%x%>") ["<%", "x", "%>"],
  eq "lex: digraph hash" (fun _ => spellings "%:define") ["%:", "define"],
  eq "lex: digraph hash hash" (fun _ => spellings "a%:%:b") ["a", "%:%:", "b"],

  -- ## no trigraphs in C23
  eq "lex: no trigraphs C23" (fun _ => spellings "??=") ["?", "?", "="],

  -- ## pp numbers
  eq "lex: ppnum exp plus" (fun _ => spellings "1e+5") ["1e+5"],
  eq "lex: ppnum exp minus" (fun _ => spellings "1e-5") ["1e-5"],
  eq "lex: ppnum hex exp" (fun _ => spellings "0x1p-3") ["0x1p-3"],
  eq "lex: ppnum hex exp upper" (fun _ => spellings "0x1P+2") ["0x1P+2"],
  eq "lex: ppnum hex e plus" (fun _ => spellings "0x1e+2") ["0x1e+2"],
  eq "lex: ppnum e needs sign" (fun _ => spellings "1e + 5") ["1e", "+", "5"],
  eq "lex: ppnum digit separators" (fun _ => spellings "1'000") ["1'000"],
  eq "lex: ppnum hex digit separators" (fun _ => spellings "0x1'F") ["0x1'F"],
  eq "lex: ppnum many separators" (fun _ => spellings "1'000'000") ["1'000'000"],
  eq "lex: ppnum leading dot" (fun _ => spellings ".5") [".5"],
  eq "lex: ppnum trailing dot" (fun _ => spellings "5.") ["5."],
  eq "lex: ppnum hex float" (fun _ => spellings "0x1.8p+2") ["0x1.8p+2"],
  eq "lex: ppnum suffix" (fun _ => spellings "123ull") ["123ull"],
  eq "lex: ppnum float suffix" (fun _ => spellings "1.0f") ["1.0f"],
  eq "lex: ppnum absorbs idents" (fun _ => spellings "123abc") ["123abc"],
  eq "lex: ppnum plus separate" (fun _ => spellings "1+2") ["1", "+", "2"],
  eq "lex: ppnum binary literal" (fun _ => spellings "0b1010") ["0b1010"],
  eq "lex: ppnum two dots" (fun _ => spellings "1.2.3") ["1.2.3"],
  eq "lex: ident dot digit" (fun _ => spellings "x.5") ["x", ".5"],
  eq "lex: ppnum kind" (fun _ => kinds "1e+5") ["number"],

  -- ## string and character literals
  eq "lex: str simple" (fun _ => spellings "\"hi\"") ["\"hi\""],
  eq "lex: str empty" (fun _ => spellings "\"\"") ["\"\""],
  eq "lex: str escaped quote" (fun _ => spellings "\"a\\\"b\"") ["\"a\\\"b\""],
  eq "lex: str escaped backslash" (fun _ => spellings "\"a\\\\b\"") ["\"a\\\\b\""],
  eq "lex: str keeps comment chars" (fun _ => spellings "\"/*\"") ["\"/*\""],
  eq "lex: char simple" (fun _ => spellings "'a'") ["'a'"],
  eq "lex: char escape" (fun _ => spellings "'\\n'") ["'\\n'"],
  eq "lex: char quote escape" (fun _ => spellings "'\\''") ["'\\''"],
  eq "lex: str prefix L" (fun _ => spellings "L\"hi\"") ["L\"hi\""],
  eq "lex: str prefix u8" (fun _ => spellings "u8\"hi\"") ["u8\"hi\""],
  eq "lex: str prefix u" (fun _ => spellings "u\"hi\"") ["u\"hi\""],
  eq "lex: str prefix U" (fun _ => spellings "U\"hi\"") ["U\"hi\""],
  eq "lex: char prefix u" (fun _ => spellings "u'a'") ["u'a'"],
  eq "lex: char prefix U" (fun _ => spellings "U'a'") ["U'a'"],
  eq "lex: char prefix L" (fun _ => spellings "L'a'") ["L'a'"],
  eq "lex: char prefix u8" (fun _ => spellings "u8'c'") ["u8'c'"],
  eq "lex: adjacent literals stay separate" (fun _ => spellings "\"a\" \"b\"") ["\"a\"", "\"b\""],

  -- ## comments
  eq "lex: block comment between tokens" (fun _ => spellings "a/*x*/b") ["a", "b"],
  eq "lex: line comment" (fun _ => spellings "a // x\nb") ["a", "b"],
  eq "lex: comment only" (fun _ => spellings "/* nothing */") ([] : List String),
  eq "lex: line comment at eof" (fun _ => spellings "// x") ([] : List String),
  eq "lex: multiline block comment" (fun _ => spellings "a/*\n*/b") ["a", "b"],
  eq "lex: line comment hides block open" (fun _ => spellings "// /*\n1") ["1"],
  eq "lex: block comment hides line marker" (fun _ => spellings "/* // */1") ["1"],
  eq "lex: divide deref is no comment" (fun _ => spellings "a / *b") ["a", "/", "*", "b"],
  eq "lex: unterminated block comment" (fun _ => isError "/* x") true,
  eq "lex: unterminated block comment stars" (fun _ => isError "/**") true,

  -- ## whitespace
  eq "lex: crlf" (fun _ => spellings "a\r\nb") ["a", "b"],
  eq "lex: tab" (fun _ => spellings "a\tb") ["a", "b"],
  eq "lex: form feed" (fun _ => spellings "a\u000cz") ["a", "z"],
  eq "lex: vertical tab" (fun _ => spellings "a\u000bz") ["a", "z"],
  eq "lex: whitespace only" (fun _ => spellings " \t\r\n") ([] : List String),
  eq "lex: empty input" (fun _ => spellings "") ([] : List String),

  -- ## line splicing (phase 2)
  eq "lex: splice in ident" (fun _ => spellings "ab\\\ncd") ["abcd"],
  eq "lex: splice in ppnum" (fun _ => spellings "1\\\n2") ["12"],
  eq "lex: splice before comment marker" (fun _ => spellings "/\\\n/ x\n1") ["1"],
  eq "lex: splice in string" (fun _ => spellings "\"a\\\nb\"") ["\"ab\""],
  eq "lex: splice at eof" (fun _ => spellings "a\\\n") ["a"],

  -- ## unterminated literals
  eq "lex: unterminated string" (fun _ => isError "\"abc") true,
  eq "lex: unterminated char" (fun _ => isError "'a") true,
  eq "lex: string with raw newline" (fun _ => isError "\"abc\n\"") true,
  eq "lex: char with raw newline" (fun _ => isError "'a\n'") true,
  eq "lex: string spliced then eof" (fun _ => isError "\"abc\\\n") true,

  -- ## UTF-8 encoding
  eq "utf8: encode ascii" (fun _ => encode 'A') [0x41],
  eq "utf8: encode nul" (fun _ => encode (Char.ofNat 0)) [0x00],
  eq "utf8: encode 2byte" (fun _ => encode 'é') [0xC3, 0xA9],
  eq "utf8: encode copyright" (fun _ => encode '©') [0xC2, 0xA9],
  eq "utf8: encode 2byte max" (fun _ => encode (Char.ofNat 0x7FF)) [0xDF, 0xBF],
  eq "utf8: encode 2byte min" (fun _ => encode (Char.ofNat 0x80)) [0xC2, 0x80],
  eq "utf8: encode 3byte min" (fun _ => encode (Char.ofNat 0x800)) [0xE0, 0xA0, 0x80],
  eq "utf8: encode euro" (fun _ => encode '€') [0xE2, 0x82, 0xAC],
  eq "utf8: encode cjk" (fun _ => encode '中') [0xE4, 0xB8, 0xAD],
  eq "utf8: encode surrogate range top" (fun _ => encode (Char.ofNat 0xD7FF)) [0xED, 0x9F, 0xBF],
  eq "utf8: encode 4byte emoji" (fun _ => encode '😀') [0xF0, 0x9F, 0x98, 0x80],
  eq "utf8: encode max scalar" (fun _ => encode (Char.ofNat 0x10FFFF)) [0xF4, 0x8F, 0xBF, 0xBF],

  -- ## UTF-8 decoding
  eq "utf8: decode ascii with rest" (fun _ => decode [0x41, 0x42]) (some ('A', [0x42])),
  eq "utf8: decode two bytes" (fun _ => decode [0xC3, 0xA9]) (some ('é', [])),
  eq "utf8: decode three bytes with rest" (fun _ => decode [0xE2, 0x82, 0xAC, 0x21]) (some ('€', [0x21])),
  eq "utf8: decode four bytes" (fun _ => decode [0xF0, 0x9F, 0x98, 0x80]) (some ('😀', [])),
  eq "utf8: decode max scalar" (fun _ => decode [0xF4, 0x8F, 0xBF, 0xBF]) (some (Char.ofNat 0x10FFFF, [])),
  eq "utf8: decode empty" (fun _ => decode []) none,
  eq "utf8: reject overlong nul" (fun _ => decode [0xC0, 0x80]) none,
  eq "utf8: reject overlong 2byte" (fun _ => decode [0xC1, 0xBF]) none,
  eq "utf8: reject overlong 3byte" (fun _ => decode [0xE0, 0x80, 0x80]) none,
  eq "utf8: reject overlong 4byte" (fun _ => decode [0xF0, 0x8F, 0xBF, 0xBF]) none,
  eq "utf8: reject surrogate d800" (fun _ => decode [0xED, 0xA0, 0x80]) none,
  eq "utf8: reject surrogate dfff" (fun _ => decode [0xED, 0xBF, 0xBF]) none,
  eq "utf8: reject beyond max" (fun _ => decode [0xF4, 0x90, 0x80, 0x80]) none,
  eq "utf8: reject lead F5" (fun _ => decode [0xF5, 0x80, 0x80, 0x80]) none,
  eq "utf8: reject lead FF" (fun _ => decode [0xFF]) none,
  eq "utf8: reject stray continuation" (fun _ => decode [0x80]) none,
  eq "utf8: reject truncated 2byte" (fun _ => decode [0xC3]) none,
  eq "utf8: reject truncated 3byte" (fun _ => decode [0xE2, 0x82]) none,
  eq "utf8: reject truncated 4byte" (fun _ => decode [0xF0, 0x9F, 0x98]) none,
  eq "utf8: reject bad continuation" (fun _ => decode [0xC3, 0x41]) none,
  eq "utf8: reject bad continuation 3byte" (fun _ => decode [0xE2, 0x82, 0x41]) none,
  eq "utf8: roundtrip ascii" (fun _ => decode (encode 'A')) (some ('A', [])),
  eq "utf8: roundtrip emoji" (fun _ => decode (encode '😀')) (some ('😀', [])),
  eq "utf8: roundtrip max" (fun _ => decode (encode (Char.ofNat 0x10FFFF))) (some (Char.ofNat 0x10FFFF, [])),

  -- ## UTF-16
  eq "utf8: encode16 ascii" (fun _ => encode16 'A') [0x41],
  eq "utf8: encode16 euro" (fun _ => encode16 '€') [0x20AC],
  eq "utf8: encode16 cjk" (fun _ => encode16 '中') [0x4E2D],
  eq "utf8: encode16 surrogate pair" (fun _ => encode16 '😀') [0xD83D, 0xDE00],
  eq "utf8: encode16 pair min" (fun _ => encode16 (Char.ofNat 0x10000)) [0xD800, 0xDC00],
  eq "utf8: encode16 pair max" (fun _ => encode16 (Char.ofNat 0x10FFFF)) [0xDBFF, 0xDFFF],
  eq "utf8: decode16 ascii" (fun _ => decode16 [0x41]) (some ('A', [])),
  eq "utf8: decode16 euro" (fun _ => decode16 [0x20AC]) (some ('€', [])),
  eq "utf8: decode16 surrogate pair" (fun _ => decode16 [0xD83D, 0xDE00]) (some ('😀', [])),
  eq "utf8: decode16 pair with rest" (fun _ => decode16 [0xD83D, 0xDE00, 0x41]) (some ('😀', [0x41])),
  eq "utf8: decode16 lone high surrogate" (fun _ => decode16 [0xD83D]) none,
  eq "utf8: decode16 lone low surrogate" (fun _ => decode16 [0xDE00]) none,
  eq "utf8: decode16 two high surrogates" (fun _ => decode16 [0xD800, 0xD800]) none,
  eq "utf8: decode16 high then bmp" (fun _ => decode16 [0xD800, 0x41]) none,
  eq "utf8: decode16 empty" (fun _ => decode16 []) none,
  eq "utf8: decode16 fffd" (fun _ => decode16 [0xFFFD]) (some (Char.ofNat 0xFFFD, [])),
  eq "utf8: decode16 d7ff" (fun _ => decode16 [0xD7FF]) (some (Char.ofNat 0xD7FF, [])),
  eq "utf8: decode16 rejects non-unit" (fun _ => decode16 [0x10000]) none,
  eq "utf8: roundtrip16" (fun _ => decode16 (encode16 '😀')) (some ('😀', [])),
]

def group : Group := { name := "lex", cases := cases }

end Tests.Unit.Lex
