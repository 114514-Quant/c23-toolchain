/-
  C23.Lex.PPTok — translation phases 1–3: line splicing, comments, decomposition into
  preprocessing tokens (§5.1.1.2, §6.4).

  OWNER: task W2-LEX (see tasks_manifest.json); dialect-aware tokenization by PH2-STD-LEX.
  Handles identifiers, pp-numbers, punctuators (maximal munch, digraphs), encoding prefixes
  (u8 u U L for strings and character constants), UCNs \u/\U in identifiers, UTF-8 identifiers,
  comments, backslash-newline splicing, and diagnostics for unterminated literals/comments and
  invalid identifier UCNs. Digit separators inside pp-numbers are C23-only: `ppTokenizeWith`
  passes the dialect on (`1'000` is one pp-number in C23, `1` + `'000'` before C23).
-/
import C23.Core.Token
import C23.Core.LangOpts

namespace C23.Lex

/-- Lexer cursor over the source characters. -/
structure Cursor where
  chars : Array Char
  pos : Nat := 0
  line : Nat := 1
  col : Nat := 1
  deriving Inhabited

namespace Cursor

def peekAt (c : Cursor) (k : Nat) : Char := c.chars.getD (c.pos + k) '\x00'
def atEnd (c : Cursor) : Bool := c.pos ≥ c.chars.size

/-- Number of characters of a backslash-newline splice at the current position (0 if none). -/
def spliceLen (c : Cursor) : Nat :=
  if c.peekAt 0 == '\\' then
    if c.peekAt 1 == '\n' then 2
    else if c.peekAt 1 == '\r' && c.peekAt 2 == '\n' then 3
    else 0
  else 0

/-- Skip any line splices at the current position. -/
partial def skipSplices (c : Cursor) : Cursor :=
  let n := c.spliceLen
  if n == 0 then c else skipSplices { c with pos := c.pos + n, line := c.line + 1, col := 1 }

/-- Current logical character (after splicing). -/
def cur (c : Cursor) : Char := (c.skipSplices).peekAt 0

/-- Advance one logical character. -/
def next (c : Cursor) : Cursor :=
  let c := c.skipSplices
  if c.atEnd then c
  else if c.peekAt 0 == '\n' then { c with pos := c.pos + 1, line := c.line + 1, col := 1 }
  else { c with pos := c.pos + 1, col := c.col + 1 }

/-- Look ahead `k` logical characters. -/
partial def lookahead (c : Cursor) (k : Nat) : Char :=
  if k == 0 then c.cur else lookahead c.next (k - 1)

end Cursor

def isIdentStart (ch : Char) : Bool := ch.isAlpha || ch == '_' || ch == '$' || ch.val ≥ 0x80
def isIdentCont (ch : Char) : Bool := ch.isAlphanum || ch == '_' || ch == '$' || ch.val ≥ 0x80

/-- Hexadecimal digit (for UCNs). -/
def isHexDigit (ch : Char) : Bool :=
  ch.isDigit || ('a' ≤ ch && ch ≤ 'f') || ('A' ≤ ch && ch ≤ 'F')

/-- Read exactly `n` hexadecimal digits (stops early on a malformed UCN), keeping their text. -/
partial def readHex (c : Cursor) (n : Nat) (acc : String) : Cursor × String :=
  if n == 0 then (c, acc)
  else if isHexDigit c.cur then readHex c.next (n - 1) (acc.push c.cur)
  else (c, acc)

/-- Hexadecimal digit value (0–15). -/
def hexDigitVal (ch : Char) : Option Nat :=
  if ch.isDigit then some (ch.toNat - 48)
  else if 'a' ≤ ch && ch ≤ 'f' then some (ch.toNat - 87)
  else if 'A' ≤ ch && ch ≤ 'F' then some (ch.toNat - 55)
  else none

/-- Consume exactly `n` hexadecimal digits from the front of `cs`, returning their value and
    the remaining characters; `none` if there are fewer than `n` hex digits. -/
