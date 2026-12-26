/-
  C23.Sema.Env — LOCKED shared contract of the semantic-analysis tasks (Leader-owned).
  Sema state (scopes, tags, globals, current function), the `SemaM` monad, shared helpers for
  building typed expressions, and `SemaHooks` that break the mutual recursion between the Sema
  files owned by different tasks. `Sema.Main` ties the knot.
-/
import C23.Core.AST
import C23.Core.TAST
import C23.Core.LangOpts
import Std.Data.HashMap
import Std.Data.HashSet

namespace C23.Sema
open C23.TAST

inductive Linkage where
  | none | internal | external
  deriving Repr, BEq, Inhabited, DecidableEq

/-- What an ordinary identifier denotes in a scope (§6.2.3). -/
inductive Entity where
  | local (id : Nat) (ty : QType)
  /-- Object or function with static storage; `name` is the assembler symbol. -/
  | global (name : String) (ty : QType) (linkage : Linkage)
  | enumConst (value : Int) (ty : QType)
  | typedef (ty : QType)
  /-- `constexpr` object: its value is known at compile time (also has storage `sym`). -/
  | constexprObj (sym : SymRef) (ty : QType) (value : TExpr)
  deriving Repr, BEq, Inhabited

abbrev OrdScope := Std.HashMap String Entity
abbrev TagScope := Std.HashMap String TagId

/-- Per-function context while checking a function body. -/
structure FuncCtx where
  name : String
  retTy : QType
  variadic : Bool := false
  locals : Array LocalVar := #[]
  /-- Labels defined / referenced by goto (checked at the end of the body). -/
  labelsDefined : List String := []
  labelsUsed : List (String × SrcLoc) := []
  /-- Nesting of breakable / continuable constructs. -/
  loopDepth : Nat := 0
  switchDepth : Nat := 0
  /-- Case values of the innermost switch (with its promoted controlling type). -/
  switchCases : List (List Int) := []
  switchHasDefault : List Bool := []
  switchTypes : List QType := []
  deriving Inhabited

structure SemaState where
  tags : TagTable := TagTable.initial
  /-- Innermost scope first; last = file scope. -/
  ordScopes : List OrdScope := [{}]
  tagScopes : List TagScope := [{}]
  /-- Static-storage objects defined so far (file scope, block-scope statics, literals). -/
  globals : Array TGlobal := #[]
  /-- File-scope symbols declared so far: name → (type, linkage, defined?, tentative?) -/
  fileSyms : Std.HashMap String (QType × Linkage × Bool × Bool) := {}
  funcs : Array TFunction := #[]
  fn : Option FuncCtx := none
  /-- Counter for unique internal names (string literals `.Lstr.N`, block statics `name.N`, ...). -/
  uniq : Nat := 0
  warnings : Array Diag := #[]
  /-- External symbols referenced (functions/objects used but maybe not defined in this TU). -/
  referenced : Std.HashSet String := {}
  -- Phase 2 (docs/PHASE2.md).
  /-- dialect / diagnostic options -/
  opts : LangOpts := {}
  /-- Errors recovered from by `recover` (each makes the compilation fail; reported in order with
      the warnings). -/
  errors : Array Diag := #[]
  /-- File-scope basic asm blocks (`ExternalDecl.asm`), in order. -/
  toplevelAsm : Array String := #[]
  /-- Undefined weak references, `format` attributes and aliases collected from declarations. -/
  weakRefs : Array String := #[]
  formats : Array FormatAttr := #[]
  aliases : Array (String × String) := #[]
  /-- ELEC-500 MAN120 (L3-DBG3-TYPEDEF): typedefs declared so far and the typedef names of struct/union
      members, copied into `TUnit.typedefs` / `TUnit.memberTyNames` (debug information only). -/
  typedefs : Array (String × QType) := #[]
  memberTyNames : Array (TagId × List (Option String)) := #[]
  deriving Inhabited

abbrev SemaM := StateT SemaState (Except Diag)

def semaFail {α : Type} (loc : SrcLoc) (msg : String) : SemaM α :=
  throw { loc := loc, msg := msg }

def warn (loc : SrcLoc) (msg : String) : SemaM Unit :=
  modify fun s => { s with warnings := s.warnings.push { loc := loc, severity := .warning, msg := msg } }

