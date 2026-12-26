/-
  C23.IR.LowerMonad — LOCKED shared contract of the IR-lowering tasks (Leader-owned).
  Builder state for one function, block/vreg/slot allocation, scalar type mapping, aggregate layout
  info for the ABI, and `LowerHooks` tying LowerExpr / LowerStmt / Builtins together.
-/
import C23.Core.TAST
import C23.Core.LangOpts
import Std.Data.HashSet
import C23.Core.IR
import Std.Data.HashMap

namespace C23.IR
open C23.TAST

/-- IR scalar type of a C object type (`none` for aggregates/void/functions/arrays). -/
def irTyOf (tags : TagTable) : CType → Option Ty
  | .int k => if k.isWideBitInt then none   -- BW1 (FIX-P2-MAN68): wide `_BitInt` = limb aggregate
              else some (match k.size with | 1 => .i8 | 2 => .i16 | 4 => .i32 | _ => .i64)
  | .float .float => some .f32
  | .float .double => some .f64
  | .float .longDouble => some .f80
  -- FIX-P2-MAN99: `_Decimal32` / `_Decimal64` values are bit patterns kept in SSE-class registers;
  -- only bit-preserving moves may be applied to them (arithmetic goes through `__c23_bid*`).
  | .decimal .d32 => some .f32
  | .decimal .d64 => some .f64
  | .pointer _ | .nullptrT => some .i64
  | .enum id => (tags[id]?.bind (·.enumUnderlying)).map (fun k => match k.size with | 1 => .i8 | 2 => .i16 | 4 => .i32 | _ => .i64)
  | _ => none

/-- Scalar leaves of an object type at byte offsets (for System V classification). Bit-fields are
    reported as their storage unit. Arrays are expanded. -/
partial def scalarLeaves (tags : TagTable) (t : CType) (base : Nat) : List (Nat × Ty) :=
  match irTyOf tags t with
  | some ty => [(base, ty)]
  | none =>
    match t with
    | .int k => if k.isWideBitInt then (List.range k.limbs).map (fun i => (base + 8 * i, Ty.i64)) else []
    | .decimal .d128 => [(base, Ty.f64), (base + 8, Ty.f64)]
    | .array e (.known n) =>
      let sz := (e.ty.sizeOf? tags).getD 0
      (List.range n).foldl (fun acc i => acc ++ scalarLeaves tags e.ty (base + i * sz)) []
    | .struct id | .union id =>
      match tags[id]? with
      | some ti => ti.members.foldl (fun acc m =>
          match m.bitField with
          | some bf => acc ++ (match irTyOf tags m.ty.ty with | some ty => [(base + bf.storageOffset, ty)] | none => [])
          | none => acc ++ scalarLeaves tags m.ty.ty (base + m.offset)) []
      | none => []
    | _ => []

def aggInfoOf (tags : TagTable) (t : CType) : AggInfo :=
  { size := (t.sizeOf? tags).getD 0, align := (t.alignOf? tags).getD 1, scalars := scalarLeaves tags t 0,
    sse128 := t == .decimal .d128 }

structure LState where
  tags : TagTable
  /-- Function under construction. -/
  fnName : String := ""
  blocks : Array Block := #[]
  curLabel : Label := 0
  curInsts : Array Inst := #[]
  nextLabel : Nat := 1
  nextVReg : Nat := 0
  slots : Array Slot := #[]
  /-- local id → stack slot (non-VLA locals) -/
  localSlot : Std.HashMap Nat Nat := {}
  /-- local id → vreg holding the address (VLA locals) -/
  localAddr : Std.HashMap Nat VReg := {}
  locals : Array LocalVar := #[]
  retKind : RetKind := .void
  breakTargets : List Label := []
  continueTargets : List Label := []
  /-- user label name → IR label -/
  labelMap : Std.HashMap String Label := {}
  /-- Stack of enclosing switches: case value → label (filled while lowering the body), default label. -/
  switchCases : List (Array (Int × Label)) := []
  switchDefault : List (Option Label) := []
  /-- Additional static objects created during lowering (e.g. constant pools). -/
  extraGlobals : Array Global := #[]
  uniq : Nat := 0
  -- Phase 2.
  /-- names of thread-local globals (their address is `Inst.tlsAddr`, not `Val.global`) -/
  tlsGlobals : Std.HashSet String := {}
  /-- dialect / optimisation / debug options -/
  opts : LangOpts := {}
  deriving Inhabited

abbrev LowerM := StateT LState (Except Diag)

def lowerFail {α : Type} (loc : SrcLoc) (msg : String) : LowerM α := throw { loc := loc, msg := msg }

def freshVReg : LowerM VReg := do
  let s ← get; set { s with nextVReg := s.nextVReg + 1 }; return s.nextVReg

def freshLabel : LowerM Label := do
  let s ← get; set { s with nextLabel := s.nextLabel + 1 }; return s.nextLabel

def emit (i : Inst) : LowerM Unit := modify fun s => { s with curInsts := s.curInsts.push i }

/-- Close the current block with `t` and continue in a fresh (unreachable unless targeted) block. -/
def terminate (t : Term) : LowerM Unit := do
  let s ← get
  let nl := s.nextLabel
  set { s with blocks := s.blocks.push { label := s.curLabel, insts := s.curInsts, term := t },
               curLabel := nl, curInsts := #[], nextLabel := nl + 1 }

/-- Start block `l`: the current block falls through to it. -/
def startBlock (l : Label) : LowerM Unit := do
  let s ← get
  set { s with blocks := s.blocks.push { label := s.curLabel, insts := s.curInsts, term := .jmp l },
               curLabel := l, curInsts := #[] }

def newSlot (size align : Nat) : LowerM Nat := do
  let s ← get
  set { s with slots := s.slots.push { size := max size 1, align := max align 1 } }
  return s.slots.size

def getTags : LowerM TagTable := return (← get).tags

def tyOf (loc : SrcLoc) (t : QType) : LowerM Ty := do
  match irTyOf (← getTags) t.ty with
  | some ty => return ty
  | none => lowerFail loc s!"internal: expected scalar type"

def freshName (pfx : String) : LowerM String := do
  let s ← get; set { s with uniq := s.uniq + 1 }; return s!".L{pfx}.{s.fnName}.{s.uniq}"

/-- Mutual-recursion hooks for lowering. -/
structure LowerHooks where
  /-- Value of a scalar rvalue expression (void expressions return `imm 0`). -/
  expr : TExpr → LowerM Val
  /-- Address of an lvalue (or of a temporary holding an aggregate rvalue). -/
  addr : TExpr → LowerM Val
  /-- Branch to `t` if the scalar condition is nonzero else `f`. -/
  cond : TExpr → Label → Label → LowerM Unit
  stmt : TStmt → LowerM Unit
  /-- Initialise the object at address `dst` of type `ty`. -/
  init : Val → QType → TInit → LowerM Unit
  builtin : Builtin → List TExpr → QType → SrcLoc → LowerM Val

def LowerHooks.exhausted : LowerHooks :=
  let f {α : Type} : LowerM α := lowerFail {} "nesting too deep"
  { expr := fun _ => f, addr := fun _ => f, cond := fun _ _ _ => f, stmt := fun _ => f,
    init := fun _ _ _ => f, builtin := fun _ _ _ _ => f }

end C23.IR