private def takeHexDigits (cs : List Char) (n : Nat) (acc : Nat) : Option (Nat × List Char) :=
  if n == 0 then some (acc, cs)
  else match cs with
    | c :: r => match hexDigitVal c with
      | some d => takeHexDigits r (n - 1) (acc * 16 + d)
      | none => none
    | [] => none

/-- C23 6.4.3p2: a universal character name in an identifier shall not designate a character
    below U+00A0 (other than U+0024 `$`, U+0040 `@`, U+0060 `` ` ``), nor a surrogate
    (U+D800–U+DFFF). -/
def badIdentUcn (v : Nat) : Bool :=
  (v < 0xA0 && v != 0x24 && v != 0x40 && v != 0x60) || (0xD800 ≤ v && v ≤ 0xDFFF)

/-- Append the spelling of one `\uXXXX` / `\UXXXXXXXX` UCN to `acc`: a complete, valid UCN
    becomes its UTF-8 character (so `café` and the equivalent direct UTF-8 spelling name
    the same identifier, and the symbol name is assembler-friendly); an invalid or incomplete
    one is kept verbatim so the diagnostics below still fire on it. -/
private def appendUcn (acc : String) (raw : String) (hex : String) (n : Nat) : String :=
  match takeHexDigits hex.toList n 0 with
  | some (v, _) =>
    if !badIdentUcn v && v ≤ 0x10FFFF then acc.push (Char.ofNat v) else acc ++ raw
  | none => acc ++ raw

/-- Read a run of identifier characters; valid `\uXXXX` / `\UXXXXXXXX` UCNs are converted to
    their UTF-8 spelling, invalid or incomplete ones are kept verbatim. -/
partial def readIdent (c : Cursor) (acc : String) : Cursor × String :=
  if isIdentCont c.cur then readIdent c.next (acc.push c.cur)
  else if c.cur == '\\' && c.lookahead 1 == 'u' then
    let (c1, hex) := readHex c.next.next 4 ""
    readIdent c1 (appendUcn acc "\\u" hex 4)
  else if c.cur == '\\' && c.lookahead 1 == 'U' then
    let (c1, hex) := readHex c.next.next 8 ""
    readIdent c1 (appendUcn acc "\\U" hex 8)
  else (c, acc)

/-- Check the UCNs of an identifier spelling; returns an error message for the first
    offending (or incomplete) universal character name. -/
def identUcnError (s : String) : Option String :=
  go s.toList
where
  go : List Char → Option String
    | [] => none
    | '\\' :: 'u' :: r =>
      match takeHexDigits r 4 0 with
      | none => some "incomplete universal character name in identifier"
      | some (v, _) =>
        if badIdentUcn v then
          some s!"universal character name \\u{v} is not valid in an identifier"
        else go r
    | '\\' :: 'U' :: r =>
      match takeHexDigits r 8 0 with
      | none => some "incomplete universal character name in identifier"
      | some (v, _) =>
        if badIdentUcn v then
          some s!"universal character name \\U{v} is not valid in an identifier"
        else go r
    | _ :: r => go r

/-- C23 6.4.1: a digit separator `'` inside a pp-number must be followed by a digit or an
    identifier-nondigit (`$` and non-ASCII follow this lexer's identifier rules). -/
def isNumSepFollower (ch : Char) : Bool := ch.isAlphanum || ch == '_' || ch == '$' || ch.val ≥ 0x80

/-- C23 pp-number: digit or `.digit`, then digits, identifier chars, `.`, `e+ e- E+ E- p+ p- P+ P-`,
    and C23 digit separators `'` (each followed by a digit or identifier character).
    `c23` = C23 dialect: before C23 `'` is not part of a pp-number (§6.4.1 C11 grammar),
    so `1'000` lexes as the pp-number `1` followed by the character constant `'000'`. -/
partial def readNumber (c : Cursor) (c23 : Bool) (acc : String) : Cursor × String :=
  let ch := c.cur
  if (ch == 'e' || ch == 'E' || ch == 'p' || ch == 'P') && (c.lookahead 1 == '+' || c.lookahead 1 == '-') then
    let c1 := c.next
    readNumber c1.next c23 ((acc.push ch).push c1.cur)
  else if c23 && ch == '\'' && isNumSepFollower (c.lookahead 1) then readNumber c.next c23 (acc.push ch)
  else if isIdentCont ch || ch == '.' then readNumber c.next c23 (acc.push ch)
  else (c, acc)

/-- Read a quoted literal body up to the closing `q`, keeping escapes verbatim. -/
partial def readQuoted (c : Cursor) (q : Char) (acc : String) : CResult (Cursor × String) :=
  let ch := c.cur
  if c.skipSplices.atEnd || ch == '\n' then failAt {line := c.line, col := c.col} "unterminated literal"
  else if ch == '\\' then
    let c1 := c.next
    readQuoted c1.next q ((acc.push '\\').push c1.cur)
  else if ch == q then .ok (c.next, acc.push q)
  else readQuoted c.next q (acc.push ch)

/-- Try to match a punctuator by maximal munch (table is ordered longest first). -/
def matchPunct (c : Cursor) : Option (String × Nat) :=
  let cands := Punct.table.filter (fun (s, _) =>
    (List.range s.length).all (fun i => c.lookahead i == s.get ⟨i⟩))
  -- `Punct.table` lists longer spellings first
  cands.head?.map (fun (s, _) => (s, s.length))

partial def skipBlockComment (c : Cursor) : CResult Cursor :=
  if c.skipSplices.atEnd then failAt {line := c.line, col := c.col} "unterminated comment"
  else if c.cur == '*' && c.lookahead 1 == '/' then .ok c.next.next
  else skipBlockComment c.next

partial def skipLineComment (c : Cursor) : Cursor :=
  if c.skipSplices.atEnd || c.cur == '\n' then c else skipLineComment c.next

/-- Read pp-tokens. `c23` = C23 mode: digit separators are pp-number parts and `u8'…'` is a
    character constant (both are C23 features; before C23 `1'000` is the pp-number `1` followed
    by the character constant `'000'`, and `u8'…'` is the identifier `u8` followed by a
    character constant). -/
partial def lexLoop (file : String) (c : Cursor) (c23 space bol : Bool) (out : Array PPToken) : CResult (Array PPToken) := do
  let c := c.skipSplices
  if c.atEnd then return out
  let ch := c.cur
  let loc : SrcLoc := { file := file, line := c.line, col := c.col }
  if ch == '\n' then lexLoop file c.next c23 false true out
  else if ch == ' ' || ch == '\t' || ch == '\r' || ch == '\x0c' || ch == '\x0b' then
    lexLoop file c.next c23 true bol out
  else if ch == '/' && c.lookahead 1 == '/' then lexLoop file (skipLineComment c) c23 true bol out
  else if ch == '/' && c.lookahead 1 == '*' then
    let c' ← skipBlockComment c.next.next
    lexLoop file c' c23 true bol out
  else
    let mk (k : PPKind) (t : String) : PPToken := { kind := k, text := t, loc := loc, spaceBefore := space, bol := bol }
    if isIdentStart ch || (ch == '\\' && (c.lookahead 1 == 'u' || c.lookahead 1 == 'U')) then
      let (c', s) := readIdent c ""
      match identUcnError s with
      | some msg => failAt loc msg
      | none =>
        -- encoding prefixes: u8"…" u"…" U"…" L"…" (§6.4.5) and u8'…' u'…' U'…' L'…' (§6.4.4).
        -- String prefixes exist since C11 (u8"…" included); `u8'…'` is a C23 feature: before
        -- C23 `u8` is an ordinary identifier followed by a character constant.
        if (c'.cur == '"' || c'.cur == '\'') &&
            (s == "u8" || s == "u" || s == "U" || s == "L") &&
            (c'.cur == '"' || s != "u8" || c23) then
          if c'.cur == '"' then
            let (c'', body) ← readQuoted c'.next '"' "\""
            lexLoop file c'' c23 false false (out.push (mk .strLit (s ++ body)))
          else
            let (c'', body) ← readQuoted c'.next '\'' "'"
            lexLoop file c'' c23 false false (out.push (mk .charConst (s ++ body)))
        else
          lexLoop file c' c23 false false (out.push (mk .ident s))
    else if ch.isDigit || (ch == '.' && (c.lookahead 1).isDigit) then
      let (c', s) := readNumber c c23 ""
      lexLoop file c' c23 false false (out.push (mk .number s))
    else if ch == '"' then
      let (c', s) ← readQuoted c.next '"' "\""
      lexLoop file c' c23 false false (out.push (mk .strLit s))
    else if ch == '\'' then
      let (c', s) ← readQuoted c.next '\'' "'"
      lexLoop file c' c23 false false (out.push (mk .charConst s))
    else
      match matchPunct c with
      | some (s, n) =>
        let c' := (List.range n).foldl (fun cc _ => cc.next) c
        lexLoop file c' c23 false false (out.push (mk .punct s))
      | none => lexLoop file c.next c23 false false (out.push (mk .other (String.singleton ch)))

/-- The replacement character of the third character of a trigraph sequence whose first two
    characters are `??` (§5.2.1.1): the nine ISO trigraphs. -/
def trigraphChar (c : Char) : Option Char :=
  if c == '=' then some '#'
  else if c == '/' then some '\\'
  else if c == '\'' then some '^'
  else if c == '(' then some '['
  else if c == ')' then some ']'
  else if c == '<' then some '{'
  else if c == '>' then some '}'
  else if c == '!' then some '|'
  else if c == '-' then some '~'
  else none

/-- Translation phase 1 in the modes that process trigraphs (`-trigraphs`, or an ISO dialect
    that still has them): the nine `??x` sequences are replaced everywhere in the source —
    before comments and literals are recognized, so they act inside string literals, character
    constants and comments too. `??/` at the end of a line becomes `\` + newline, which the
    lexer's splice logic then removes. -/
def translateTrigraphs (src : String) : String := Id.run do
  let cs := src.toList
  let n := cs.length
  let mut acc : List Char := []
  let mut i := 0
  while i < n do
    let c := cs.getD i '\x00'
    if c == '?' && i + 2 < n && cs.getD (i + 1) '\x00' == '?' then
      match trigraphChar (cs.getD (i + 2) '\x00') with
      | some r => acc := r :: acc; i := i + 3
      | none => acc := c :: acc; i := i + 1
    else
      acc := c :: acc; i := i + 1
  return String.mk acc.reverse

def ppTokenize (file : String) (src : String) : CResult (Array PPToken) :=
  lexLoop file { chars := src.toList.toArray } true false true #[]

/-- Phase 2: dialect-aware tokenization. Digit separators `1'000` are pp-numbers only in C23;
    before C23 `'` starts a character constant, so `1'000` lexes as the pp-number `1` followed
    by the character constant `'000'` (which the later phases reject). Likewise `u8'…'` is a
    character constant only in C23; before C23 it is the identifier `u8` followed by a
    character constant. -/
def ppTokenizeWith (opts : LangOpts) (file : String) (src : String) : CResult (Array PPToken) :=
  lexLoop file { chars := src.toList.toArray } opts.isC23 false true #[]

/-- Phase 2 entry used by the preprocessor: like `ppTokenizeWith`, with trigraph translation
    (phase 1) controlled explicitly. -/
def ppTokenizeTrigraph (opts : LangOpts) (trigraphs : Bool) (file : String) (src : String) :
    CResult (Array PPToken) :=
  ppTokenizeWith opts file (if trigraphs then translateTrigraphs src else src)

end C23.Lex