/-! ### Phase 2: options, warnings, pedantic diagnostics, error recovery (docs/PHASE2.md §Diagnostics) -/

def getOpts : SemaM LangOpts := return (← get).opts

/-- Record an already-built diagnostic (warning or recovered error) in source order. -/
def reportDiag (d : Diag) : SemaM Unit :=
  modify fun s => { s with warnings := s.warnings.push d }

/-- Warning controlled by `-W<flag>` (see `C23.warnTable`); silently dropped when disabled. With
    `-Werror` it is reported as an error (and the compilation fails). -/
def warnFlag (flag : String) (loc : SrcLoc) (msg : String) : SemaM Unit := do
  if let some d := (← getOpts).warn.diag? flag loc msg then reportDiag d

/-- ISO-conformance diagnostic (`-pedantic` / `-pedantic-errors`), e.g. a C23-only construct used
    with `-std=c11`. -/
def pedWarn (loc : SrcLoc) (msg : String) : SemaM Unit := do
  if let some d := (← getOpts).warn.pedantic? loc msg then reportDiag d

/-- Record an error and continue (the compilation still fails). -/
def recordError (d : Diag) : SemaM Unit :=
  modify fun s => { s with warnings := s.warnings.push d, errors := s.errors.push d }

/-- Run `x`; if it fails, discard its state changes, record the error and return `fallback`.
    Used at external-declaration level (Sema.Main) and per block item (Sema.Stmt) so that one
    compilation reports several independent errors. -/
def recover {α : Type} (x : SemaM α) (fallback : α) : SemaM α := fun s =>
  match x s with
  | .ok r => .ok r
  | .error e => .ok (fallback, { s with warnings := s.warnings.push e, errors := s.errors.push e })

def freshName (pfx : String) : SemaM String := do
  let s ← get
  set { s with uniq := s.uniq + 1 }
  return s!"{pfx}.{s.uniq}"

/-! ### Scopes -/

def pushScope : SemaM Unit := modify fun s =>
  { s with ordScopes := {} :: s.ordScopes, tagScopes := {} :: s.tagScopes }

def popScope : SemaM Unit := modify fun s =>
  { s with ordScopes := s.ordScopes.drop 1, tagScopes := s.tagScopes.drop 1 }

def atFileScope : SemaM Bool := return (← get).ordScopes.length ≤ 1

def lookupOrd (name : String) : SemaM (Option Entity) := do
  for sc in (← get).ordScopes do
    if let some e := sc.get? name then return some e
  return none

/-- Is `name` declared in the innermost scope? -/
def lookupOrdCurrent (name : String) : SemaM (Option Entity) := do
  match (← get).ordScopes with
  | sc :: _ => return sc.get? name
  | [] => return none

def declareOrd (name : String) (e : Entity) : SemaM Unit := modify fun s =>
  match s.ordScopes with
  | sc :: rest => { s with ordScopes := sc.insert name e :: rest }
  | [] => { s with ordScopes := [({} : OrdScope).insert name e] }

def lookupTag (name : String) : SemaM (Option TagId) := do
  for sc in (← get).tagScopes do
    if let some e := sc.get? name then return some e
  return none

def lookupTagCurrent (name : String) : SemaM (Option TagId) := do
  match (← get).tagScopes with
  | sc :: _ => return sc.get? name
  | [] => return none

def declareTag (name : String) (id : TagId) : SemaM Unit := modify fun s =>
  match s.tagScopes with
  | sc :: rest => { s with tagScopes := sc.insert name id :: rest }
  | [] => { s with tagScopes := [({} : TagScope).insert name id] }

def addTag (ti : TagInfo) : SemaM TagId := do
  let s ← get
  set { s with tags := s.tags.push ti }
  return s.tags.size

def getTag (id : TagId) : SemaM TagInfo := do
  match (← get).tags[id]? with
  | some t => return t
  | none => semaFail {} s!"internal: bad tag id {id}"

def setTag (id : TagId) (ti : TagInfo) : SemaM Unit := modify fun s =>
  { s with tags := s.tags.set! id ti }

/-! ### Function context -/

def getFn (loc : SrcLoc) : SemaM FuncCtx := do
  match (← get).fn with
  | some f => return f
  | none => semaFail loc "not inside a function"

