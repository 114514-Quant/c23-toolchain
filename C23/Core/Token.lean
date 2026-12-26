/-
  C23.Core.Token — LOCKED CORE CONTRACT.
  Preprocessing tokens (translation phases 3–4) and C tokens (phase 7).
-/
import C23.Core.Basic
import C23.Core.LangOpts

namespace C23

/-! ## Preprocessing tokens (ISO/IEC 9899:2024 §6.4, §6.10) -/

inductive PPKind where
  | ident        -- identifier (including keywords; keywords are recognised in phase 7)
  | number       -- pp-number
  | charConst    -- character-constant, spelling includes prefix and quotes
  | strLit       -- string-literal, spelling includes prefix and quotes
  | punct        -- punctuator (spelling may be a digraph)
  | headerName   -- <...> or "..." header-name, only produced in #include / #embed / __has_include context
  | other        -- any other non-white-space character
  deriving Repr, BEq, Inhabited, DecidableEq

/-- A preprocessing token. `text` is the exact spelling after line splicing (phase 2).
    `spaceBefore` = white space (or a comment) precedes the token on the same line.
    `bol` = token is the first token of a logical source line (needed for directives).
    `hide` = macro hide set (names of macros that must not be expanded again). -/
structure PPToken where
  kind : PPKind
  text : String
  loc : SrcLoc := {}
  spaceBefore : Bool := false
  bol : Bool := false
  hide : List String := []
  deriving Repr, BEq, Inhabited

/-! ## Keywords (§6.4.1). Alternate spellings `_Alignas _Alignof _Bool _Static_assert _Thread_local`
    map to `kwAlignas kwAlignof kwBool kwStaticAssert kwThreadLocal`. -/

inductive Keyword where
  | kwAlignas | kwAlignof | kwAuto | kwBool | kwBreak | kwCase | kwChar | kwConst | kwConstexpr
  | kwContinue | kwDefault | kwDo | kwDouble | kwElse | kwEnum | kwExtern | kwFalse | kwFloat
  | kwFor | kwGoto | kwIf | kwInline | kwInt | kwLong | kwNullptr | kwRegister | kwRestrict
  | kwReturn | kwShort | kwSigned | kwSizeof | kwStatic | kwStaticAssert | kwStruct | kwSwitch
  | kwThreadLocal | kwTrue | kwTypedef | kwTypeof | kwTypeofUnqual | kwUnion | kwUnsigned
  | kwVoid | kwVolatile | kwWhile
  | kwAtomic | kwBitInt | kwComplex | kwDecimal128 | kwDecimal32 | kwDecimal64 | kwGeneric
  | kwImaginary | kwNoreturn
  /-- GNU `asm` / `__asm__` / `__asm` (phase 2). Plain `asm` is a keyword only in GNU dialects. -/
  | kwAsm
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

