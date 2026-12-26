/-
  Tests.Unit.Impl.W2_INTERP — implementer-owned unit tests of task W2-INTERP (group "impl-w2-interp").
  Focused tests for the parts the locked integer-only vectors do not reach: float semantics
  (f32/f64/f80 arithmetic, bitcast, fptosi/sitofp, fptrunc/fpext), alloca, varargs
  (va_arg / va_copy), the syscall shim (read / brk / mmap / munmap / exit, fd-2 writes),
  the step budget, and evalIntBin/Spec agreement.  Expected values are normative per the
  LOCKED semantics header of C23/Core/IR.lean; float bit patterns were computed with
  CPython (struct) as the oracle.
-/
import C23
import C23.Test.Unit

namespace Tests.Unit.Impl.W2_INTERP
open C23 C23.IR C23.Test

/-! ### Constructors (same conventions as the locked Tests/Unit/IR.lean) -/

def im (v : Int) : Val := .imm v
def rg (n : Nat) : Val := .reg n
def fim (b : Nat) : Val := .fimm b
def glob (s : String) : Val := .global s 0
def slotv (s : Nat) : Val := .slot s 0

def blkOf (l : Label) (is : List Inst) (t : Term) : Block :=
  { label := l, insts := is.toArray, term := t }

def fnOf (name : String) (ps : List Param) (rt : RetKind) (bs : List Block)
    (nv : Nat) (sl : List Slot := []) : Func :=
  { name := name, params := ps, ret := rt, blocks := bs.toArray, slots := sl.toArray,
    numVRegs := nv }

def modOf (fs : List Func) (gs : List Global := []) (es : List String := []) : Module :=
  { globals := gs.toArray, funcs := fs.toArray, externs := es }

def gBytes (name : String) (s : String) : Global :=
  { name := name, size := s.length, align := 1,
    init := some [.bytes (s.data.map (fun c => UInt8.ofNat c.toNat)).toArray] }

/-! ### Helpers -/

def resStr : Except String InterpResult → String
  | .ok r => s!"ok exit={r.exitCode} out={reprStr r.stdout}"
  | .error _ => "err"

def interpCase (name : String) (m : Module) (code : Int) (out : String := "") : Case :=
  eqStr name (fun _ => resStr (interpMain m 100000)) s!"ok exit={code} out={reprStr out}"

/-- Like `interpCase` but feeds the interpreter's stdin. -/
def interpCaseIn (name : String) (m : Module) (stdin : String) (code : Int) : Case :=
  eqStr name (fun _ => resStr (interpMain m 100000 stdin)) s!"ok exit={code} out=\"\""

/-- The program must be rejected (undefined behaviour, missing main, …). -/
def interpErrCase (name : String) (m : Module) : Case :=
  check name
    (fun _ => match interpMain m 100000 with | .error _ => true | .ok _ => false)
    "expected the interpreter to report an error"

/-- The program must be rejected for exceeding the step budget at the given fuel. -/
def interpFuelCase (name : String) (m : Module) (fuel : Nat) : Case :=
  check name
    (fun _ => match interpMain m fuel with | .error _ => true | .ok _ => false)
    "expected the interpreter to exhaust the step budget"

/-! ### evalIntBin must agree with the LOCKED Spec on every integer op -/

def specRef (op : BinOp) (ty : Ty) (a b : Int) : Option Int :=
  (Spec.evalIntBin op ty.bits (BitVec.ofInt ty.bits a) (BitVec.ofInt ty.bits b)).map (·.toInt)

def intOps : List BinOp :=
  [.add, .sub, .mul, .sdiv, .udiv, .srem, .urem, .and, .or, .xor, .shl, .lshr, .ashr]
def intTys : List Ty := [.i8, .i16, .i32, .i64]
def intPairs : List (Int × Int) :=
  [(3, 4), (-7, 2), (100, 7), (-1, -1), (2147483647, 1), (-2147483648, -1)]

def agreeAll : Bool := Id.run do
  let mut ok := true
  for op in intOps do
    for ty in intTys do
      for (a, b) in intPairs do
        if evalIntBin op ty a b != specRef op ty a b then ok := false
  return ok

