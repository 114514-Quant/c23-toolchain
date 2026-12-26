/-
  C23.PP.Directive — the preprocessor driver (§6.10): directives `#include #define #undef #if
  #ifdef #ifndef #elif #elifdef #elifndef #else #endif #line #error #warning #pragma #embed` and
  the null directive, `_Pragma`, `defined`, `__has_include`, `__has_embed`, `__has_c_attribute`,
  include search order, `#pragma once`, the include depth limit and the predefined macros.

  OWNER: task W2-PPDIR. The directive layer drives phase 4: it splits the pp-token stream into
  logical lines, executes directives (maintaining the conditional-inclusion stack, the macro table
  and the `#pragma once` set), expands text lines with `C23.PP.Macro.expandTokens` and evaluates
  `#if` controlling expressions with `C23.PP.IfExpr.evalIfExpr` after replacing `defined` and the
  `__has_*` queries. Dynamic builtin macros (`__FILE__ __LINE__ __DATE__ __TIME__`) are builtins
  of the macro expander itself: they are replaced *during* macro expansion (so `#`/`##` operands
  and `defined` see their spelling, and they are defined for `#ifdef`/`#if defined`), reading the
  presumed location (physical line + `#line` offset, presumed file name) that this layer records
  in each token's location before expansion.
-/
import C23.PP.Types
import C23.PP.Macro
import C23.PP.IfExpr
import C23.Lex.PPTok

namespace C23.PP

/-! ## Paths -/

/-- Join a search directory and a header name into a file path. -/
def joinDir (dir header : String) : String :=
  if header.startsWith "/" then header
  else if dir == "" || dir == "." then header
  else if dir.endsWith "/" then dir ++ header
  else dir ++ "/" ++ header

/-- Index of the last `/` in a list of characters (0-based). -/
partial def lastSlash (cs : List Char) (i : Nat) (best : Option Nat) : Option Nat :=
  if i ≥ cs.length then best
  else if cs.getD i '.' == '/' then lastSlash cs (i + 1) (some i)
  else lastSlash cs (i + 1) best

/-- Directory part of a source path (`"."` when the path has no `/`). -/
def dirOf (p : String) : String :=
  match lastSlash p.data 0 none with
  | some i => String.mk (p.data.take i)
  | none => "."

/-- Lift a pure compiler-stage result into the preprocessor monad. -/
def liftC {α : Type} (r : CResult α) : ExceptT Diag IO α :=
  match r with | .ok a => pure a | .error d => throw d

/-! ## Macro table setup (command line and predefined macros) -/

/-- Tokenize the definition string of a `-D`/predefined macro. -/
def macroOfString (name value : String) : CResult MacroDef := do
  let toks ← Lex.ppTokenize "<command line>" value
  return { name := name, body := toks.map (fun t => { t with bol := false }) }

def initialMacros (cfg : PPConfig) : CResult MacroTable := do
  let mut tbl : MacroTable := {}
  let predef := predefinedMacrosFor cfg.opts
  -- `-undef`: keep only the `__STDC`-prefixed standard macros (§6.10.10p2 allows the
  -- implementation to drop the rest; GCC keeps `__STDC__`, `__STDC_VERSION__`, `__STDC_HOSTED__`)
  let predef := if cfg.undefStd then predef.filter (fun (n, _) => n.startsWith "__STDC") else predef
  for (n, v) in predef ++ cfg.defines do
    tbl := tbl.insert n (← macroOfString n v)
  for b in ["__FILE__", "__LINE__", "__DATE__", "__TIME__"] do
    tbl := tbl.insert b { name := b, builtin := true }
  for u in cfg.undefs do
    tbl := tbl.erase u
  return tbl

/-! ## Token helpers -/

/-- Is this token the punctuator `s`? -/
def isPunctT (t : PPToken) (s : String) : Bool := t.kind == .punct && t.text == s

/-- Drop the `bol` flag (tokens stored in a macro body). -/
def clearBol (t : PPToken) : PPToken := { t with bol := false }

/-- Render tokens as a diagnostic message (approximating the source spelling). -/
def renderToks (toks : Array PPToken) : String := Id.run do
  let mut s := ""
  for t in toks do
    if t.spaceBefore && !s.isEmpty then s := s ++ " "
    s := s ++ t.text
  return s

/-- Strip the surrounding quotes of a string-literal spelling. -/
def unquote (s : String) : String := s.drop 1 |>.dropRight 1

/-- Value of one hexadecimal digit. -/
def hexVal (c : Char) : Option Nat :=
  if c.isDigit then some (c.toNat - '0'.toNat)
  else if c == 'a' || c == 'A' then some 10
  else if c == 'b' || c == 'B' then some 11
  else if c == 'c' || c == 'C' then some 12
  else if c == 'd' || c == 'D' then some 13
  else if c == 'e' || c == 'E' then some 14
  else if c == 'f' || c == 'F' then some 15
  else none

/-- Value of a digit sequence in `base` (all digits must be valid). Left fold: the first
    digit is the most significant. -/
def digitsVal (cs : List Char) (base : Nat) : Option Nat :=
  go cs 0
where
  go : List Char → Nat → Option Nat
    | [], v => some v
    | c :: rest, v =>
      match hexVal c with
      | some d => if d < base then go rest (v * base + d) else none
      | none => none

/-- Parse an integer constant spelling (decimal/octal/hex/binary; `u`/`l` suffixes ignored). -/
def parseUInt (s0 : String) : Option Nat :=
  let cs := s0.data.filter (fun c => !(c == 'u' || c == 'U' || c == 'l' || c == 'L'))
  if cs.isEmpty then none
  else if cs.length > 2 && cs.getD 0 'x' == '0' && (cs.getD 1 'x' == 'x' || cs.getD 1 'x' == 'X') then
    digitsVal (cs.drop 2) 16
  else if cs.length > 2 && cs.getD 0 'x' == '0' && (cs.getD 1 'x' == 'b' || cs.getD 1 'x' == 'B') then
    digitsVal (cs.drop 2) 2
  else if cs.length > 1 && cs.getD 0 'x' == '0' then digitsVal cs.tail 8
  else digitsVal cs 10

/-! ## Presumed source locations -/

/-- Rewrite the locations of a token list to the *presumed* source position: the physical line
    plus the `#line` offset `delta`, and the presumed file name `file` (set by `#line "name"`).
    The dynamic builtins `__LINE__`/`__FILE__` read these locations when they expand during
    macro replacement, so a builtin that surfaces anywhere in an expansion — directly, from a
    macro body, or from a macro argument — reports the presumed position of its expansion point. -/
def presume (toks : Array PPToken) (delta : Int) (file : String) : Array PPToken :=
  toks.map fun t =>
    let ln : Int := (t.loc.line : Int) + delta
    { t with loc := { t.loc with line := if ln < 0 then 0 else ln.toNat, file := file } }

/-- A `#` that reaches the output was not consumed as a directive; keep it visually separate
    from the following token so the `-E` output does not read as a directive again. -/
partial def sepHash (toks : Array PPToken) (i : Nat) : Array PPToken :=
  if i + 1 ≥ toks.size then toks
  else
    let t := toks[i]!
    if t.kind == .punct && t.text == "#" then
      sepHash (toks.modify (i + 1) (fun n => { n with spaceBefore := true })) (i + 1)
    else sepHash toks (i + 1)

