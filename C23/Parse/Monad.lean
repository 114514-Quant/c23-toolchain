/-
  C23.Parse.Monad — LOCKED shared contract of the parser tasks (Leader-owned).
  Parser state (token stream + typedef-name scopes), primitive combinators, and `Hooks` used to
  break the mutual recursion between Parse.Expr / Parse.Decl / Parse.Stmt (which live in separate
  files owned by different tasks). `Parse.Main` ties the knot with a fuel-indexed `mkHooks`.
-/
import C23.Core.AST
import C23.Core.LangOpts
import Std.Data.HashMap

namespace C23.Parse
open C23.AST

/-- Ordinary-identifier scope entry: `true` = typedef name, `false` = other ordinary identifier
    (shadows an outer typedef). -/
abbrev Scope := Std.HashMap String Bool

structure PState where
  toks : Array Token
  pos : Nat := 0
  /-- Innermost scope first. The file scope is the last element. -/
  scopes : List Scope := [{}]
  /-- Phase 2: dialect / diagnostic options. -/
  opts : LangOpts := {}
  /-- Phase 2: diagnostics collected so far (warnings, pedantic diagnostics, and syntax errors that
      were recovered from by `recoverTo`). Errors here make the compilation fail. -/
  diags : Array Diag := #[]
  deriving Inhabited

abbrev ParserM := StateT PState (Except Diag)

def peekN (n : Nat) : ParserM Token := do
  let s ← get
  return s.toks.getD (s.pos + n) (s.toks.back?.getD { kind := .eof })

def peek : ParserM Token := peekN 0

def advance : ParserM Token := do
  let t ← peek
  modify fun s => { s with pos := min (s.pos + 1) (s.toks.size - 1) }
  return t

def curLoc : ParserM SrcLoc := return (← peek).loc

def failHere {α : Type} (msg : String) : ParserM α := do
  let t ← peek
  throw { loc := t.loc, msg := s!"{msg} (at '{t.spelling}')" }

def isPunct (p : Punct) : ParserM Bool := do
  match (← peek).kind with
  | .punct q => return q == p
  | _ => return false

def isPunctAt (n : Nat) (p : Punct) : ParserM Bool := do
  match (← peekN n).kind with
  | .punct q => return q == p
  | _ => return false

def isKw (k : Keyword) : ParserM Bool := do
  match (← peek).kind with
  | .kw k' => return k == k'
  | _ => return false

/-- Consume punctuator `p` if present. -/
def acceptPunct (p : Punct) : ParserM Bool := do
  if ← isPunct p then let _ ← advance; return true else return false

def acceptKw (k : Keyword) : ParserM Bool := do
  if ← isKw k then let _ ← advance; return true else return false

def expectPunct (p : Punct) : ParserM Unit := do
  unless ← acceptPunct p do failHere s!"expected '{p.spelling}'"

def expectKw (k : Keyword) : ParserM Unit := do
  unless ← acceptKw k do failHere s!"expected '{k.spelling}'"

def expectIdent : ParserM String := do
  match (← peek).kind with
  | .ident n => let _ ← advance; return n
  | _ => failHere "expected identifier"

def isEof : ParserM Bool := do
  match (← peek).kind with
  | .eof => return true
  | _ => return false

/-! ### Typedef-name tracking (§6.7.8): needed to disambiguate `T * x;` etc. -/

def pushScope : ParserM Unit := modify fun s => { s with scopes := {} :: s.scopes }

def popScope : ParserM Unit := modify fun s =>
  match s.scopes with
  | _ :: rest@(_ :: _) => { s with scopes := rest }
  | _ => s

/-- Declare `name` in the innermost scope as a typedef name (`isTypedef = true`) or as an ordinary
    identifier (`false`, hides an outer typedef of the same name). -/
def declareName (name : String) (isTypedef : Bool) : ParserM Unit := modify fun s =>
  match s.scopes with
  | sc :: rest => { s with scopes := sc.insert name isTypedef :: rest }
  | [] => { s with scopes := [({} : Scope).insert name isTypedef] }

def isTypedefName (name : String) : ParserM Bool := do
  let s ← get
  for sc in s.scopes do
    match sc.get? name with
    | some b => return b
    | none => pure ()
  return name == "__builtin_va_list"