def agreeCase : Case :=
  check "interp: evalIntBin agrees with Spec" (fun _ => agreeAll)
    "evalIntBin disagrees with Spec.evalIntBin"

/-! ### Float semantics -/

/-- f32 1.5 + 2.5 = 4.0; bitcast shows the exact IEEE pattern 0x40800000. -/
def mF32Add : Module := modOf [fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.bin 0 .fadd .f32 (fim 1069547520) (fim 1075838976),
            .conv 1 .bitcast .f32 .i32 (rg 0)]
       (.ret (some (rg 1)))] 2]

/-- f64 2.5 * 4.0 = 10.0 (0x4024000000000000); the high word 0x40240000 survives sdiv 2^32. -/
def mF64Mul : Module := modOf [fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.bin 0 .fmul .f64 (fim 4612811918334230528) (fim 4616189618054758400),
            .conv 1 .bitcast .f64 .i64 (rg 0),
            .bin 2 .sdiv .i64 (rg 1) (im 4294967296),
            .conv 3 .trunc .i64 .i32 (rg 2)]
       (.ret (some (rg 3)))] 4]

/-- fptosi(-3.7) = -3: conversion truncates toward zero, not toward -infinity. -/
def mFptosi : Module := modOf [fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.conv 0 .fptosi .f64 .i64 (fim 13838886114965428634),
            .conv 1 .trunc .i64 .i32 (rg 0)]
       (.ret (some (rg 1)))] 2]

/-- sitofp(5) → f64 5.0 → fptosi back → 5. -/
def mRoundtrip : Module := modOf [fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.conv 0 .sitofp .i32 .f64 (im 5),
            .conv 1 .fptosi .f64 .i64 (rg 0),
            .conv 2 .trunc .i64 .i32 (rg 1)]
       (.ret (some (rg 2)))] 3]

/-- fptrunc(f64 4.0) = f32 4.0 = 0x40800000. -/
def mFptrunc : Module := modOf [fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.conv 0 .fptrunc .f64 .f32 (fim 4616189618054758400),
            .conv 1 .bitcast .f32 .i32 (rg 0)]
       (.ret (some (rg 1)))] 2]

/-- fpext(f32 4.0) = f64 4.0; high word 0x40100000. -/
def mFpext : Module := modOf [fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.conv 0 .fpext .f32 .f64 (fim 1082130432),
            .conv 1 .bitcast .f64 .i64 (rg 0),
            .bin 2 .sdiv .i64 (rg 1) (im 4294967296),
            .conv 3 .trunc .i64 .i32 (rg 2)]
       (.ret (some (rg 3)))] 4]

/-- f80 is approximated as f64: 1.5 + 2.5 = 4.0, fptosi gives 4. -/
def mF80 : Module := modOf [fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.bin 0 .fadd .f80 (fim 4609434218613702656) (fim 4612811918334230528),
            .conv 1 .fptosi .f80 .i64 (rg 0),
            .conv 2 .trunc .i64 .i32 (rg 1)]
       (.ret (some (rg 2)))] 3]

/-! ### alloca -/

/-- Two dynamic allocations must not alias: 111 + 222 = 333. -/
def mAlloca : Module := modOf [fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.alloca 0 (im 16) 8, .alloca 1 (im 16) 8,
            .store .i64 (rg 0) (im 111), .store .i64 (rg 1) (im 222),
            .load 2 .i64 (rg 0), .load 3 .i64 (rg 1),
            .bin 4 .add .i64 (rg 2) (rg 3),
            .conv 5 .trunc .i64 .i32 (rg 4)]
       (.ret (some (rg 5)))] 6]

/-! ### Varargs -/

/-- sum4(10, 20, 30, 40): one named parameter plus three va_arg reads = 100. -/
def fVaSum : Func := { fnOf "sum4" [.scalar 0 .i32] (.scalar .i32)
  [blkOf 0 [.vaStart (slotv 0),
            .vaArg 1 .i32 (slotv 0), .vaArg 2 .i32 (slotv 0), .vaArg 3 .i32 (slotv 0),
            .bin 4 .add .i32 (rg 0) (rg 1), .bin 5 .add .i32 (rg 4) (rg 2),
            .bin 6 .add .i32 (rg 5) (rg 3)]
       (.ret (some (rg 6)))] 7 [{ size := 24, align := 8 }] with
  variadic := true }