/-! ## AF-PRAGMA: `#pragma STDC` (C23 §6.10.10, Annex F) -/

/-- The standard floating-point switch pragmas (§6.10.10p2-3): `FENV_ACCESS`, `FP_CONTRACT`
    and `CX_LIMITED_RANGE` take an `ON` / `OFF` / `DEFAULT` argument. -/
def stdcSwitchNames : List String := ["FENV_ACCESS", "FP_CONTRACT", "CX_LIMITED_RANGE"]

/-- The rounding-direction pragma names (§7.6.2): `FENV_ROUND` scopes the binary rounding
    mode, `FENV_DEC_ROUND` the decimal rounding mode. -/
def stdcRoundNames : List String := ["FENV_ROUND", "FENV_DEC_ROUND"]

/-- Valid arguments of a rounding-direction pragma (§7.6.2p4-5). The decimal spellings
    follow `<fenv.h>` (FIX-P2-MAN102): `FE_DEC_TOWARDZERO`, `FE_DEC_TONEARESTFROMZERO`. -/
def roundDirValid (isDec : Bool) (arg : String) : Bool :=
  if isDec then
    arg == "FE_DEC_TONEAREST" || arg == "FE_DEC_DOWNWARD" || arg == "FE_DEC_UPWARD" ||
    arg == "FE_DEC_TOWARDZERO" || arg == "FE_DEC_TONEARESTFROMZERO" || arg == "FE_DEC_DYNAMIC"
  else
    arg == "FE_TONEAREST" || arg == "FE_DOWNWARD" || arg == "FE_UPWARD" ||
    arg == "FE_TOWARDZERO" || arg == "FE_DYNAMIC"

/-- Validate the operand tokens of `#pragma STDC <name> <arg>` (well-formed: exactly the
    name and its argument).  Returns the diagnostics for a malformed pragma (empty when
    well-formed) and whether the line must be forwarded to the parser: the rounding-mode
    scope pragmas are the only ones with semantics this toolchain implements, so their
    well-formed lines reach the parser, which turns them into scope markers (§7.6.2). -/
