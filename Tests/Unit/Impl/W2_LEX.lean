/-
  Tests.Unit.Impl.W2_LEX — implementer-owned unit tests of task W2-LEX (group "impl-w2-lex").
  Focused tests for the W2-LEX implementation: pp-token decomposition (prefixes, digit
  separators, UCNs, diagnostics) and the UTF-8/UTF-16 codecs.
-/
import C23
import C23.Test.Unit

namespace Tests.Unit.Impl.W2_LEX
open C23 C23.Test C23.Lex.Utf8

def spellings (src : String) : List String :=
  match C23.Lex.ppTokenize "t.c" src with
  | .ok ts => ts.toList.map (·.text)
  | .error d => ["ERROR: " ++ d.msg]

def isError (src : String) : Bool :=
  match C23.Lex.ppTokenize "t.c" src with
  | .ok _ => false
  | .error _ => true

def kinds (src : String) : List String :=
  match C23.Lex.ppTokenize "t.c" src with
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

/-- Dialect-aware tokenization (PH2-STD-LEX): digit separators are pp-number parts only in C23. -/
def c11o : LangOpts := { std := .c11, gnu := true }
def c17o : LangOpts := { std := .c17, gnu := true }
def c23o : LangOpts := { std := .c23, gnu := true }

def spellingsWith (o : LangOpts) (src : String) : List String :=
  match C23.Lex.ppTokenizeWith o "t.c" src with
  | .ok ts => ts.toList.map (·.text)
  | .error _ => ["ERROR"]

def isErrorWith (o : LangOpts) (src : String) : Bool :=
  match C23.Lex.ppTokenizeWith o "t.c" src with
  | .ok _ => false
  | .error _ => true

def group : Group := { name := "impl-w2-lex", cases := cases }
where
  cases : List Case := [
    -- digit separators (C23)
    eq "impl-w2-lex: digit separator" (fun _ => spellings "1'000") ["1'000"],
    eq "impl-w2-lex: digit separator hex" (fun _ => spellings "0x1'F") ["0x1'F"],
    eq "impl-w2-lex: digit separator many" (fun _ => spellings "1'000'000") ["1'000'000"],
    -- encoding prefixes
    eq "impl-w2-lex: prefix L str" (fun _ => spellings "L\"hi\"") ["L\"hi\""],
    eq "impl-w2-lex: prefix u8 str" (fun _ => spellings "u8\"hi\"") ["u8\"hi\""],
    eq "impl-w2-lex: prefix u char" (fun _ => spellings "u'a'") ["u'a'"],
    eq "impl-w2-lex: prefix U char" (fun _ => spellings "U'a'") ["U'a'"],
    eq "impl-w2-lex: prefix kinds" (fun _ => kinds "u8\"a\" L'b'") ["str", "char"],
    -- prefix is not taken when no quote follows
    eq "impl-w2-lex: no prefix" (fun _ => spellings "u8x") ["u8x"],
    -- unterminated literals
    eq "impl-w2-lex: unterminated str" (fun _ => isError "\"abc") true,
    eq "impl-w2-lex: unterminated char" (fun _ => isError "'a") true,
    eq "impl-w2-lex: unterminated prefix str" (fun _ => isError "u8\"abc") true,
    -- UCNs in identifiers
    -- UCNs are converted to UTF-8 (PH2-FIX-CG-MISC): `a\u00e9b` and `aéb` are the same identifier
    eq "impl-w2-lex: ucn ident" (fun _ => spellings "a\\u00e9b") ["aéb"],
    eq "impl-w2-lex: ucn ident start" (fun _ => spellings "\\U0001F600x") ["😀x"],
    -- UTF-8 identifiers
    eq "impl-w2-lex: utf8 ident" (fun _ => spellings "héllo") ["héllo"],
    -- dialect-aware tokenization (PH2-STD-LEX): digit separators are C23-only
    eq "impl-w2-lex: c11 digit sep splits" (fun _ => spellingsWith c11o "1'2'3") ["1", "'2'", "3"],
    eq "impl-w2-lex: c11 digit sep unterminated" (fun _ => isErrorWith c11o "1'000") true,
    eq "impl-w2-lex: c11 digit sep hex splits" (fun _ => spellingsWith c11o "0x1'F'2") ["0x1", "'F'", "2"],
    eq "impl-w2-lex: c11 digit sep splits twice" (fun _ => spellingsWith c11o "1'000'000") ["1", "'000'", "000"],
    eq "impl-w2-lex: c11 binary is one pp-number" (fun _ => spellingsWith c11o "0b1010") ["0b1010"],
    eq "impl-w2-lex: c11 u8 char const splits" (fun _ => spellingsWith c11o "u8'x'") ["u8", "'x'"],
    eq "impl-w2-lex: c23 u8 char const one token" (fun _ => spellingsWith c23o "u8'x'") ["u8'x'"],
    -- u8"…" string literals exist since C11: one token in every dialect
    eq "impl-w2-lex: c11 u8 str one token" (fun _ => spellingsWith c11o "u8\"hi\"") ["u8\"hi\""],
    eq "impl-w2-lex: c17 u8 str one token" (fun _ => spellingsWith c17o "u8\"hi\"") ["u8\"hi\""],
    eq "impl-w2-lex: c11 u U L char consts one token" (fun _ => spellingsWith c11o "u'a' U'b' L'c'") ["u'a'", "U'b'", "L'c'"],
    -- codecs
    eq "impl-w2-lex: utf8 encode" (fun _ => Lex.Utf8.encode '€') [0xE2, 0x82, 0xAC],
    eq "impl-w2-lex: utf8 decode rejects overlong" (fun _ => decode [0xC0, 0x80]) none,
    eq "impl-w2-lex: utf16 pair" (fun _ => decode16 (encode16 '😀')) (some ('😀', [])),
  ]

end Tests.Unit.Impl.W2_LEX
