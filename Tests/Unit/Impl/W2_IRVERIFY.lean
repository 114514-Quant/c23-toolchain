/-
  Tests.Unit.Impl.W2_IRVERIFY — implementer-owned unit tests of task W2-IRVERIFY (group "impl-w2-irverify").
  Add focused tests for your own code here (test-driven). Every case must pass.
-/
import C23
import C23.Test.Unit

namespace Tests.Unit.Impl.W2_IRVERIFY
open C23 C23.IR C23.Test

/-! ### Helpers -/

def cI (v : Int) : Val := .imm v
def cR (n : Nat) : Val := .reg n
def cG (s : String) : Val := .global s 0
def cS (n : Nat) : Val := .slot n 0

def blk (l : Label) (is : List Inst) (t : Term) : Block :=
  { label := l, insts := is.toArray, term := t }

def mkf (ps : List Param) (rt : RetKind) (bs : List Block) (nv : Nat)
    (sl : Array Slot := #[]) (variadic : Bool := false) : Func :=
  { name := "main", params := ps, ret := rt, variadic := variadic,
    blocks := bs.toArray, slots := sl, numVRegs := nv }

def mkMod (f : Func) (gs : Array Global := #[]) (es : List String := []) : Module :=
  { globals := gs, funcs := #[f], externs := es }

def vres (r : CResult Unit) : String :=
  match r with | .ok _ => "ok" | .error _ => "error"

def vac (name : String) (m : Module) (f : Func) : Case :=
  eqStr name (fun _ => vres (verifyFunc m f)) "ok"

def vrej (name : String) (m : Module) (f : Func) : Case :=
  eqStr name (fun _ => vres (verifyFunc m f)) "error"

/-! ### accept cases -/

/-- void function: empty block, `ret none` -/
def aVoid : Func := mkf [] .void [blk 0 [] (.ret none)] 0

/-- i32 param returned directly -/
def aParam : Func := mkf [.scalar 0 .i32] (.scalar .i32) [blk 0 [] (.ret (some (cR 0)))] 1

/-- binop defines dst, returned -/
def aBin : Func :=
  mkf [] (.scalar .i32) [blk 0 [.bin 0 .add .i32 (cI 1) (cI 2)] (.ret (some (cR 0)))] 1

/-- br with both targets present -/
def aBr : Func :=
  mkf [] .void
    [blk 0 [.bin 0 .add .i32 (cI 1) (cI 2)] (.br (cR 0) 1 2),
     blk 1 [] (.ret none), blk 2 [] (.ret none)] 3

/-- store/load through slot 0 -/
def aSlot : Func :=
  mkf [] .void [blk 0 [.store .i32 (cS 0) (cI 7), .load 0 .i32 (cS 0)] (.ret none)] 1
    #[{ size := 4, align := 4 }]

/-- call to an extern symbol -/
def aCall : Func := mkf [] .void [blk 0 [.call .none (cG "ext") [] false 0] (.ret none)] 0

/-- variadic function using vaStart/vaArg through a slot -/
def aVa : Func :=
  mkf [] .void [blk 0 [.vaStart (cS 0), .vaArg 1 .i32 (cS 0)] (.ret none)] 2
    #[{ size := 16, align := 8 }] (variadic := true)

/-- switch with all targets present -/
def aSwitch : Func :=
  mkf [] .void
    [blk 0 [.bin 0 .add .i32 (cI 1) (cI 2)] (.switch (cR 0) .i32 [(1, 1), (2, 2)] 3),
     blk 1 [] (.ret none), blk 2 [] (.ret none), blk 3 [] (.ret none)] 4

/-- sext then trunc, result returned as i32 -/
def aConv : Func :=
  mkf [] (.scalar .i32)
    [blk 0 [.conv 0 .sext .i8 .i32 (cI 5), .conv 1 .trunc .i32 .i8 (cR 0)]
      (.ret (some (cR 0)))] 2

/-- store through a global address -/
def aGlob : Func := mkf [] .void [blk 0 [.store .i32 (cG "g") (cI 7)] (.ret none)] 0

/-- loop whose blocks are stored in an order unrelated to their label values and whose back
    edge leaves the loop through the entry: regression for the verifier treating labels as
    block indices when computing predecessors -/
def aShuffledLoop : Func :=
  mkf [] (.scalar .i32)
    [blk 5 [.copy 0 .i32 (cI 1)] (.jmp 2),
     blk 2 [.bin 1 .add .i32 (cR 0) (cI 1)] (.br (cR 1) 7 5),
     blk 7 [] (.ret (some (cR 1)))] 2

/-! ### reject cases -/

/-- use of a never-defined vreg -/
def xUndef : Func := mkf [] .void [blk 0 [] (.ret (some (cR 0)))] 1

/-- vreg index out of range -/
def xOob : Func := mkf [] .void [blk 0 [] (.ret (some (cR 5)))] 1

/-- branch target missing -/
def xJmp : Func := mkf [] .void [blk 0 [] (.jmp 9)] 0

/-- duplicate labels -/
def xDup : Func := mkf [] .void [blk 0 [] (.ret none), blk 0 [] (.ret none)] 0

/-- vaStart in a non-variadic function -/
def xVa : Func :=
  mkf [] .void [blk 0 [.vaStart (cS 0)] (.ret none)] 0 #[{ size := 16, align := 8 }]

/-- slot index out of range -/
def xSlot : Func := mkf [] .void [blk 0 [.store .i32 (cS 3) (cI 1)] (.ret none)] 0

/-- vreg defined as i64 but returned as i32 -/
def xType : Func :=
  mkf [] (.scalar .i32) [blk 0 [.bin 0 .add .i64 (cI 1) (cI 2)] (.ret (some (cR 0)))] 1

/-- vreg defined on only one arm of a diamond, used after the join: defined on some paths
    but not on every path -/
def xSomePath : Func :=
  mkf [] .void
    [blk 0 [.bin 0 .add .i32 (cI 1) (cI 2)] (.br (cR 0) 1 2),
     blk 1 [.copy 1 .i32 (cI 5)] (.jmp 3),
     blk 2 [] (.jmp 3),
     blk 3 [] (.ret (some (cR 1)))] 2

/-! ### Cases -/

def group : Group := { name := "impl-w2-irverify", cases := cases }
where
  cases : List Case :=
    [vac "accept: void ret" (mkMod aVoid) aVoid,
     vac "accept: param ret" (mkMod aParam) aParam,
     vac "accept: binop def" (mkMod aBin) aBin,
     vac "accept: br targets" (mkMod aBr) aBr,
     vac "accept: slot access" (mkMod aSlot) aSlot,
     vac "accept: extern call" (mkMod aCall (es := ["ext"])) aCall,
     vac "accept: variadic va" (mkMod aVa) aVa,
     vac "accept: switch" (mkMod aSwitch) aSwitch,
     vac "accept: conv chain" (mkMod aConv) aConv,
     vac "accept: global store" (mkMod aGlob #[{ name := "g", size := 8, align := 8, init := none }]) aGlob,
     vrej "reject: undefined vreg" (mkMod xUndef) xUndef,
     vrej "reject: vreg out of range" (mkMod xOob) xOob,
     vrej "reject: duplicate labels" (mkMod xDup) xDup,
     vrej "reject: missing target" (mkMod xJmp) xJmp,
     vrej "reject: vaStart non-variadic" (mkMod xVa) xVa,
     vrej "reject: slot out of range" (mkMod xSlot) xSlot,
     vrej "reject: type mismatch" (mkMod xType) xType,
     vac "accept: shuffled-label loop" (mkMod aShuffledLoop) aShuffledLoop,
     vrej "reject: def on some paths only" (mkMod xSomePath) xSomePath]

end Tests.Unit.Impl.W2_IRVERIFY