def Keyword.table : List (String × Keyword) := [
  ("alignas", .kwAlignas), ("_Alignas", .kwAlignas), ("alignof", .kwAlignof), ("_Alignof", .kwAlignof),
  ("auto", .kwAuto), ("bool", .kwBool), ("_Bool", .kwBool), ("break", .kwBreak), ("case", .kwCase),
  ("char", .kwChar), ("const", .kwConst), ("constexpr", .kwConstexpr), ("continue", .kwContinue),
  ("default", .kwDefault), ("do", .kwDo), ("double", .kwDouble), ("else", .kwElse), ("enum", .kwEnum),
  ("extern", .kwExtern), ("false", .kwFalse), ("float", .kwFloat), ("for", .kwFor), ("goto", .kwGoto),
  ("if", .kwIf), ("inline", .kwInline), ("int", .kwInt), ("long", .kwLong), ("nullptr", .kwNullptr),
  ("register", .kwRegister), ("restrict", .kwRestrict), ("return", .kwReturn), ("short", .kwShort),
  ("signed", .kwSigned), ("sizeof", .kwSizeof), ("static", .kwStatic),
  ("static_assert", .kwStaticAssert), ("_Static_assert", .kwStaticAssert), ("struct", .kwStruct),
  ("switch", .kwSwitch), ("thread_local", .kwThreadLocal), ("_Thread_local", .kwThreadLocal),
  ("true", .kwTrue), ("typedef", .kwTypedef), ("typeof", .kwTypeof), ("typeof_unqual", .kwTypeofUnqual),
  ("union", .kwUnion), ("unsigned", .kwUnsigned), ("void", .kwVoid), ("volatile", .kwVolatile),
  ("while", .kwWhile), ("_Atomic", .kwAtomic), ("_BitInt", .kwBitInt), ("_Complex", .kwComplex),
  ("_Decimal128", .kwDecimal128), ("_Decimal32", .kwDecimal32), ("_Decimal64", .kwDecimal64),
  ("_Generic", .kwGeneric), ("_Imaginary", .kwImaginary), ("_Noreturn", .kwNoreturn),
  -- phase 2: GNU alternate spellings (always recognised; reserved identifiers) and `asm`
  ("__asm__", .kwAsm), ("__asm", .kwAsm), ("asm", .kwAsm),
  ("__alignof__", .kwAlignof), ("__alignof", .kwAlignof), ("__inline__", .kwInline),
  ("__inline", .kwInline), ("__restrict__", .kwRestrict), ("__restrict", .kwRestrict),
  ("__volatile__", .kwVolatile), ("__volatile", .kwVolatile), ("__const__", .kwConst),
  ("__const", .kwConst), ("__signed__", .kwSigned), ("__signed", .kwSigned),
  ("__thread", .kwThreadLocal), ("__complex__", .kwComplex)
]



def Keyword.ofString? (s : String) : Option Keyword :=
  (Keyword.table.find? (fun p => p.1 == s)).map (·.2)

/-- Keywords that exist only since C23 (identifiers with `-std=c11`/`c17`; `typeof` stays a keyword
    in the GNU dialects `gnu11`/`gnu17`, as in GCC). The `_Xxx` spellings are keywords everywhere. -/
def Keyword.c23Only : List String :=
  ["alignas", "alignof", "bool", "constexpr", "false", "nullptr", "static_assert", "thread_local",
   "true", "typeof", "typeof_unqual"]

/-- Phase 7 keyword recognition for the selected dialect (docs/PHASE2.md §Dialects). -/
def Keyword.ofStringStd? (o : LangOpts) (s : String) : Option Keyword :=
  if s == "asm" then (if o.gnu then some .kwAsm else none)
  else if o.preC23 && Keyword.c23Only.contains s && !(o.gnu && s == "typeof") then none
  else Keyword.ofString? s

/-- Canonical (C23, lower-case where available) spelling. -/
def Keyword.spelling (k : Keyword) : String :=
  match Keyword.table.find? (fun p => p.2 == k) with
  | some p => p.1
  | none => "?"

/-! ## Punctuators (§6.4.6). Digraphs map to the same constructor as their primary spelling. -/

inductive Punct where
  | lbracket | rbracket | lparen | rparen | lbrace | rbrace | dot | arrow
  | plusplus | minusminus | amp | star | plus | minus | tilde | bang
  | slash | percent | shl | shr | lt | gt | le | ge | eqeq | ne | caret | pipe
  | ampamp | pipepipe | question | colon | coloncolon | semi | ellipsis
  | assign | starAssign | slashAssign | percentAssign | plusAssign | minusAssign
  | shlAssign | shrAssign | ampAssign | caretAssign | pipeAssign
  | comma | hash | hashhash
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