def stdcPragmaCheck (ops : Array PPToken) (loc : SrcLoc) : Array Diag × Bool :=
  let name : String := match ops[0]? with
    | some t => if t.kind == .ident then t.text else ""
    | none => ""
  let arg : String := match ops[1]? with | some t => t.text | none => ""
  let bad (msg : String) : Array Diag × Bool := (#[{ loc := loc, msg := msg }], false)
  if name == "" then
    bad "expected a standard pragma name after '#pragma STDC'; expected 'FENV_ACCESS', 'FENV_ROUND', 'FENV_DEC_ROUND', 'FP_CONTRACT', or 'CX_LIMITED_RANGE'"
  else if name == "FENV_ROUND" || name == "FENV_DEC_ROUND" then
    if roundDirValid (name == "FENV_DEC_ROUND") arg then (#[], true)
    else bad (s!"invalid rounding direction '{arg}' in '#pragma STDC {name}'; expected " ++
      (if name == "FENV_DEC_ROUND"
        then "'FE_DEC_TONEAREST', 'FE_DEC_DOWNWARD', 'FE_DEC_UPWARD', 'FE_DEC_TOWARDZERO', 'FE_DEC_TONEARESTFROMZERO', or 'FE_DEC_DYNAMIC'"
        else "'FE_TONEAREST', 'FE_DOWNWARD', 'FE_UPWARD', 'FE_TOWARDZERO', or 'FE_DYNAMIC'"))
  else if stdcSwitchNames.contains name then
    if arg == "ON" || arg == "OFF" || arg == "DEFAULT" then
      -- accepted and dropped: FENV_ACCESS is always ON here (AF-OPT), FP_CONTRACT is
      -- always OFF (no contraction), CX_LIMITED_RANGE is always ON (no range checking)
      (#[], false)
    else bad s!"invalid argument '{arg}' to '#pragma STDC {name}'; expected 'ON', 'OFF', or 'DEFAULT'"
  else
    bad s!"invalid pragma name '{name}' in '#pragma STDC'; expected 'FENV_ROUND', 'FENV_DEC_ROUND', 'FENV_ACCESS', 'FP_CONTRACT', or 'CX_LIMITED_RANGE'"

/-- C23 §6.10.9.1p2-3 destringization of a `_Pragma` operand (the spelling between the
    outer quotes): replace `\"` with `"` and `\\` with `\`. -/
def destringize (s : String) : String := go s.toList ""
where
  /-- C23 §6.10.9.1p2-3: `"` → `"`, `\\` → `\`. -/
  go : List Char → String → String
    | [], acc => acc
    | '\\' :: c :: rest, acc =>
      if c == '"' || c == '\\' then
        go rest (acc ++ String.singleton c)
      else
        go rest (acc ++ String.singleton '\\' ++ String.singleton c)
    | c :: rest, acc => go rest (acc ++ String.singleton c)

/-- Validate a destringized `_Pragma ("STDC …")` operand the same way a `#pragma STDC`
    line is validated; a non-STDC operand is dropped silently. -/
def stdcPragmaOperandDiags (text : String) (loc : SrcLoc) : Array Diag :=
  let words := (text.split (fun c => c == ' ' || c == '\t' || c == '\n')).filter (· != "")
  if words.isEmpty || words[0]! != "STDC" then #[] else
  let ops : Array PPToken :=
    (words.drop 1).toArray.map (fun w => { kind := .ident, text := w, loc := loc })
  (stdcPragmaCheck ops loc).1

/-- Remove `_Pragma ( "string" )` operator sequences (C23 §6.10.9.1).  The operand of a
    `_Pragma ("STDC …")` is validated like the corresponding `#pragma STDC` line and a
    malformed one is diagnosed; every `_Pragma` operator is dropped (the toolchain
    implements no operator-form pragma semantics, so the STDC switch pragmas and the
    operator form of the rounding scopes have no effect). -/
partial def removePragmas (toks : Array PPToken) (i : Nat) (out : Array PPToken) (ds : Array Diag) :
    Array PPToken × Array Diag :=
  if i ≥ toks.size then (out, ds)
  else
    let t := toks[i]!
    if t.kind == .ident && t.text == "_Pragma" && i + 3 < toks.size
        && toks[i+1]!.kind == .punct && toks[i+1]!.text == "(" && toks[i+2]!.kind == .strLit
        && toks[i+3]!.kind == .punct && toks[i+3]!.text == ")" then
      removePragmas toks (i + 4) out (ds ++ stdcPragmaOperandDiags (destringize (unquote toks[i+2]!.text)) t.loc)
    else
      removePragmas toks (i + 1) (out.push t) ds

/-! ## `#define` parsing -/


/-- The macro names that §6.10.10p3 forbids as the subject of a `#define`/`#undef` directive:
    `defined` and the standard predefined macro names (§6.10.9p1). -/
def protectedMacroNames : List String :=
  ["defined", "__LINE__", "__FILE__", "__DATE__", "__TIME__", "__STDC__", "__STDC_VERSION__",
   "__STDC_HOSTED__", "__STDC_UTF_16__", "__STDC_UTF_32__", "__STDC_EMBED_NOT_FOUND__",
   "__STDC_EMBED_FOUND__", "__STDC_EMBED_EMPTY__"]

/-- §6.10.5.2p1/§6.10.5.3p1: in the replacement list of a function-like macro each `#` shall be
    followed by a parameter as the next pp-token, and a `##` shall not occur at the beginning or
    the end of the replacement list. -/
def validateMacroBody (params : Option (List String)) (variadic : Bool) (body : Array PPToken) :
    CResult Unit := do
  let ps := params.getD []
  let isParam (t : PPToken) : Bool :=
    t.kind == .ident && (t.text == "__VA_OPT__" || (t.text == "__VA_ARGS__" && variadic) ||
      ps.contains t.text)
  for i in [0:body.size] do
    let t := body[i]!
    if isPasteOp t && (i == 0 || i + 1 == body.size) then
      failAt t.loc "'##' cannot appear at either end of a macro expansion"
    if t.kind == .punct && (t.text == "#" || t.text == "%:") && params != none then
      if i + 1 >= body.size then
        failAt t.loc "'#' is not followed by a macro parameter"
      else if !isParam body[i+1]! then
        failAt (body[i+1]!).loc "'#' is not followed by a macro parameter"

/-- Parse a macro parameter list (the tokens between `(` and `)`). Returns the parameter names,
    the variadic flag and the index of the closing `)`. -/
partial def parseParams (toks : Array PPToken) (i : Nat) (acc : List String) (variadic : Bool) :
    CResult (List String × Bool × Nat) := do
  if i ≥ toks.size then fail "unterminated macro parameter list"
  else
    let t := toks[i]!
    if isPunctT t ")" then
      return (acc, variadic, i)
    else if isPunctT t "..." then
      if i + 1 < toks.size && isPunctT toks[i+1]! ")" then
        return (acc, true, i + 1)
      else failAt t.loc "expected ')' after '...'"
    else if t.kind == .ident then
      if acc.contains t.text then
        failAt t.loc s!"duplicate macro parameter \"{t.text}\""
      let params := acc ++ [t.text]
      let j := i + 1
      if j < toks.size && isPunctT toks[j]! "..." then
        if j + 1 < toks.size && isPunctT toks[j+1]! ")" then
          return (params, true, j + 1)
        else failAt t.loc "expected ')' after '...'"
      else if j < toks.size && isPunctT toks[j]! "," then
        parseParams toks (j + 1) params variadic
      else if j < toks.size && isPunctT toks[j]! ")" then
        return (params, variadic, j)
      else failAt t.loc "expected ',' or ')' after macro parameter"
    else failAt t.loc "invalid macro parameter"

/-- Parse the tokens after `#define` into a `MacroDef`. -/
def parseDefine (toks : Array PPToken) : CResult MacroDef := do
  let nameTok ← match toks[0]? with
    | some t => if t.kind == .ident then pure t else failAt t.loc "macro names must be identifiers"
    | none => fail "macro definition needs a name"
  let rest := toks.extract 1 toks.size
  if rest.isEmpty then
    return { name := nameTok.text, body := #[] }
  if isPunctT rest[0]! "(" && !rest[0]!.spaceBefore then
    let (params, variadic, close) ← parseParams rest 1 [] false
    let body := rest.extract (close + 1) rest.size
    validateMacroBody (some params) variadic body
    return { name := nameTok.text, params := some params, variadic := variadic,
             body := body.map clearBol }
  else
    validateMacroBody none false (rest.map clearBol)
    return { name := nameTok.text, body := rest.map clearBol }
/-- §6.10.5p2 (benign redefinition): two `#define`s of the same macro name are identical — and
    the redefinition legal and silent — iff both are of the same form (object-like or
    function-like) with the same number and spelling of parameters, and the replacement lists
    are token-wise the same with the same white-space separation between consecutive tokens.
    The number of white spaces separating two tokens is irrelevant, and so is the separation
    before the first replacement token (it follows the macro name / parameter list).  Any other
    redefinition is a constraint violation and must be diagnosed. -/
def sameMacroDef (a b : MacroDef) : Bool :=
  let ws := ((a.body.extract 1 a.body.size).zip (b.body.extract 1 b.body.size)).all
    (fun (x, y) => x.spaceBefore == y.spaceBefore)
  a.params == b.params && a.variadic == b.variadic && a.body.size == b.body.size &&
    (a.body.zip b.body).all (fun (x, y) => x.kind == y.kind && x.text == y.text) && ws

/-! ## Header names and file search -/

/-- Scan for the closing `>` of an angle-form header name starting at index `j`. -/
partial def scanAngle (toks : Array PPToken) (j : Nat) : Option (Bool × String × Array PPToken) :=
  if j ≥ toks.size then none
  else if isPunctT toks[j]! ">" then
    some (false, (toks.extract 1 j).foldl (fun acc u => acc ++ u.text) "",
          toks.extract (j + 1) toks.size)
  else scanAngle toks (j + 1)

/-- Parse a header-name operand (`"..."` or `<...>`). Returns (quoted, name, remaining tokens). -/
def parseHeaderOperand (toks : Array PPToken) : Option (Bool × String × Array PPToken) :=
  match toks[0]? with
  | some t =>
    if t.kind == .strLit && t.text.startsWith "\"" && t.text.endsWith "\"" && t.text.length ≥ 2 then
      some (true, unquote t.text, toks.extract 1 toks.size)
    else if isPunctT t "<" then scanAngle toks 1
    else none
  | none => none

/-- Search the include directories for header `h`; returns the resolved path and contents. -/
partial def findFile (fs : FileSys) (dirs : List String) (h : String) :
    IO (Option (String × String)) := do
  match dirs with
  | [] => return none
  | d :: rest =>
    let p := joinDir d h
    match ← fs.readText p with
    | some c => return some (p, c)
    | none => findFile fs rest h

/-- The include search chain for `#include "h"` (GCC order): the including file's directory,
    then `-iquote`, then `-I`, then the system directories, then `-idirafter`. -/
def quoteChain (cfg : PPConfig) (dir : String) : List String :=
  dir :: cfg.quoteOnlyDirs ++ cfg.quoteDirs ++ cfg.userDirs ++ cfg.systemDirs ++ cfg.afterDirs

/-- The include search chain for `#include <h>` (GCC order): `-I`, then the system
    directories, then `-idirafter`. The including file's directory and `-iquote` are not
    searched for the angle form. -/
def angleChain (cfg : PPConfig) : List String :=
  cfg.userDirs ++ cfg.systemDirs ++ cfg.afterDirs

/-- Is the header resolved from one of the system directories (`-isystem`, the sysroot,
    `-idirafter`)? Used to classify dependencies for `-MM`/`-MMD`. -/
def isSystemHeader (cfg : PPConfig) (name resolved : String) : Bool :=
  name.startsWith "/" ||
    (cfg.systemDirs ++ cfg.afterDirs).any (fun d => joinDir d name == resolved)

/-- Index of the `)` matching the `(` just before index `start` (depth 1). -/
partial def matchParen (toks : Array PPToken) (i : Nat) (depth : Nat) : Option Nat :=
  if i ≥ toks.size then none
  else
    let t := toks[i]!
    if isPunctT t "(" then matchParen toks (i + 1) (depth + 1)
    else if isPunctT t ")" then
      if depth ≤ 1 then some i else matchParen toks (i + 1) (depth - 1)
    else matchParen toks (i + 1) depth

/-! ## `defined` and the `__has_*` queries -/

/-- The `__has_*` query macros: GCC predefines them, so `defined __has_include` etc. hold. -/
def isQueryMacro (name : String) : Bool :=
  name == "__has_include" || name == "__has_embed" || name == "__has_c_attribute" ||
    name == "__has_attribute" || name == "__has_builtin"

/-- Replace `defined X` / `defined(X)` by `1`/`0` before macro expansion of a `#if` line. -/
partial def replaceDefined (macros : MacroTable) (toks : Array PPToken) (i : Nat)
    (out : Array PPToken) : ExceptT Diag IO (Array PPToken) :=
  if i ≥ toks.size then pure out
  else
    let t := toks[i]!
    let numTok (n : PPToken) (v : Bool) : PPToken :=
      { kind := .number, text := if v then "1" else "0", loc := n.loc }
    if t.kind == .ident && t.text == "defined" then
      if i + 1 < toks.size then
        let n := toks[i+1]!
        if n.kind == .ident then
          replaceDefined macros toks (i + 2)
            (out.push (numTok n (macros.contains n.text || isQueryMacro n.text)))
        else if isPunctT n "(" && i + 3 < toks.size && toks[i+2]!.kind == .ident
            && isPunctT toks[i+3]! ")" then
          replaceDefined macros toks (i + 4)
            (out.push (numTok n (macros.contains toks[i+2]!.text || isQueryMacro toks[i+2]!.text)))
        else throw { loc := t.loc, msg := "missing identifier after 'defined'" }
      else throw { loc := t.loc, msg := "missing identifier after 'defined'" }
    else replaceDefined macros toks (i + 1) (out.push t)

/-- Standard C23 attribute names known to `__has_c_attribute`. -/
def knownCAttributes : List String :=
  ["deprecated", "fallthrough", "maybe_unused", "nodiscard", "noreturn", "reproducible", "unsequenced"]
/-- GNU attribute tables for `__has_attribute`: the standard C23 names (shared with
    `__has_c_attribute`) plus the GNU extensions the compiler recognises. -/
def knownGNUAttributes : List String :=
  ["alias", "aligned", "alloc_align", "alloc_size", "always_inline", "artificial", "cleanup",
   "cold", "common", "constructor", "copy", "designated_init", "destructor", "error",
   "externally_visible", "format", "format_arg", "gnu_inline", "hot", "leaf", "malloc",
   "may_alias", "mode", "noclone", "nocommon", "noinit", "noinline", "nonnull", "noplt",
   "nothrow", "packed", "pure", "retain", "returns_nonnull", "returns_twice", "section",
   "sentinel", "target", "tls_model", "transparent_union", "unavailable", "unused", "used",
   "vector_size", "visibility", "warn_if_not_aligned", "warn_unused_result", "warning",
   "weak", "weakref"]

/-- Is `name` an attribute known to `__has_attribute` (the standard C23 table shared with
    `__has_c_attribute`, plus the GNU table)? -/
def knownAttribute (name : String) : Bool :=
  knownCAttributes.contains name || knownGNUAttributes.contains name

/-- The `__builtin_*` names the compiler implements (Sema/Expr.lean `checkBuiltinCall`); the
    `__atomic_*` / `__c11_atomic_*` / `__sync_*` families are recognised by prefix.  This list
    must contain only names Sema accepts: `__has_builtin` reports the truth about what a call
    to the name would do.  (`__builtin_va_arg` and `__builtin_offsetof` are operators, not
    calls, and `__builtin_<libfunc>` follows the library function, so neither appears here.) -/
def knownBuiltins : List String :=
  ["__builtin_va_start", "__builtin_va_end", "__builtin_va_copy", "__builtin_alloca",
   "__builtin_expect", "__builtin_unreachable", "__builtin_trap", "__builtin_constant_p",
   "__builtin_add_overflow", "__builtin_sub_overflow", "__builtin_mul_overflow",
   "__builtin_bswap16", "__builtin_bswap32", "__builtin_bswap64",
   "__builtin_clz", "__builtin_clzl", "__builtin_clzll",
   "__builtin_ctz", "__builtin_ctzl", "__builtin_ctzll",
   "__builtin_popcount", "__builtin_popcountl", "__builtin_popcountll",
   "__builtin_parity", "__builtin_parityl", "__builtin_parityll",
   "__builtin_ffs", "__builtin_ffsl", "__builtin_ffsll",
   "__builtin_frame_address", "__builtin_return_address", "__builtin_prefetch",
   "__builtin_inf", "__builtin_inff", "__builtin_infl",
   "__builtin_huge_val", "__builtin_huge_valf", "__builtin_huge_vall",
   "__builtin_nan", "__builtin_nanf", "__builtin_nanl",
   "__builtin_nans", "__builtin_nansf", "__builtin_nansl",
   "__builtin_infd32", "__builtin_infd64", "__builtin_infd128",
   "__builtin_nand32", "__builtin_nand64", "__builtin_nand128",
   "__builtin_nansd32", "__builtin_nansd64", "__builtin_nansd128"]

/-- Is `name` a builtin known to `__has_builtin`? -/
def knownBuiltin (name : String) : Bool :=
  knownBuiltins.contains name || name.startsWith "__atomic_" ||
    name.startsWith "__c11_atomic_" || name.startsWith "__sync_"

/-- The value of `__has_attribute(operand)`: 1 when the attribute is known — the operand is an
identifier, or `vendor::name` / `__vendor__::name` — else 0. -/
def hasAttributeValue (inner : Array PPToken) : Nat :=
  let name : Option PPToken :=
    if inner.size == 1 then inner[0]?
    else if inner.size == 3 && isPunctT inner[1]! "::" then inner[2]?
    else none
  match name with
  | some a => if a.kind == .ident && knownAttribute a.text then 1 else 0
  | none => 0

/-- The value of `__has_builtin(operand)`: 1 for a builtin name the compiler implements, else 0. -/
def hasBuiltinValue (inner : Array PPToken) : Nat :=
  match inner[0]? with
  | some a => if a.kind == .ident && knownBuiltin a.text then 1 else 0
  | none => 0

/-- Replace `__has_include(...)`, `__has_embed(...)` and `__has_c_attribute(...)` by `0`/`1`/`2`.
    (`__has_attribute` shares the standard attribute table with `__has_c_attribute`;
    `__has_builtin` knows the `__builtin_*`/`__atomic_*`/`__sync_*` names the compiler
    implements).  A `__has_*` query without its argument list is an error (§6.10.2.1p1 for
    `defined` applies analogously; the queries are not ordinary identifiers). -/
partial def replaceHas (fs : FileSys) (cfg : PPConfig) (toks : Array PPToken) (i : Nat)
    (out : Array PPToken) : ExceptT Diag IO (Array PPToken) := do
  if i ≥ toks.size then return out
  else
    let t := toks[i]!
    if t.kind == .ident && (t.text == "__has_include" || t.text == "__has_embed" ||
        t.text == "__has_c_attribute" || t.text == "__has_attribute" || t.text == "__has_builtin") then
      if !(i + 1 < toks.size && isPunctT toks[i+1]! "(") then
        throw { loc := t.loc, msg := s!"'{t.text}' requires a parenthesized operand" }
      match matchParen toks (i + 2) 1 with
      | none => throw { loc := t.loc, msg := s!"unterminated '{t.text}' operand" }
      | some close =>
        let inner := toks.extract (i + 2) close
        let v ←
          if t.text == "__has_c_attribute" then
            pure (match inner[0]? with
              | some a => if knownCAttributes.contains a.text then 1 else 0
              | none => 0)
          else if t.text == "__has_attribute" then
            pure (hasAttributeValue inner)
          else if t.text == "__has_builtin" then
            pure (hasBuiltinValue inner)
          else
            match parseHeaderOperand inner with
            | none => pure 0
            | some (quoted, name, _) =>
              let dirs :=
                if quoted then cfg.quoteOnlyDirs ++ cfg.quoteDirs ++ cfg.userDirs ++
                  cfg.systemDirs ++ cfg.afterDirs
                else cfg.userDirs ++ cfg.systemDirs ++ cfg.afterDirs
              match ← findFile fs dirs name with
              | none => pure 0
              | some (p, _) =>
                if t.text == "__has_include" then pure 1
                else match ← fs.readBinary p with
                  | none => pure 0
                  | some b => pure (if b.isEmpty then 2 else 1)
        let tok : PPToken := { kind := .number, text := toString v, loc := t.loc }
        replaceHas fs cfg toks (close + 1) (out.push tok)
    else replaceHas fs cfg toks (i + 1) (out.push t)

/-- Evaluate a `#if`/`#elif` controlling expression: substitute the `__has_*` queries and
    `defined`, macro-expand the rest, then hand the result to `evalIfExpr`. -/
def evalIfLine (macros : MacroTable) (cfg : PPConfig) (fs : FileSys) (toks : Array PPToken) :
    ExceptT Diag IO Bool := do
  let t0 ← replaceDefined macros toks 0 #[]
  let t1 ← replaceHas fs cfg t0 0 #[]
  let t2 ← liftC (expandTokens { macros := macros, cfg := cfg, inIfDirective := true } t1)
  let t3 ← replaceHas fs cfg t2 0 #[]
  liftC (evalIfExpr t3)

/-! ## `#embed` -/

/-- Evaluate a `limit(...)` operand: a single integer constant directly, anything else through
    the `#if` constant-expression evaluator. -/
def evalLimit (toks : Array PPToken) : CResult Nat :=
  if toks.size == 1 then
    let t := toks[0]!
    if t.kind == .number then
      match parseUInt t.text with
      | some n => pure n
      | none => failAt t.loc s!"invalid embed limit '{t.text}'"
    else failAt t.loc "invalid embed limit"
  else do
    let v ← evalIfValue toks
    pure v.bits.toNat

/-- Parse `#embed` parameters (`limit`, `prefix`, `suffix`, `if_empty`). -/
partial def embedParams (toks : Array PPToken) (limit : Option Nat)
    (pre suf ifEmp : Array PPToken) :
    CResult (Option Nat × Array PPToken × Array PPToken × Array PPToken) := do
  if toks.isEmpty then return (limit, pre, suf, ifEmp)
  else
    let t := toks[0]!
    if t.kind != .ident then failAt t.loc "invalid #embed parameter"
    else if !(1 < toks.size && isPunctT toks[1]! "(") then
      failAt t.loc "expected '(' after #embed parameter name"
    else
      match matchParen toks 2 1 with
      | none => failAt t.loc "unterminated #embed parameter"
      | some close =>
        let inner := toks.extract 2 close
        let rest := toks.extract (close + 1) toks.size
        if t.text == "limit" then
          let n ← evalLimit inner
          embedParams rest (some n) pre suf ifEmp
        else if t.text == "prefix" then embedParams rest limit inner suf ifEmp
        else if t.text == "suffix" then embedParams rest limit pre inner ifEmp
        else if t.text == "if_empty" then embedParams rest limit pre suf inner
        else failAt t.loc s!"unknown #embed parameter '{t.text}'"

/-- The bytes of `bs` as a comma-separated list of decimal integer-constant tokens. -/
def embedBytes (bs : List UInt8) (loc : SrcLoc) : Array PPToken := Id.run do
  let mut out : Array PPToken := #[]
  let mut first := true
  for b in bs do
    if !first then out := out.push { kind := .punct, text := ",", loc := loc }
    out := out.push { kind := .number, text := toString b.toNat, loc := loc }
    first := false
  return out

/-- The pedantic diagnostic for a C23-only construct used before C23 (accepted as a GNU
    extension, like GCC): `none` unless the dialect is older than C23 and `-pedantic` is on. -/
def preC23Diag (cfg : PPConfig) (loc : SrcLoc) (msg : String) : Option Diag :=
  if cfg.opts.preC23 then cfg.opts.warn.pedantic? loc msg else none

/-- Pedantic diagnostics for the C23 `__has_c_attribute` / `__has_embed` queries in a `#if`
    line: one per occurrence, so macro-expanded queries are not re-reported. -/
def queryPedanticDiags (cfg : PPConfig) (toks : Array PPToken) : Array Diag :=
  if cfg.opts.preC23 then
    toks.foldl (fun acc t =>
      if t.kind == .ident && (t.text == "__has_c_attribute" || t.text == "__has_embed") then
        match cfg.opts.warn.pedantic? t.loc (s!"'{t.text}' before C23 is a GCC extension") with
        | some dg => acc.push dg
        | none => acc
      else acc) #[]
  else #[]

/-! ## The directive driver -/

/-- State threaded through directive processing: the macro table and the `#pragma once` marks. -/
structure PPState where
  macros : MacroTable
  once : List String
  /-- Phase 2: warnings (and recoverable errors) collected while preprocessing, in order. -/
  diags : Array Diag := #[]
  /-- `-M` family: every file opened while preprocessing, in order, with its system-header
      classification (`-MM`/`-MMD` drop the system ones). The main file is the first entry. -/
  deps : List (String × Bool) := []
  deriving Inhabited

/-- Append a dependency unless the file is already recorded (first inclusion wins, like GCC). -/
def addDep (st : PPState) (path : String) (sys : Bool) : PPState :=
  { st with deps := if st.deps.any (fun (p, _) => p == path) then st.deps else st.deps ++ [(path, sys)] }

/-- One entry of the conditional-inclusion stack (§6.10.1). -/
structure CondFrame where
  /-- Whether the enclosing region was active when this conditional started. -/
  parentActive : Bool
  /-- Whether some branch of this conditional has already been taken. -/
  taken : Bool
  /-- Whether the current branch is active. -/
  active : Bool
  /-- Whether an `#else` has already been seen. -/
  hadElse : Bool
  /-- Location of the opening directive (for diagnostics). -/
  loc : SrcLoc
  deriving Inhabited

/-- Per-file context of the directive loop. -/
structure FileCtx where
  cfg : PPConfig
  fs : FileSys
  path : String
  lines : Array (Array PPToken)
  lastLoc : SrcLoc
  depth : Nat

/-- Split a pp-token stream into logical lines (each line starts at a `bol` token). -/
def splitLines (toks : Array PPToken) : Array (Array PPToken) := Id.run do
  let mut lines : Array (Array PPToken) := #[]
  let mut cur : Array PPToken := #[]
  for t in toks do
    if t.bol && !cur.isEmpty then
      lines := lines.push cur
      cur := #[t]
    else cur := cur.push t
  if !cur.isEmpty then lines := lines.push cur
  return lines

/-- Number of parentheses still open at the end of a token list: `(` opens, `)` closes, never
    below zero.  String and character literals are single tokens, so their contents do not
    participate. -/
def openParens (toks : Array PPToken) : Nat :=
  toks.foldl (fun d t =>
    if isPunctT t "(" then d + 1
    else if isPunctT t ")" && d > 0 then d - 1 else d) 0

/-- Whether an invocation of a function-like macro has opened in the token list: an identifier
    naming a function-like macro followed by `(` (§6.10.4.1). -/
def hasOpenInvocation (toks : Array PPToken) (macros : MacroTable) : Bool :=
  (toks.zip (toks.extract 1 toks.size)).any fun p =>
    let a := p.1
    let b := p.2
    a.kind == .ident && (macros.get? a.text).any (fun d => d.params != none) && isPunctT b "("

/-- Splice a text line and the following lines that continue a function-like macro invocation
    started on it into one logical line (§6.10.4p5/§6.10.5p10: within an invocation new-line is
    ordinary white space).  Two conditions splice the next line into `acc`: either `acc` ends
    with a name that denotes a function-like macro and the next line opens with `(` (the
    invocation's `(` follows the name), or an invocation has already opened on `acc` and its
    parentheses are still unbalanced, so the next line continues the argument list.  Directive
    lines are never swallowed.  The spliced tokens keep their own locations (so `__LINE__` is
    the physical line of each token) but lose `bol`.  Returns the spliced line and the
    index of the first unconsumed line. -/
partial def spliceCall (lines : Array (Array PPToken)) (macros : MacroTable) (i : Nat)
    (acc : Array PPToken) : Array PPToken × Nat :=
  if h : i + 1 < lines.size then
    let next := lines[i + 1]!
    let isDirective := !next.isEmpty && next[0]!.bol && next[0]!.kind == .punct &&
      (next[0]!.text == "#" || next[0]!.text == "%:")
    let startsParen := !next.isEmpty && isPunctT next[0]! "("
    let invoked := match acc.back? with
      | some t => t.kind == .ident && (macros.get? t.text).any (fun d => d.params != none)
      | none => false
    let continues := openParens acc > 0 && hasOpenInvocation acc macros
    if !isDirective && ((invoked && startsParen) || continues) then
      spliceCall lines macros (i + 1)
        (acc ++ next.map (fun t => if t.bol then { t with bol := false, spaceBefore := true } else clearBol t))
    else
      (acc, i + 1)
  else (acc, i + 1)

/-- The `#line` directive (and the `# <number>` line-marker form): macro-expand the operands,
    then set the reported line number (and optionally file name) of the following lines. -/
def doLineDirective (st : PPState) (cfg : PPConfig) (curFile : String) (line : Array PPToken)
    (ops : Array PPToken) : ExceptT Diag IO (Int × String) := do
  let ex ← liftC (expandTokens { macros := st.macros, cfg := cfg } ops)
  match ex[0]? with
  | some n =>
    if n.kind != .number then throw { loc := n.loc, msg := "invalid #line directive" }
    else
      match parseUInt n.text with
      | none => throw { loc := n.loc, msg := s!"invalid line number '{n.text}'" }
      | some ln =>
        -- §6.10.6p4: the digit-sequence shall specify a decimal integer in 1..2147483647
        if ln == 0 || ln > 2147483647 then
          throw { loc := n.loc, msg := s!"line number {n.text} out of range (1..2147483647)" }
        -- §6.10.6p5: only an optional s-char-sequence (file name) may follow
        if ex.size > 2 then
          throw { loc := ex[2]!.loc, msg := "too many tokens after #line" }
        let file : String ←
          match ex[1]? with
          | some f =>
            if f.kind == .strLit then pure (unquote f.text)
            else throw { loc := f.loc, msg := "invalid file name in #line directive" }
          | none => pure curFile
        let lastLine := line[line.size - 1]!.loc.line
        return ((ln : Int) - ((lastLine + 1) : Int), file)
  | none => throw { loc := line[0]!.loc, msg := "#line requires a line number" }

/-- `-Wtrigraphs` (when trigraph translation is off): report `??X` sequences that phase 1 would
    have replaced. Scanned on the token stream for code positions and inside string/char
    literal spellings, where phase 1 replacement would change the literal's value too. -/
def trigraphDiagsInText (cfg : PPConfig) (loc : SrcLoc) (s : String) : Array Diag := Id.run do
  let mut ds := #[]
  let cs := s.toList
  let mut i := 0
  while i + 2 < cs.length do
    if cs[i]! == '?' && cs[i+1]! == '?' && (Lex.trigraphChar (cs[i+2]!)).isSome then
      match cfg.opts.warn.diag? "trigraphs" loc s!"trigraph ??{cs[i+2]!} ignored" with
      | some dg => ds := ds.push dg
      | none => ()
    i := i + 1
  ds

def trigraphDiags (cfg : PPConfig) (toks : Array PPToken) : Array Diag :=
  if cfg.trigraphs then #[]
  else Id.run do
    let mut ds := #[]
    let mut i := 0
    while i + 2 < toks.size do
      let a := toks[i]!
      let b := toks[i + 1]!
      let c := toks[i + 2]!
      if a.text == "?" && b.text == "?" && !b.spaceBefore && c.kind == .punct && !c.spaceBefore &&
          (Lex.trigraphChar (c.text.toList.getD 0 '\x00')).isSome then
        match cfg.opts.warn.diag? "trigraphs" a.loc s!"trigraph ??{c.text} ignored" with
        | some dg => ds := ds.push dg
        | none => ()
      i := i + 1
    -- string and character literals: phase 1 would replace `??X` inside them too
    for t in toks do
      if t.kind == .strLit || t.kind == .charConst then
        ds := ds ++ trigraphDiagsInText cfg t.loc t.text
    ds

mutual

/-- Preprocess one file: tokenize, split into lines and run the directive loop. -/
partial def processFile (cfg : PPConfig) (fs : FileSys) (path : String) (src : String)
    (st : PPState) (depth : Nat) : ExceptT Diag IO (PPState × Array PPToken) := do
  if depth > 200 then throw { loc := {}, msg := "include nested too deeply" }
  if cfg.showIncludes && depth > 0 then
    -- like GCC's -H: only included headers are listed, one dot per include level
    -- (the first-level `#include` gets a single dot); the main file is not listed
    IO.eprintln (String.mk (List.replicate depth '.') ++ " " ++ path)
  let toks ← liftC (Lex.ppTokenizeTrigraph cfg.opts cfg.trigraphs path src)
  let lines := splitLines toks
  let lastLoc := if toks.isEmpty then {} else toks[toks.size - 1]!.loc
  let (st', out) ← runLines
    { cfg := cfg, fs := fs, path := path, lines := lines, lastLoc := lastLoc, depth := depth }
    0 [] st 0 path #[]
  return ({ st' with diags := st'.diags ++ trigraphDiags cfg toks }, out)

/-- The directive/text-line loop over one file's lines. -/
partial def runLines (ctx : FileCtx) (i : Nat) (stack : List CondFrame) (st : PPState)
    (delta : Int) (curFile : String) (out : Array PPToken) :
    ExceptT Diag IO (PPState × Array PPToken) := do
  if i ≥ ctx.lines.size then
    match stack with
    | [] => return (st, out)
    | _ => throw { loc := ctx.lastLoc, msg := "unterminated conditional directive" }
  else
    let line := ctx.lines[i]!
    let active := match stack with | [] => true | f :: _ => f.active
    let tok0 := line[0]!
    if tok0.bol && tok0.kind == .punct && (tok0.text == "#" || tok0.text == "%:") then
      handleDirective ctx (i + 1) line stack st delta curFile out
    else if !active then
      runLines ctx (i + 1) stack st delta curFile out
    else
      let (line', i') := spliceCall ctx.lines st.macros i line
      let toks := presume line' delta curFile
      let ex ← liftC (expandTokens { macros := st.macros, cfg := ctx.cfg } toks)
      let (pragToks, pragDs) := removePragmas (sepHash ex 0) 0 #[] #[]
      let st := if pragDs.isEmpty then st else { st with diags := st.diags ++ pragDs }
      runLines ctx i' stack st delta curFile (out ++ pragToks)

/-- Execute one directive line (or skip it inside an inactive group). -/
partial def handleDirective (ctx : FileCtx) (next : Nat) (line : Array PPToken)
    (stack : List CondFrame) (st : PPState) (delta : Int) (curFile : String)
    (out : Array PPToken) : ExceptT Diag IO (PPState × Array PPToken) := do
  let active := match stack with | [] => true | f :: _ => f.active
  let tok0 := line[0]!
  let rest := line.extract 1 line.size
  let loc := tok0.loc
  let cfg := ctx.cfg
  let env : MacroEnv := { macros := st.macros, cfg := cfg }
  match rest[0]? with
  | none => runLines ctx next stack st delta curFile out  -- null directive
  | some d =>
    if d.kind == .number then
      -- `# <number> ["file"]` line-marker form of the line directive
      let (delta', file') ← doLineDirective st cfg curFile line (presume rest delta curFile)
      runLines ctx next stack st delta' file' out
    else if d.kind != .ident then
      if active then throw { loc := loc, msg := "invalid preprocessing directive" }
      else runLines ctx next stack st delta curFile out
    else
      let ops := rest.extract 1 rest.size
      match d.text with
      | "ifdef" | "ifndef" =>
        let nameOk := match ops[0]? with | some n => n.kind == .ident | none => false
        if active && !nameOk then
          throw { loc := loc, msg := s!"no macro name given in '#{d.text}' directive" }
        let defined := match ops[0]? with
          | some n => st.macros.contains n.text | none => false
        let cond := active && (if d.text == "ifdef" then defined else !defined)
        runLines ctx next
          ({ parentActive := active, taken := cond, active := cond, hadElse := false, loc := loc }
            :: stack) st delta curFile out
      | "if" =>
        let st := { st with diags := st.diags ++ queryPedanticDiags cfg ops }
        let cond ←
          if active then
            evalIfLine st.macros cfg ctx.fs (presume ops delta curFile)
          else pure false
        runLines ctx next
          ({ parentActive := active, taken := cond, active := active && cond, hadElse := false,
             loc := loc } :: stack) st delta curFile out
      | "elif" | "elifdef" | "elifndef" =>
        if d.text != "elif" && cfg.opts.preC23 && cfg.opts.strict then
          -- In the strict ISO C11/C17 dialects `#elifdef`/`#elifndef` are not directives at all
          -- (gcc 13): like any unknown directive they error in an active group and are silently
          -- ignored in a skipped group, so the branch is never selected.
          if active then
            throw { loc := loc, msg := s!"invalid preprocessing directive '{d.text}'" }
          runLines ctx next stack st delta curFile out
        else
          match stack with
          | [] => throw { loc := loc, msg := s!"'#{d.text}' without #if" }
          | f :: up =>
            if f.hadElse then throw { loc := loc, msg := s!"'#{d.text}' after #else" }
            else
              let nameOk := match ops[0]? with | some n => n.kind == .ident | none => false
              if f.parentActive && !f.taken && d.text != "elif" && !nameOk then
                throw { loc := loc, msg := s!"no macro name given in '#{d.text}' directive" }
              let st :=
                if f.parentActive && !f.taken then
                  if d.text != "elif" then
                    match preC23Diag cfg loc (s!"'#{d.text}' before C23 is a GCC extension") with
                    | none => st
                    | some dg => { st with diags := st.diags.push dg }
                  else { st with diags := st.diags ++ queryPedanticDiags cfg ops }
                else st
              let cond ←
                if f.parentActive && !f.taken then
                  if d.text == "elif" then
                    evalIfLine st.macros cfg ctx.fs (presume ops delta curFile)
                  else
                    let defined := match ops[0]? with
                      | some n => st.macros.contains n.text | none => false
                    pure (if d.text == "elifdef" then defined else !defined)
                else pure false
              let taken' := f.taken || (f.parentActive && cond)
              let active' := f.parentActive && !f.taken && cond
              runLines ctx next
                ({ f with taken := taken', active := active', hadElse := false } :: up)
                st delta curFile out
      | "else" =>
        match stack with
        | [] => throw { loc := loc, msg := "#else without #if" }
        | f :: up =>
          if f.hadElse then throw { loc := loc, msg := "#else after #else" }
          else
            runLines ctx next
              ({ f with taken := true, active := f.parentActive && !f.taken, hadElse := true } :: up)
              st delta curFile out
      | "endif" =>
        match stack with
        | [] => throw { loc := loc, msg := "#endif without #if" }
        | _ :: up => runLines ctx next up st delta curFile out
      | _ =>
        if !active then runLines ctx next stack st delta curFile out
        else match d.text with
          | "define" =>
            let defn ← liftC (parseDefine ops)
            let st :=
              if defn.variadic && defn.body.any (fun t => t.kind == .ident && t.text == "__VA_OPT__") then
                match preC23Diag cfg loc "'__VA_OPT__' is not available until C23" with
                | none => st
                | some dg => { st with diags := st.diags.push dg }
              else st
            if protectedMacroNames.contains defn.name then
              throw { loc := loc, msg := s!"'{defn.name}' cannot be used as a macro name" }
            match st.macros.get? defn.name with
            | some old =>
              if !(sameMacroDef old defn) then
                throw { severity := .error, loc := loc, msg := s!"'{defn.name}' macro redefined" }
            | none => pure ()
            runLines ctx next stack { st with macros := st.macros.insert defn.name defn }
              delta curFile (if cfg.dumpDefines then out ++ line else out)
          | "undef" =>
            match ops[0]? with
            | some n =>
              if n.kind != .ident then throw { loc := n.loc, msg := "macro names must be identifiers" }
              else if protectedMacroNames.contains n.text then
                throw { loc := n.loc, msg := s!"'{n.text}' cannot be undefined" }
              else runLines ctx next stack { st with macros := st.macros.erase n.text }
                     delta curFile (if cfg.dumpDefines then out ++ line else out)
            | none => throw { loc := loc, msg := "no macro name given in #undef" }
          | "include" =>
            let hdr ← match parseHeaderOperand ops with
              | some h => pure h
              | none =>
                let ex ← liftC (expandTokens env (presume ops delta curFile))
                match parseHeaderOperand ex with
                | some h => pure h
                | none => throw { loc := loc, msg := "#include expects \"FILENAME\" or <FILENAME>" }
            let (quoted, name, _) := hdr
            let dirs :=
              if quoted then quoteChain cfg (dirOf ctx.path)
              else angleChain cfg
            match ← findFile ctx.fs dirs name with
            | none =>
              if cfg.assumeMissingHeaders then
                -- `-MG`: a header that does not exist is assumed to be a generated file; it is
                -- recorded as a dependency (as written in the #include) instead of an error
                let st := addDep st name false
                runLines ctx next stack st delta curFile out
              else throw { loc := loc, msg := s!"'{name}' file not found" }
            | some (p, src) =>
              let st := addDep st p (isSystemHeader cfg name p)
              -- `-dI`: keep the `#include` directive line itself in the output
              let out := if cfg.dumpIncludes then out ++ line else out
              if st.once.contains p then
                runLines ctx next stack st delta curFile out
              else
                let (st', toks') ← processFile cfg ctx.fs p src st (ctx.depth + 1)
                runLines ctx next stack st' delta curFile (out ++ toks')
          | "embed" =>
            let st := match preC23Diag cfg loc "'#embed' before C23 is a GCC extension" with
              | some dg => { st with diags := st.diags.push dg }
              | none => st
            let hdr ← match parseHeaderOperand ops with
              | some h => pure h
              | none =>
                let ex ← liftC (expandTokens env (presume ops delta curFile))
                match parseHeaderOperand ex with
                | some h => pure h
                | none => throw { loc := loc, msg := "#embed expects \"FILENAME\" or <FILENAME>" }
            let (quoted, name, params) := hdr
            let dirs :=
              if quoted then dirOf ctx.path :: cfg.quoteDirs ++ cfg.systemDirs
              else cfg.quoteDirs ++ cfg.systemDirs
            match ← findFile ctx.fs dirs name with
            | none => throw { loc := loc, msg := s!"'{name}' file not found" }
            | some (p, _) =>
              match ← ctx.fs.readBinary p with
              | none => throw { loc := loc, msg := s!"'{name}' file not found" }
              | some bs =>
                let (lim, pre, suf, ifEmp) ← liftC (embedParams params none #[] #[] #[])
                let bytes := match lim with
                  | some n => bs.toList.take n
                  | none => bs.toList
                if bytes.isEmpty then
                  let ex ← liftC (expandTokens env (presume ifEmp delta curFile))
                  runLines ctx next stack st delta curFile (out ++ ex)
                else
                  let pre' ← liftC (expandTokens env (presume pre delta curFile))
                  let suf' ← liftC (expandTokens env (presume suf delta curFile))
                  runLines ctx next stack st delta curFile
                    (out ++ pre' ++ embedBytes bytes loc ++ suf')
          | "pragma" =>
            match ops[0]? with
            | some n =>
              if n.kind == .ident && n.text == "once" then
                runLines ctx next stack { st with once := ctx.path :: st.once } delta curFile out
              else if active && n.kind == .ident && n.text == "STDC" then
                -- AF-PRAGMA: validate `#pragma STDC <name> <arg>` (C23 §6.10.10, Annex F);
                -- a well-formed rounding-mode scope line is forwarded to the parser, which
                -- implements the §7.6.2 scope semantics; everything else is dropped.
                let (ds, fwd) := stdcPragmaCheck (ops.extract 1 ops.size) loc
                if fwd then
                  runLines ctx next stack st delta curFile (out ++ presume line delta curFile)
                else
                  runLines ctx next stack { st with diags := st.diags ++ ds } delta curFile out
              else runLines ctx next stack st delta curFile out
            | none => runLines ctx next stack st delta curFile out
          | "line" =>
            let (delta', file') ← doLineDirective st cfg curFile line (presume ops delta curFile)
            runLines ctx next stack st delta' file' out
          | "error" =>
            -- GCC keeps preprocessing after #error: the diagnostic fails the compile at the end
            let st := { st with diags := st.diags.push { loc := loc, msg := renderToks ops } }
            runLines ctx next stack st delta curFile out
          | "warning" =>
            -- phase 2: collected (rendered by the driver), controlled by -Werror / -w / -Wcpp
            let st := match cfg.opts.warn.diag? "cpp" loc ("#warning " ++ renderToks ops) with
              | some dg => { st with diags := st.diags.push dg }
              | none => st
            let st := match preC23Diag cfg loc "'#warning' before C23 is a GCC extension" with
              | some dg => { st with diags := st.diags.push dg }
              | none => st
            runLines ctx next stack st delta curFile out
          | "ident" | "sccs" => runLines ctx next stack st delta curFile out
          | _ => throw { loc := loc, msg := s!"invalid preprocessing directive '{d.text}'" }

end

/-- The common preprocessing pipeline: `-include` / `-imacros` files first (in command-line
    order; their macros take effect, only `-include` tokens become part of the output), then the
    main file. The main file is recorded as the first dependency (for the `-M` family). -/
partial def preprocessCore (cfg : PPConfig) (fs : FileSys) (path : String) (src : String) :
    ExceptT Diag IO (Array PPToken × PPState) := do
  match initialMacros cfg with
  | .error d => throw d
  | .ok tbl =>
    -- the main file itself is a dependency of the rule (`t.o: t.c ...`)
    let st0 := addDep { macros := tbl, once := [] } path false
    let (st1, pre) ← cfg.forceIncludes.foldlM (fun acc inc => do
      let (name, macrosOnly) := inc
      match ← findFile fs (quoteChain cfg ".") name with
      | none => throw { loc := {}, msg := s!"'{name}' file not found" }
      | some (fp, fsrc) =>
        let st := addDep acc.1 fp (isSystemHeader cfg name fp)
        let (st', toks') ← processFile cfg fs fp fsrc st 1
        return (st', if macrosOnly then acc.2 else acc.2 ++ toks')) (st0, #[])
    let (st, toks) ← processFile cfg fs path src st1 0
    return (pre ++ toks, st)

def preprocess (cfg : PPConfig) (fs : FileSys) (path : String) (src : String) :
    IO (CResult (Array PPToken)) := do
  match ← (preprocessCore cfg fs path src).run with
  | .error d =>
    -- `#error` (and other error diagnostics) no longer abort preprocessing: the driver keeps
    -- going and reports at the end via `preprocessDiags`. This legacy entry point still fails
    -- on the first collected error, as it did when `#error` aborted.
    return .error d
  | .ok (toks, st) =>
    match st.diags.find? (·.severity == .error) with
    | some d => return .error d
    | none => return .ok toks

def preprocessDiags (cfg : PPConfig) (fs : FileSys) (path : String) (src : String) :
    IO (CResult (Array PPToken × Array Diag)) := do
  match ← (preprocessCore cfg fs path src).run with
  | .error d => return .error d
  | .ok (toks, st) => return .ok (toks, st.diags)

def preprocessFull (cfg : PPConfig) (fs : FileSys) (path : String) (src : String) :
    IO (CResult (Array PPToken × PPState × Array Diag)) := do
  match ← (preprocessCore cfg fs path src).run with
  | .error d => return .error d
  | .ok (toks, st) => return .ok (toks, st, st.diags)

end C23.PP
