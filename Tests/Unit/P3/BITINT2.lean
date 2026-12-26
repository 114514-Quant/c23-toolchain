/-
  Tests.Unit.P3.BITINT2 — unit tests of task PH3-BITINT-W2 (wide _BitInt ABI & interop)
  (group "p3-bitint2", ELEC-500 U2/BW2): System V AMD64 classification and placement of
  wide `_BitInt(N)` values (65..128 bits travel as two INTEGER eightbytes, > 128 bits is
  MEMORY), the 1-GP-left fallback to the stack, and MEMORY-class (sret) return detection.
-/
import C23
import C23.Test.Unit

namespace Tests.Unit.P3.BITINT2
open C23 C23.IR C23.CG C23.Test

/-! ### Helpers -/

private def test (name : String) (b : Bool) : Case :=
  check name (fun _ => b) "assertion failed"

/-- Single-block, no-parameter function `t` with the given return kind. -/
def fnRet (ret : IR.RetKind) : IR.Func :=
  { name := "t", params := [], ret := ret,
    blocks := #[{ label := 0, insts := #[], term := .ret none }],
    slots := #[], numVRegs := 8 }

/-! ### Fixtures: aggregates containing wide `_BitInt` leaves -/

/-- `struct { _BitInt(65); _BitInt(65) }` — 16 bytes, two INTEGER eightbytes. -/
def aggW65W65 : IR.AggInfo := { size := 16, align := 8, scalars := [(0, .i64), (8, .i64)] }
/-- `struct { _BitInt(128); }` — 16 bytes, one wide leaf spanning both eightbytes. -/
def aggW128 : IR.AggInfo := { size := 16, align := 8, scalars := [(0, .i64)] }
/-- `struct { double; _BitInt(65); }` — 16 bytes, SSE then INTEGER. -/
def aggDW65 : IR.AggInfo := { size := 16, align := 8, scalars := [(0, .f64), (8, .i64)] }
/-- `struct { char; _BitInt(96); }` — 24 bytes: MEMORY. -/
def aggCW96 : IR.AggInfo := { size := 24, align := 8, scalars := [(0, .i8), (8, .i64)] }
/-- `struct { _BitInt(256); }` — 32 bytes: MEMORY. -/
def aggW256 : IR.AggInfo := { size := 32, align := 8, scalars := [(0, .i64), (8, .i64), (16, .i64)] }

/-- Exact-list matchers (avoid relying on a `BEq (List Cls)` instance). -/
def isTwoInt : List Cls → Bool
  | [Cls.integer, Cls.integer] => true | _ => false
def isSseInt : List Cls → Bool
  | [Cls.sse, Cls.integer] => true | _ => false
def isMemory : List Cls → Bool
  | [] => true | _ => false

/-! ### The cases -/

def cases : List Case := [
  -- eightbyteCls of aggregates containing wide _BitInt leaves
  test "p3-bitint2: eightbyteCls {w65,w65} = int,int" (isTwoInt (eightbyteCls aggW65W65)),
  test "p3-bitint2: eightbyteCls {w128} = int,int" (isTwoInt (eightbyteCls aggW128)),
  test "p3-bitint2: eightbyteCls {double,w65} = sse,int" (isSseInt (eightbyteCls aggDW65)),
  test "p3-bitint2: eightbyteCls {char,w96} = memory" (isMemory (eightbyteCls aggCW96)),
  test "p3: eightbyteCls {w256} = memory" (isMemory (eightbyteCls aggW256)),

  -- placeArg: a 128-bit _BitInt with both GPs free takes two consecutive GP registers
  test "p3-bitint2: placeArg w128 regs" (
    match placeArg { nGp := 0, nSse := 0, nStk := 0 } [Cls.integer, Cls.integer] 16 8 with
    | (st, .regs rs) => rs == [(false, 0), (false, 1)] && st.nGp == 2
    | (_, _) => false),

  -- placeArg: one GP left -> the whole 128-bit value falls back to the stack (all-or-nothing)
  test "p3-bitint2: placeArg w128 1gp stack" (
    match placeArg { nGp := 5, nSse := 0, nStk := 0 } [Cls.integer, Cls.integer] 16 8 with
    | (st, .stack off) => off == 0 && st.nStk == 16 && st.nGp == 5
    | (_, _) => false),

  -- placeArg: mixed SSE/INTEGER eightbytes take one XMM and one GP
  test "p3-bitint2: placeArg mixed sse+int regs" (
    match placeArg { nGp := 0, nSse := 0, nStk := 0 } [Cls.sse, Cls.integer] 16 8 with
    | (st, .regs rs) => rs == [(true, 0), (false, 0)] && st.nGp == 1 && st.nSse == 1
    | (_, _) => false),

  -- placeArg: a stack-placed 16-byte wide value consumes 16 stack bytes
  test "p3-bitint2: placeArg w128 stack size" (
    match placeArg { nGp := 6, nSse := 0, nStk := 0 } [Cls.integer, Cls.integer] 16 8 with
    | (st, .stack off) => off == 0 && st.nStk == 16
    | (_, _) => false),

  -- retKind of wide _BitInt returns: 65..128 in rax:rdx, 129..65535 through a hidden pointer
  test "p3-bitint2: retIsSret w65 false" (!retIsSret (fnRet (.agg aggW65W65))),
  test "p3-bitint2: retIsSret w128 false" (!retIsSret (fnRet (.agg aggW128))),
  test "p3-bitint2: retIsSret w129 true" (retIsSret (fnRet (.agg { aggW256 with size := 24 }))),
  test "p3-bitint2: retIsSret w256 true" (retIsSret (fnRet (.agg aggW256))),
  test "p3-bitint2: retIsSret w65535 true" (retIsSret (fnRet (.agg { aggW256 with size := 8192 }))),
]

def group : Group := { name := "p3-bitint2", cases := cases }

end Tests.Unit.P3.BITINT2
