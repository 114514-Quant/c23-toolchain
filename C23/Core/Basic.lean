/-
  C23.Core.Basic — LOCKED CORE CONTRACT (Leader-owned, hash-locked).
  Source locations, diagnostics and the shared result type used by every stage.
-/
namespace C23

/-- A position in a source file (1-based line and column; 0 = unknown). -/
structure SrcLoc where
  file : String := ""
  line : Nat := 0
  col  : Nat := 0
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

def SrcLoc.render (l : SrcLoc) : String :=
  s!"{l.file}:{l.line}:{l.col}"

instance : ToString SrcLoc := ⟨SrcLoc.render⟩

inductive Severity where
  | error
  | warning
  | note
  deriving Repr, BEq, Inhabited, DecidableEq

def Severity.render : Severity → String
  | .error => "error"
  | .warning => "warning"
  | .note => "note"

/-- A diagnostic. Rendered as `file:line:col: error: message` (GCC style).
    `flag` (phase 2) names the warning option that controls the diagnostic, without the `-W`
    prefix (e.g. `some "unused-variable"`, `some "pedantic"`); it is rendered GCC-style as a
    trailing ` [-Wunused-variable]` (or ` [-Werror=unused-variable]` when `-Werror` promoted it). -/
structure Diag where
  loc : SrcLoc := {}
  severity : Severity := .error
  msg : String
  flag : Option String := none
  /-- Set when a warning was turned into an error by `-Werror` / `-Werror=flag` / `-pedantic-errors`. -/
  promoted : Bool := false
  deriving Repr, BEq, Inhabited

def Diag.render (d : Diag) : String :=
  let suffix := match d.flag with
    | some f => if d.promoted then s!" [-Werror={f}]" else s!" [-W{f}]"
    | none => ""
  s!"{d.loc.render}: {d.severity.render}: {d.msg}{suffix}"

def Diag.isError (d : Diag) : Bool := d.severity == .error

instance : ToString Diag := ⟨Diag.render⟩

/-- Result type of every pure compiler stage. -/
abbrev CResult (α : Type) := Except Diag α

/-- Fail with an error diagnostic at `loc`. -/
def failAt {α : Type} (loc : SrcLoc) (msg : String) : CResult α :=
  .error { loc := loc, msg := msg }

/-- Fail with an error diagnostic without location. -/
def fail {α : Type} (msg : String) : CResult α :=
  .error { msg := msg }

/-- Marker used by not-yet-implemented stubs. Grep for `notImplemented` to find work. -/
def notImplemented {α : Type} (what : String) : CResult α :=
  .error { msg := s!"not implemented: {what}" }

/-- Shared byte-level data item used by static initializers, IR globals and the assembler.
    `addr sym addend size` emits the absolute address `sym + addend` in `size` (4 or 8) bytes. -/
inductive DataItem where
  | bytes (b : Array UInt8)
  | zero (n : Nat)
  | addr (sym : String) (addend : Int) (size : Nat)
  deriving Repr, BEq, Inhabited

def DataItem.size : DataItem → Nat
  | .bytes b => b.size
  | .zero n => n
  | .addr _ _ s => s

def DataItem.totalSize (ds : List DataItem) : Nat :=
  ds.foldl (fun acc d => acc + d.size) 0

end C23