/-- All punctuator spellings, longest first within each prefix family (useful for maximal munch). -/
def Punct.table : List (String × Punct) := [
  ("%:%:", .hashhash), ("...", .ellipsis), ("<<=", .shlAssign), (">>=", .shrAssign),
  ("->", .arrow), ("++", .plusplus), ("--", .minusminus), ("<<", .shl), (">>", .shr),
  ("<=", .le), (">=", .ge), ("==", .eqeq), ("!=", .ne), ("&&", .ampamp), ("||", .pipepipe),
  ("::", .coloncolon), ("*=", .starAssign), ("/=", .slashAssign), ("%=", .percentAssign),
  ("+=", .plusAssign), ("-=", .minusAssign), ("&=", .ampAssign), ("^=", .caretAssign),
  ("|=", .pipeAssign), ("##", .hashhash), ("<:", .lbracket), (":>", .rbracket), ("<%", .lbrace),
  ("%>", .rbrace), ("%:", .hash),
  ("[", .lbracket), ("]", .rbracket), ("(", .lparen), (")", .rparen), ("{", .lbrace), ("}", .rbrace),
  (".", .dot), ("&", .amp), ("*", .star), ("+", .plus), ("-", .minus), ("~", .tilde), ("!", .bang),
  ("/", .slash), ("%", .percent), ("<", .lt), (">", .gt), ("^", .caret), ("|", .pipe),
  ("?", .question), (":", .colon), (";", .semi), ("=", .assign), (",", .comma), ("#", .hash)
]

def Punct.ofString? (s : String) : Option Punct :=
  (Punct.table.find? (fun p => p.1 == s)).map (·.2)

/-- Primary (non-digraph) spelling. -/
def Punct.spelling (p : Punct) : String :=
  match (Punct.table.filter (fun q => q.2 == p)).getLast? with
  | some q => q.1
  | none => "?"

/-! ## C tokens after phases 5–7 -/

/-- Encoding prefix of a character constant or string literal. -/
inductive Encoding where
  | plain   -- no prefix
  | utf8    -- u8
  | utf16   -- u
  | utf32   -- U
  | wide    -- L  (wchar_t = int, UTF-32)
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

/-- Length/size suffix of an integer constant (§6.4.4.1). -/
inductive IntSize where
  | none
  | long      -- l / L
  | llong     -- ll / LL
  | bitInt    -- wb / WB  (bit-precise)
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

/-- Floating suffix (§6.4.4.2). The decimal floating suffixes (FIX-P2-MAN99) exist in the contract;
    the lexer rejects them until task PH3-DFP-FRONT enables `_Decimal` constants. -/
inductive FloatSuffix where
  | none     -- double
  | f        -- float
  | l        -- long double
  | df       -- _Decimal32  (df / DF)
  | dd       -- _Decimal64  (dd / DD)
  | dl       -- _Decimal128 (dl / DL)
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

/-- Exact value of a floating constant: `mant * base^exp` where base is 2 (hex float) or 10.
    Rounding to the target format happens later (Literal / ConstEval). -/
structure FloatConst where
  mant : Nat
  exp : Int
  base2 : Bool
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

inductive TokKind where
  | kw (k : Keyword)
  | ident (name : String)
  /-- Integer constant: value, whether written in decimal, `u` suffix, size suffix. -/
  | intLit (value : Nat) (decimal : Bool) (unsignedSuffix : Bool) (size : IntSize)
  | floatLit (value : FloatConst) (suffix : FloatSuffix)
  /-- Character constant: encoding and the value of the constant (already converted, §6.4.4.5). -/
  | charLit (enc : Encoding) (value : Int)
  /-- String literal after concatenation (phase 6): code units WITHOUT the terminating zero. -/
  | strLit (enc : Encoding) (units : Array Nat)
  | punct (p : Punct)
  | eof
  deriving Repr, BEq, Inhabited

structure Token where
  kind : TokKind
  loc : SrcLoc := {}
  /-- Original spelling (for diagnostics). -/
  spelling : String := ""
  deriving Repr, BEq, Inhabited

end C23