/-! ### Phase 2: dialect queries and diagnostics (docs/PHASE2.md §Diagnostics) -/

def getOpts : ParserM LangOpts := return (← get).opts

/-- Record a diagnostic without failing. -/
def report (d : Diag) : ParserM Unit := modify fun s => { s with diags := s.diags.push d }

/-- Warning `flag` (filtered by `-W…` options) at `loc`. -/
def warnAt (flag : String) (loc : SrcLoc) (msg : String) : ParserM Unit := do
  if let some d := (← getOpts).warn.diag? flag loc msg then report d

/-- ISO-conformance diagnostic at `loc` (`-pedantic` warning / `-pedantic-errors` error / silent),
    e.g. `pedanticAt loc "ISO C11 does not support '[[]]' attributes"` with `-std=c11`. -/
def pedanticAt (loc : SrcLoc) (msg : String) : ParserM Unit := do
  if let some d := (← getOpts).warn.pedantic? loc msg then report d

/-- Index just past the end of the construct starting at `start`: skips balanced `()`/`[]`/`{}` and
    stops after a `;` at depth 0, after the `}` that closes a brace group opened in the construct, or
    before a `}` that closes an enclosing construct. Always advances at least one token (never past
    `eof`). Used for error recovery. -/
partial def syncPoint (toks : Array Token) (start : Nat) : Nat :=
  let rec go (i : Nat) (depth : Nat) : Nat :=
    match (toks.getD i { kind := .eof }).kind with
    | .eof => i
    | .punct .lbrace | .punct .lparen | .punct .lbracket => go (i + 1) (depth + 1)
    | .punct .rbrace =>
      -- a `}` at depth 0 closes an enclosing construct: stop before it
      if depth == 0 then i else if depth == 1 then i + 1 else go (i + 1) (depth - 1)
    | .punct .rparen | .punct .rbracket => go (i + 1) (if depth == 0 then 0 else depth - 1)
    | .punct .semi => if depth == 0 then i + 1 else go (i + 1) depth
    | _ => go (i + 1) depth
  let r := go start 0
  if r ≤ start then min (start + 1) (toks.size - 1) else r

/-- Run `p`; if it fails, record the error, skip to the next synchronisation point after the
    position where `p` started (see `syncPoint`), restore the scope depth and return `fallback`. -/
def recoverTo {α : Type} (p : ParserM α) (fallback : α) : ParserM α := fun s =>
  match p s with
  | .ok r => .ok r
  | .error e =>
    let pos := syncPoint s.toks s.pos
    .ok (fallback, { s with pos := pos, diags := s.diags.push e })

/-- Save/restore position for bounded backtracking. -/
def mark : ParserM Nat := return (← get).pos
def reset (p : Nat) : ParserM Unit := modify fun s => { s with pos := p }

/-- Mutual-recursion hooks. Each field parses one grammar category; calling a hook consumes one unit
    of nesting fuel (see `Parse.Main.mkHooks`). -/
structure Hooks where
  /-- expression (§6.5.18, includes comma operator) -/
  expr : ParserM Expr
  /-- assignment-expression (§6.5.17) -/
  assignExpr : ParserM Expr
  /-- conditional-expression = constant-expression (§6.6) -/
  condExpr : ParserM Expr
  /-- type-name (§6.7.7) -/
  typeName : ParserM TypeName
  /-- initializer (§6.7.10) -/
  initializer : ParserM Initializer
  /-- Does the current token begin a type-name / declaration specifier? (keywords, typedef names,
      `typeof`, `_BitInt`, `_Atomic(`, attributes ...) -/
  startsTypeName : ParserM Bool
  /-- declaration (§6.7) including static_assert and attribute declarations; consumes the `;` -/
  declaration : ParserM Decl
  /-- statement (§6.8) -/
  statement : ParserM Stmt
  /-- compound-statement `{ ... }` (§6.8.3) -/
  compound : ParserM Stmt
  /-- attribute-specifier-sequence (§6.7.13), possibly empty -/
  attributes : ParserM (List Attr)

def Hooks.exhausted : Hooks :=
  let f {α : Type} : ParserM α := failHere "nesting too deep"
  { expr := f, assignExpr := f, condExpr := f, typeName := f, initializer := f,
    startsTypeName := f, declaration := f, statement := f, compound := f, attributes := f }

end C23.Parse