def mVaSum : Module := modOf [fVaSum, fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.call (.scalar 0 .i32) (glob "sum4")
             [.scalar .i32 (im 10), .scalar .i32 (im 20),
              .scalar .i32 (im 30), .scalar .i32 (im 40)] true 1]
       (.ret (some (rg 0)))] 1]

/-- va_copy duplicates the cursor: both lists re-read the first vararg, 20 + 20 = 40. -/
def fVaCopy : Func := { fnOf "vc" [.scalar 0 .i32] (.scalar .i32)
  [blkOf 0 [.vaStart (slotv 0), .vaCopy (slotv 1) (slotv 0),
            .vaArg 1 .i32 (slotv 0), .vaArg 2 .i32 (slotv 1),
            .bin 3 .add .i32 (rg 1) (rg 2)]
       (.ret (some (rg 3)))] 4 [{ size := 24, align := 8 }, { size := 24, align := 8 }] with
  variadic := true }

def mVaCopy : Module := modOf [fVaCopy, fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.call (.scalar 0 .i32) (glob "vc")
             [.scalar .i32 (im 10), .scalar .i32 (im 20), .scalar .i32 (im 30)] true 1]
       (.ret (some (rg 0)))] 1]

/-! ### Syscall shim -/

/-- read(0, buf, 2) on stdin "XY" stores 'X' (88) first. -/
def mRead : Module := modOf
  [fnOf "main" [] (.scalar .i32)
    [blkOf 0 [.call (.scalar 0 .i64) (glob "__syscall3")
               [.scalar .i64 (im 0), .scalar .i64 (im 0),
                .scalar .i64 (slotv 0), .scalar .i64 (im 2)] false 0,
              .load 1 .i8 (slotv 0), .conv 2 .zext .i8 .i32 (rg 1)]
         (.ret (some (rg 2)))] 3 [{ size := 8, align := 8 }]]
  [] ["__syscall3"]

/-- brk(0) = 0x40000000; brk(0x40000100) = 0x40000100; the difference is 256. -/
def mBrk : Module := modOf [fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.call (.scalar 0 .i64) (glob "__syscall1")
             [.scalar .i64 (im 12), .scalar .i64 (im 0)] false 0,
            .call (.scalar 1 .i64) (glob "__syscall1")
             [.scalar .i64 (im 12), .scalar .i64 (im 1073742080)] false 0,
            .bin 2 .sub .i64 (rg 1) (rg 0),
            .conv 3 .trunc .i64 .i32 (rg 2)]
       (.ret (some (rg 3)))] 4]
  [] ["__syscall1"]

/-- mmap(0, 4096) = 0x50000000 → /2^28 = 5; munmap returns 0; 5 + 0 = 5. -/
def mMmap : Module := modOf [fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.call (.scalar 0 .i64) (glob "__syscall2")
             [.scalar .i64 (im 9), .scalar .i64 (im 0), .scalar .i64 (im 4096)] false 0,
            .bin 1 .sdiv .i64 (rg 0) (im 268435456),
            .call (.scalar 2 .i64) (glob "__syscall2")
             [.scalar .i64 (im 11), .scalar .i64 (im 1342177280), .scalar .i64 (im 4096)] false 0,
            .bin 3 .add .i64 (rg 1) (rg 2),
            .conv 4 .trunc .i64 .i32 (rg 3)]
       (.ret (some (rg 4)))] 5]
  [] ["__syscall2"]

/-- exit(42) halts the machine; the trailing add/ret never run. -/
def mExit : Module := modOf [fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.call .none (glob "__syscall1") [.scalar .i64 (im 60), .scalar .i64 (im 42)] false 0,
            .bin 0 .add .i32 (im 1) (im 1)]
       (.ret (some (rg 0)))] 1]
  [] ["__syscall1"]

/-- write(2, …) is counted but not recorded: returns 3, stdout stays empty. -/
def mWriteFd2 : Module := modOf
  [fnOf "main" [] (.scalar .i32)
    [blkOf 0 [.call (.scalar 0 .i64) (glob "__syscall3")
               [.scalar .i64 (im 1), .scalar .i64 (im 2),
                .scalar .i64 (glob "m"), .scalar .i64 (im 3)] false 0,
              .conv 1 .trunc .i64 .i32 (rg 0)]
         (.ret (some (rg 1)))] 2]
  [gBytes "m" "abc"] ["__syscall3"]