def modifyFn (f : FuncCtx → FuncCtx) : SemaM Unit := modify fun s =>
  { s with fn := s.fn.map f }

/-- Create a new local object in the current function and return its id. -/
def newLocal (v : LocalVar) : SemaM Nat := do
  let f ← getFn v.loc
  modifyFn fun f => { f with locals := f.locals.push v }
  return f.locals.size

def addGlobal (g : TGlobal) : SemaM Unit := modify fun s => { s with globals := s.globals.push g }

def noteReferenced (name : String) : SemaM Unit := modify fun s =>
  { s with referenced := s.referenced.insert name }

/-! ### Typed-expression helpers shared by all Sema files -/

def mkExpr (k : TExprKind) (ty : QType) (loc : SrcLoc) : TExpr := .mk k ty loc

def intConstOf (v : Int) (k : IntKind := .int) (loc : SrcLoc := {}) : TExpr :=
  .mk (.intConst v) (CType.int k).q loc

/-- Is the typed expression an lvalue (§6.3.2.1)? -/
partial def _root_.C23.TAST.TExpr.isLvalue (e : TExpr) : Bool :=
  match e.kind with
  | .var _ | .strLit _ | .deref _ | .compoundLit _ _ => true
  | .member b _ _ => b.isLvalue
  | _ => false

def mkCast (k : CastKind) (e : TExpr) (to : QType) : TExpr := .mk (.cast k e) to e.loc

/-- Lvalue conversion, array-to-pointer and function-to-pointer decay (§6.3.2.1).
    Applies to every expression used for its value. Non-lvalues are returned unchanged
    (except arrays/functions, which always decay). -/
def rvalueOf (e : TExpr) : TExpr :=
  match e.ty.ty with
  | .array elem _ => mkCast .arrayDecay e (CType.pointer elem).q
  | .func .. => mkCast .funcDecay e (CType.pointer e.ty).q
  | _ => if e.isLvalue then mkCast .lvalueToRvalue e e.ty.unqual else e

/-- Mutual-recursion hooks for Sema (see Sema.Main.mkHooks). -/
structure SemaHooks where
  /-- Check an expression; result is NOT lvalue-converted (callers needing a value use `rvalue`). -/
  expr : AST.Expr → SemaM TExpr
  /-- Check an expression used for its value: `rvalueOf (← expr e)`. -/
  rvalue : AST.Expr → SemaM TExpr
  /-- Integer constant expression (§6.6) → value. -/
  constInt : AST.Expr → SemaM Int
  /-- Resolve a type name (§6.7.7). -/
  typeName : AST.TypeName → SemaM QType
  /-- Binary operator on already-converted rvalue operands (usual arithmetic conversions etc.). -/
  binary : AST.BinaryOp → TExpr → TExpr → SrcLoc → SemaM TExpr
  /-- Implicit conversion "as if by assignment" (§6.5.17.2) of an rvalue to type `to`
      (used for assignment, initialisation, arguments, return). -/
  convertAssign : TExpr → QType → SrcLoc → SemaM TExpr
  /-- Explicit cast `(T)e` on an rvalue (§6.5.5). -/
  convertCast : TExpr → QType → SrcLoc → SemaM TExpr
  /-- Declaration at block or file scope. At block scope returns statements to execute
      (`declLocal` with initializers); at file scope registers globals and returns []. -/
  declaration : AST.Decl → SemaM (List TStmt)
  /-- Initializer for an automatic object of type `ty`; returns the (possibly completed) type. -/
  localInit : QType → AST.Initializer → SemaM (QType × TInit)
  /-- Initializer for a static-storage object; returns completed type and exact data. -/
  staticInit : QType → AST.Initializer → SemaM (QType × List DataItem)
  /-- Statement (§6.8). -/
  stmt : AST.Stmt → SemaM TStmt

def SemaHooks.exhausted : SemaHooks :=
  let f {α : Type} : SemaM α := semaFail {} "nesting too deep"
  { expr := fun _ => f, rvalue := fun _ => f, constInt := fun _ => f, typeName := fun _ => f,
    binary := fun _ _ _ _ => f, convertAssign := fun _ _ _ => f, convertCast := fun _ _ _ => f,
    declaration := fun _ => f, localInit := fun _ _ => f, staticInit := fun _ _ => f, stmt := fun _ => f }

end C23.Sema