/-! ### Budget / well-formedness -/

/-- An empty infinite loop must exhaust the step budget at small fuel. -/
def mSpin : Module := modOf [fnOf "main" [] (.scalar .i32) [blkOf 0 [] (.jmp 0)] 0]

/-- A module without a "main" function must be rejected. -/
def mNoMain : Module := modOf [fnOf "notmain" [] .void [blkOf 0 [] (.ret none)] 0]

/-! ### Misc semantics -/

/-- zext zero-extends: 0xFF as i8 → 255 as i32. -/
def mZext : Module := modOf [fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.conv 0 .zext .i8 .i32 (im 255)] (.ret (some (rg 0)))] 1]

/-- neg(5) = -5, not(0) = -1, sum = -6. -/
def mUn : Module := modOf [fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.un 0 .neg .i32 (im 5), .un 1 .not .i32 (im 0),
            .bin 2 .add .i32 (rg 0) (rg 1)]
       (.ret (some (rg 2)))] 3]

/-- switch matches negative case values: -5 jumps to block 1 → 10. -/
def mSwitchNeg : Module := modOf [fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.copy 0 .i32 (im (-5))] (.switch (rg 0) .i32 [((-5), 1)] 2),
   blkOf 1 [] (.ret (some (im 10))),
   blkOf 2 [] (.ret (some (im 20)))] 1]

/-- Recursive fib(10) = 55 exercises the call stack. -/
def fFib : Func := fnOf "fib" [.scalar 0 .i32] (.scalar .i32)
  [blkOf 0 [.cmp 1 .slt .i32 (rg 0) (im 2)] (.br (rg 1) 1 2),
   blkOf 1 [] (.ret (some (rg 0))),
   blkOf 2 [.bin 2 .sub .i32 (rg 0) (im 1),
            .call (.scalar 3 .i32) (glob "fib") [.scalar .i32 (rg 2)] false 0,
            .bin 4 .sub .i32 (rg 0) (im 2),
            .call (.scalar 5 .i32) (glob "fib") [.scalar .i32 (rg 4)] false 0,
            .bin 6 .add .i32 (rg 3) (rg 5)]
       (.ret (some (rg 6)))] 7

def mFib : Module := modOf [fFib, fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.call (.scalar 0 .i32) (glob "fib") [.scalar .i32 (im 10)] false 0]
       (.ret (some (rg 0)))] 1]

def group : Group := { name := "impl-w2-interp", cases := cases }
where
  cases : List Case := [
    agreeCase,
    interpCase "interp: f32 fadd bitcast" mF32Add 1082130432,
    interpCase "interp: f64 fmul high word" mF64Mul 1076101120,
    interpCase "interp: fptosi truncates toward zero" mFptosi (-3),
    interpCase "interp: sitofp fptosi roundtrip" mRoundtrip 5,
    interpCase "interp: fptrunc narrows" mFptrunc 1082130432,
    interpCase "interp: fpext widens" mFpext 1074790400,
    interpCase "interp: f80 approximated as f64" mF80 4,
    interpCase "interp: alloca regions disjoint" mAlloca 333,
    interpCase "interp: variadic va_arg sum" mVaSum 100,
    interpCase "interp: va_copy rereads" mVaCopy 40,
    interpCaseIn "interp: syscall read stdin" mRead "XY" 88,
    interpCase "interp: brk grows heap" mBrk 256,
    interpCase "interp: mmap bumps top" mMmap 5,
    interpCase "interp: exit syscall halts" mExit 42,
    interpFuelCase "interp: step budget exceeded" mSpin 100,
    interpErrCase "interp: missing main" mNoMain,
    interpCase "interp: write fd2 swallowed" mWriteFd2 3,
    interpCase "interp: zext zero extends" mZext 255,
    interpCase "interp: neg and not" mUn (-6),
    interpCase "interp: switch negative case" mSwitchNeg 10,
    interpCase "interp: fib recursion" mFib 55
  ]

end Tests.Unit.Impl.W2_INTERP
