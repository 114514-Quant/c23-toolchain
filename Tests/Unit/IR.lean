/-
  Tests.Unit.IR — unit test group "ir". IR interpreter, verifier and optimizer vectors
  (hand-built IR modules).
  OWNER: see tasks_manifest.json (Wave 1 writes the vectors; Wave 2 implementations must pass them).

  Case-name prefixes (selected by scripts/verify_task.py):
  - `interp:` IR.Interp.interpMain — exit code / stdout of hand-built whole-program modules
  - `verify:` IR.verifyFunc accept/reject
  - `fold:`   Opt.foldConst / Opt.rightConstRewrite vs Spec.evalIntBin
  - `cfg:`    Opt.simplifyFunc structural cleanups

  Cases for the not-yet-implemented parts may fail now (implementations land in Wave 2),
  but the expected values are normative: they were derived from the LOCKED semantics
  (header of C23/Core/IR.lean, C23/Spec/IRSem.lean, C23/Spec/Obligations.lean) and the
  integer ones cross-checked against Spec.evalIntBin.

  Conventions pinned by the `interp:` vectors (Wave 2 must match):
  * `interpMain` runs the function named "main" (no params, `RetKind.scalar i32`);
    `exitCode` is the returned i32 value. All expected exit codes here are in 0..127.
  * stdout is what the program writes through the libc syscall stubs, musl convention
    (libc/src/internal/syscall.h): `__syscall3(n, a, b, c)` with `n = SYS_write = 1`,
    fd 1, returns the byte count; the fd-1 bytes appear in `stdout` in write order.
  * Memory is only exercised relatively (store/load through the same slot/global
    address), never through absolute addresses, which the semantics does not pin down.
-/
import C23.Test.Unit
import C23.IR.Interp
import C23.IR.Verify
import C23.Opt.CFG
import C23.Opt.Fold
import C23.Spec.IRSem

namespace Tests.Unit.IR
open C23 C23.IR C23.Test

/-! ### Constructors -/

def im (v : Int) : Val := .imm v
def rg (n : Nat) : Val := .reg n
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

def gZero (name : String) (n : Nat) : Global :=
  { name := name, size := n, align := 8, init := none }

def gWord (name : String) (v : Nat) : Global :=
  { name := name, size := 4, align := 4,
    init := some [.bytes #[UInt8.ofNat (v % 256), UInt8.ofNat ((v / 256) % 256),
                           UInt8.ofNat ((v / 65536) % 65536), 0]] }

/-! ### interp: helpers -/

/-- Render only the normative part of an `interpMain` result (exit code + stdout;
    `steps` is deliberately not compared). -/
def resStr : Except String InterpResult → String
  | .ok r => s!"ok exit={r.exitCode} out={reprStr r.stdout}"
  | .error _ => "err"

def interpCase (name : String) (m : Module) (code : Int) (out : String) : Case :=
  eqStr name (fun _ => resStr (interpMain m 100000)) s!"ok exit={code} out={reprStr out}"

/-- The program hits undefined behaviour, so the interpreter must reject it (any message). -/
def interpErrCase (name : String) (m : Module) : Case :=
  check name
    (fun _ => match interpMain m 100000 with | .error _ => true | .ok _ => false)
    "expected the interpreter to report undefined behaviour"

/-! ### interp: modules -/

def mRet42 : Module := modOf
  [fnOf "main" [] (.scalar .i32) [blkOf 0 [] (.ret (some (im 42)))] 0]

/-- 2 + 3*4 = 14 -/
def mArith : Module := modOf [fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.bin 0 .mul .i32 (im 3) (im 4), .bin 1 .add .i32 (im 2) (rg 0)]
       (.ret (some (rg 1)))] 2]

/-- (10^9 + 10^9) / 10^6 / 16 = 2000 / 16 = 125 -/
def mI64 : Module := modOf [fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.bin 0 .add .i64 (im 1000000000) (im 1000000000),
            .bin 1 .sdiv .i64 (rg 0) (im 1000000),
            .bin 2 .sdiv .i64 (rg 1) (im 16),
            .conv 3 .trunc .i64 .i32 (rg 2)]
       (.ret (some (rg 3)))] 4]

/-- (2^31-1)+1 wraps to INT_MIN; ashr 31 gives -1; +2 gives 1 -/
def mWrap : Module := modOf [fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.bin 0 .add .i32 (im 2147483647) (im 1),
            .bin 1 .ashr .i32 (rg 0) (im 31),
            .bin 2 .add .i32 (rg 1) (im 2)]
       (.ret (some (rg 2)))] 3]

/-- 0xFFFFFFFF udiv 0x11111111 = 15 -/
def mUDiv : Module := modOf [fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.bin 0 .udiv .i32 (im (-1)) (im 286331153)] (.ret (some (rg 0)))] 1]

def mURem : Module := modOf [fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.bin 0 .urem .i32 (im 100) (im 7)] (.ret (some (rg 0)))] 1]

/-- srem(-7,2) = -1 (sign of dividend); +2 = 1 -/
def mSRem : Module := modOf [fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.bin 0 .srem .i32 (im (-7)) (im 2), .bin 1 .add .i32 (rg 0) (im 2)]
       (.ret (some (rg 1)))] 2]

/-- sdiv(-7,2) = -3 (truncation toward zero); +4 = 1 -/
def mSDiv : Module := modOf [fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.bin 0 .sdiv .i32 (im (-7)) (im 2), .bin 1 .add .i32 (rg 0) (im 4)]
       (.ret (some (rg 1)))] 2]

/-- (0xF0 | 0x0F) ^ 0xFF = 0; +5 = 5 -/
def mLogic : Module := modOf [fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.bin 0 .or .i32 (im 240) (im 15),
            .bin 1 .xor .i32 (rg 0) (im 255),
            .bin 2 .add .i32 (rg 1) (im 5)]
       (.ret (some (rg 2)))] 3]

def mShl : Module := modOf [fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.bin 0 .shl .i32 (im 1) (im 6)] (.ret (some (rg 0)))] 1]

/-- 0xFFFFFFFF lshr 28 = 15 -/
def mLShr : Module := modOf [fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.bin 0 .lshr .i32 (im (-1)) (im 28)] (.ret (some (rg 0)))] 1]

/-- i8: 200 + 100 = 44 (mod 2^8); sext to i32 -/
def mI8 : Module := modOf [fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.bin 0 .add .i8 (im 200) (im 100), .conv 1 .sext .i8 .i32 (rg 0)]
       (.ret (some (rg 1)))] 2]

/-- i16: 300*2 = 600; sdiv 4 = 150 -/
def mI16 : Module := modOf [fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.bin 0 .mul .i16 (im 300) (im 2),
            .bin 1 .sdiv .i16 (rg 0) (im 4),
            .conv 2 .sext .i16 .i32 (rg 1)]
       (.ret (some (rg 2)))] 3]

/-- sum 1..10 = 55, non-SSA reassignment of accumulator and counter -/
def mLoop : Module := modOf [fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.copy 0 .i32 (im 0), .copy 1 .i32 (im 1)] (.jmp 1),
   blkOf 1 [.cmp 2 .sle .i32 (rg 1) (im 10)] (.br (rg 2) 2 3),
   blkOf 2 [.bin 0 .add .i32 (rg 0) (rg 1), .bin 1 .add .i32 (rg 1) (im 1)] (.jmp 1),
   blkOf 3 [] (.ret (some (rg 0)))] 3]

def mBrT : Module := modOf [fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.cmp 0 .slt .i32 (im 1) (im 2)] (.br (rg 0) 1 2),
   blkOf 1 [] (.ret (some (im 7))),
   blkOf 2 [] (.ret (some (im 9)))] 1]

def mBrF : Module := modOf [fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.cmp 0 .slt .i32 (im 5) (im 2)] (.br (rg 0) 1 2),
   blkOf 1 [] (.ret (some (im 7))),
   blkOf 2 [] (.ret (some (im 9)))] 1]

/-- signed: -1 < 0 is 1; unsigned: 0xFFFFFFFF < 0 is 0; 1*10 + 0 = 10 -/
def mSltUlt : Module := modOf [fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.cmp 0 .slt .i32 (im (-1)) (im 0),
            .cmp 1 .ult .i32 (im (-1)) (im 0),
            .bin 2 .mul .i32 (rg 0) (im 10),
            .bin 3 .add .i32 (rg 2) (rg 1)]
       (.ret (some (rg 3)))] 4]

def mSwitchHit : Module := modOf [fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.copy 0 .i32 (im 2)] (.switch (rg 0) .i32 [(1, 1), (2, 2)] 3),
   blkOf 1 [] (.ret (some (im 10))),
   blkOf 2 [] (.ret (some (im 20))),
   blkOf 3 [] (.ret (some (im 30)))] 1]

def mSwitchDflt : Module := modOf [fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.copy 0 .i32 (im 5)] (.switch (rg 0) .i32 [(1, 1), (2, 2)] 3),
   blkOf 1 [] (.ret (some (im 10))),
   blkOf 2 [] (.ret (some (im 20))),
   blkOf 3 [] (.ret (some (im 30)))] 1]

def fAdd2 : Func := fnOf "add2" [.scalar 0 .i32, .scalar 1 .i32] (.scalar .i32)
  [blkOf 0 [.bin 0 .add .i32 (rg 0) (rg 1)] (.ret (some (rg 0)))] 2

def mCall : Module := modOf [fAdd2, fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.call (.scalar 0 .i32) (glob "add2")
             [.scalar .i32 (im 2), .scalar .i32 (im 3)] false 0]
       (.ret (some (rg 0)))] 1]

/-- recursive factorial(5) = 120; sdiv 4 = 30 -/
def fFact : Func := fnOf "fact" [.scalar 0 .i32] (.scalar .i32)
  [blkOf 0 [.cmp 1 .sle .i32 (rg 0) (im 1)] (.br (rg 1) 1 2),
   blkOf 1 [] (.ret (some (im 1))),
   blkOf 2 [.bin 2 .sub .i32 (rg 0) (im 1),
            .call (.scalar 3 .i32) (glob "fact") [.scalar .i32 (rg 2)] false 0,
            .bin 4 .mul .i32 (rg 0) (rg 3)]
       (.ret (some (rg 4)))] 5

def mFact : Module := modOf [fFact, fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.call (.scalar 0 .i32) (glob "fact") [.scalar .i32 (im 5)] false 0,
            .bin 1 .sdiv .i32 (rg 0) (im 4)]
       (.ret (some (rg 1)))] 2]

/-- initialised global: little-endian 42 -/
def mGInit : Module := modOf
  [fnOf "main" [] (.scalar .i32) [blkOf 0 [.load 0 .i32 (glob "gw")] (.ret (some (rg 0)))] 1]
  [gWord "gw" 42]

def mGStore : Module := modOf
  [fnOf "main" [] (.scalar .i32)
    [blkOf 0 [.store .i32 (glob "g") (im 77), .load 0 .i32 (glob "g")]
         (.ret (some (rg 0)))] 1]
  [gZero "g" 4]

/-- distinct globals do not alias: 13 * 8 = 104 -/
def mGTwo : Module := modOf
  [fnOf "main" [] (.scalar .i32)
    [blkOf 0 [.store .i32 (glob "g0") (im 13), .store .i32 (glob "g1") (im 8),
              .load 0 .i32 (glob "g0"), .load 1 .i32 (glob "g1"),
              .bin 2 .mul .i32 (rg 0) (rg 1)]
         (.ret (some (rg 2)))] 3]
  [gZero "g0" 4, gZero "g1" 4]

/-- a void callee stores through a global; the caller observes the side effect -/
def mGCall : Module := modOf
  [fnOf "setg" [] .void [blkOf 0 [.store .i32 (glob "g") (im 77)] (.ret none)] 0,
   fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.call .none (glob "setg") [] false 0, .load 0 .i32 (glob "g")]
       (.ret (some (rg 0)))] 1]
  [gZero "g" 4]

def mSlot : Module := modOf [fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.store .i64 (slotv 0) (im 37), .load 0 .i64 (slotv 0),
            .conv 1 .trunc .i64 .i32 (rg 0)]
       (.ret (some (rg 1)))] 2 [{ size := 8, align := 8 }]]

/-- two i64 cells in one 16-byte slot, addressed via the slot base and `+8`: 9*5 = 45 -/
def mSlot2 : Module := modOf [fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.store .i64 (.slot 0 8) (im 9), .store .i64 (slotv 0) (im 5),
            .load 0 .i64 (.slot 0 8), .load 1 .i64 (slotv 0),
            .bin 2 .mul .i64 (rg 0) (rg 1),
            .conv 3 .trunc .i64 .i32 (rg 2)]
       (.ret (some (rg 3)))] 4 [{ size := 16, align := 8 }]]

def mMemcpy : Module := modOf [fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.store .i64 (slotv 0) (im 99),
            .memcpy (.slot 0 8) (slotv 0) 8,
            .load 0 .i64 (.slot 0 8),
            .conv 1 .trunc .i64 .i32 (rg 0)]
       (.ret (some (rg 1)))] 2 [{ size := 16, align := 8 }]]

def mMemzero : Module := modOf [fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.store .i64 (slotv 0) (im 55), .memzero (slotv 0) 8,
            .load 0 .i64 (slotv 0), .bin 1 .add .i64 (rg 0) (im 3),
            .conv 2 .trunc .i64 .i32 (rg 1)]
       (.ret (some (rg 2)))] 3 [{ size := 8, align := 8 }]]

/-- `__syscall3(SYS_write = 1, fd = 1, buf, len)` writes to stdout, returns the byte count -/
def mWrite : Module := modOf
  [fnOf "main" [] (.scalar .i32)
    [blkOf 0 [.call (.scalar 0 .i64) (glob "__syscall3")
               [.scalar .i64 (im 1), .scalar .i64 (im 1),
                .scalar .i64 (glob "msg"), .scalar .i64 (im 5)] false 0]
         (.ret (some (im 0)))] 1]
  [gBytes "msg" "hello"] ["__syscall3"]

/-- write returns the byte count: 1 -/
def mWriteCnt : Module := modOf
  [fnOf "main" [] (.scalar .i32)
    [blkOf 0 [.call (.scalar 0 .i64) (glob "__syscall3")
               [.scalar .i64 (im 1), .scalar .i64 (im 1),
                .scalar .i64 (glob "ch"), .scalar .i64 (im 1)] false 0,
              .conv 1 .trunc .i64 .i32 (rg 0)]
         (.ret (some (rg 1)))] 2]
  [gBytes "ch" "A"] ["__syscall3"]

/-- two writes concatenate on stdout: "Hi" then "!" -/
def mWrite2 : Module := modOf
  [fnOf "main" [] (.scalar .i32)
    [blkOf 0 [.call (.scalar 0 .i64) (glob "__syscall3")
               [.scalar .i64 (im 1), .scalar .i64 (im 1),
                .scalar .i64 (glob "a"), .scalar .i64 (im 2)] false 0,
              .call (.scalar 0 .i64) (glob "__syscall3")
               [.scalar .i64 (im 1), .scalar .i64 (im 1),
                .scalar .i64 (glob "b"), .scalar .i64 (im 1)] false 0]
         (.ret (some (im 0)))] 1]
  [gBytes "a" "Hi", gBytes "b" "!"] ["__syscall3"]

/-! ### interp: undefined behaviour (interpreter must reject) -/

def mErrDiv : Module := modOf [fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.bin 0 .sdiv .i32 (im 7) (im 0)] (.ret (some (rg 0)))] 1]

def mErrShift : Module := modOf [fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.bin 0 .shl .i32 (im 1) (im 32)] (.ret (some (rg 0)))] 1]

def mErrRemOvfl : Module := modOf [fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.bin 0 .srem .i32 (im (-2147483648)) (im (-1))] (.ret (some (rg 0)))] 1]

def interpCases : List Case := [
  interpCase "interp: ret imm" mRet42 42 "",
  interpCase "interp: add-mul" mArith 14 "",
  interpCase "interp: i64 chain" mI64 125 "",
  interpCase "interp: i32 wrap ashr" mWrap 1 "",
  interpCase "interp: udiv" mUDiv 15 "",
  interpCase "interp: urem" mURem 2 "",
  interpCase "interp: srem sign" mSRem 1 "",
  interpCase "interp: sdiv trunc" mSDiv 1 "",
  interpCase "interp: or-xor-add" mLogic 5 "",
  interpCase "interp: shl" mShl 64 "",
  interpCase "interp: lshr" mLShr 15 "",
  interpCase "interp: i8 wrap sext" mI8 44 "",
  interpCase "interp: i16 mul sdiv" mI16 150 "",
  interpCase "interp: loop sum 1..10" mLoop 55 "",
  interpCase "interp: br true" mBrT 7 "",
  interpCase "interp: br false" mBrF 9 "",
  interpCase "interp: slt vs ult" mSltUlt 10 "",
  interpCase "interp: switch case" mSwitchHit 20 "",
  interpCase "interp: switch default" mSwitchDflt 30 "",
  interpCase "interp: call add" mCall 5 "",
  interpCase "interp: recursion fact" mFact 30 "",
  interpCase "interp: global init load" mGInit 42 "",
  interpCase "interp: global store load" mGStore 77 "",
  interpCase "interp: globals distinct" mGTwo 104 "",
  interpCase "interp: call side effect" mGCall 77 "",
  interpCase "interp: slot roundtrip" mSlot 37 "",
  interpCase "interp: slot addend" mSlot2 45 "",
  interpCase "interp: memcpy" mMemcpy 99 "",
  interpCase "interp: memzero" mMemzero 3 "",
  interpCase "interp: write stdout" mWrite 0 "hello",
  interpCase "interp: write count" mWriteCnt 1 "A",
  interpCase "interp: two writes" mWrite2 0 "Hi!",
  interpErrCase "interp: err sdiv zero" mErrDiv,
  interpErrCase "interp: err shift width" mErrShift,
  interpErrCase "interp: err srem overflow" mErrRemOvfl
]

/-! ### verify: helpers -/

def vres (r : CResult Unit) : String :=
  match r with | .ok _ => "ok" | .error _ => "error"

def vaccept (name : String) (m : Module) (f : Func) : Case :=
  eqStr name (fun _ => vres (verifyFunc m f)) "ok"

def vreject (name : String) (m : Module) (f : Func) : Case :=
  eqStr name (fun _ => vres (verifyFunc m f)) "error"

/-! ### verify: well-formed functions (accept) -/

def vMin : Func := fnOf "main" [] (.scalar .i32) [blkOf 0 [] (.ret (some (im 0)))] 0

def vBr : Func := fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.copy 0 .i32 (im 1)] (.br (rg 0) 1 2),
   blkOf 1 [] (.ret (some (im 3))),
   blkOf 2 [] (.ret (some (im 4)))] 1

def vSub : Func := fnOf "sub" [.scalar 0 .i32] .void
  [blkOf 0 [.store .i32 (glob "g") (rg 0)] (.ret none)] 1

def vCallDef : Func := fnOf "main" [] .void
  [blkOf 0 [.call .none (glob "sub") [.scalar .i32 (im 1)] false 0] (.ret none)] 0

def vCallExt : Func := fnOf "main" [] .void
  [blkOf 0 [.call .none (glob "ext") [.scalar .i32 (im 1)] false 0] (.ret none)] 0

def vVariadic : Func :=
  { fnOf "main" [.scalar 0 .i32] .void
      [blkOf 0 [.vaStart (slotv 0)] (.ret none)] 1 [{ size := 24, align := 8 }] with
    variadic := true }

def vVoid : Func := fnOf "main" [] .void [blkOf 0 [] (.ret none)] 0

def vSlot : Func := fnOf "main" [] .void
  [blkOf 0 [.store .i64 (slotv 0) (im 9), .load 0 .i64 (slotv 0)] (.ret none)] 1
    [{ size := 8, align := 8 }]

def vParam : Func := fnOf "main" [.scalar 0 .i32] (.scalar .i32)
  [blkOf 0 [.copy 1 .i32 (rg 0)] (.ret (some (rg 1)))] 2

/-- def in the entry block, use in a successor -/
def vCrossDef : Func := fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.copy 0 .i32 (im 7)] (.jmp 1),
   blkOf 1 [.bin 1 .add .i32 (rg 0) (im 1)] (.ret (some (rg 1)))] 2

def vSwitch : Func := fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.copy 0 .i32 (im 1)] (.switch (rg 0) .i32 [(1, 1), (2, 2)] 3),
   blkOf 1 [] (.ret (some (im 10))),
   blkOf 2 [] (.ret (some (im 20))),
   blkOf 3 [] (.ret (some (im 30)))] 1

/-! ### verify: ill-formed functions (reject) -/

/-- jmp to a label that does not exist -/
def xJmp : Func := fnOf "main" [] .void [blkOf 0 [] (.jmp 5)] 0

/-- br to a label that does not exist -/
def xBr : Func := fnOf "main" [] .void
  [blkOf 0 [.copy 0 .i32 (im 1)] (.br (rg 0) 1 9),
   blkOf 1 [] (.ret none)] 1

/-- duplicate block labels -/
def xDup : Func := fnOf "main" [] .void
  [blkOf 0 [] (.ret none), blkOf 0 [] (.ret none)] 0

/-- vreg index beyond numVRegs -/
def xVreg : Func := fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.bin 5 .add .i32 (im 1) (im 2)] (.ret (some (rg 5)))] 1

/-- vreg 2 is in range but never defined on any path -/
def xUndef : Func := fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.copy 0 .i32 (im 1), .bin 1 .add .i32 (rg 2) (im 1)] (.ret (some (rg 1)))] 3

/-- ret carries a value although the function returns void -/
def xRetVoid : Func := fnOf "main" [] .void [blkOf 0 [] (.ret (some (im 0)))] 0

/-- ret carries no value although the function returns i32 -/
def xRetMissing : Func := fnOf "main" [] (.scalar .i32) [blkOf 0 [] (.ret none)] 0

/-- vaStart outside a variadic function -/
def xVaStart : Func := fnOf "main" [.scalar 0 .i32] .void
  [blkOf 0 [.vaStart (slotv 0)] (.ret none)] 1 [{ size := 24, align := 8 }]

/-- store through a slot that does not exist -/
def xSlot : Func := fnOf "main" [] .void
  [blkOf 0 [.store .i64 (.slot 3 0) (im 1)] (.ret none)] 0

/-- call to a symbol that is neither defined nor in externs -/
def xSym : Func := fnOf "main" [] .void
  [blkOf 0 [.call .none (glob "nosuch") [] false 0] (.ret none)] 0

/-- vreg 0 is defined as i64 but used at i32 -/
def xTy : Func := fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.copy 0 .i64 (im 0), .bin 1 .add .i32 (rg 0) (im 1)] (.ret (some (rg 1)))] 2

/-- no entry block -/
def xEmpty : Func := fnOf "main" [] .void [] 0

/-- switch case target does not exist -/
def xSwitch : Func := fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.copy 0 .i32 (im 1)] (.switch (rg 0) .i32 [(1, 7)] 1),
   blkOf 1 [] (.ret (some (im 2)))] 1

def verifyCases : List Case := [
  vaccept "verify: accept minimal ret" (modOf [vMin]) vMin,
  vaccept "verify: accept br" (modOf [vBr]) vBr,
  vaccept "verify: accept call defined" (modOf [vSub, vCallDef] [gZero "g" 4]) vCallDef,
  vaccept "verify: accept call extern" (modOf [vCallExt] [] ["ext"]) vCallExt,
  vaccept "verify: accept variadic vaStart" (modOf [vVariadic]) vVariadic,
  vaccept "verify: accept void ret" (modOf [vVoid]) vVoid,
  vaccept "verify: accept slot store" (modOf [vSlot]) vSlot,
  vaccept "verify: accept param use" (modOf [vParam]) vParam,
  vaccept "verify: accept def across blocks" (modOf [vCrossDef]) vCrossDef,
  vaccept "verify: accept switch targets" (modOf [vSwitch]) vSwitch,
  vreject "verify: reject jmp missing label" (modOf [xJmp]) xJmp,
  vreject "verify: reject br missing label" (modOf [xBr]) xBr,
  vreject "verify: reject duplicate labels" (modOf [xDup]) xDup,
  vreject "verify: reject vreg beyond numVRegs" (modOf [xVreg]) xVreg,
  vreject "verify: reject undefined vreg" (modOf [xUndef]) xUndef,
  vreject "verify: reject ret value in void" (modOf [xRetVoid]) xRetVoid,
  vreject "verify: reject missing ret value" (modOf [xRetMissing]) xRetMissing,
  vreject "verify: reject vaStart non-variadic" (modOf [xVaStart]) xVaStart,
  vreject "verify: reject slot out of range" (modOf [xSlot]) xSlot,
  vreject "verify: reject unknown symbol" (modOf [xSym]) xSym,
  vreject "verify: reject type mismatch" (modOf [xTy]) xTy,
  vreject "verify: reject empty blocks" (modOf [xEmpty]) xEmpty,
  vreject "verify: reject switch bad target" (modOf [xSwitch]) xSwitch
]

/-! ### fold: helpers -/

/-- `Opt.foldConst` on two's-complement operands, rendered as `Option Int` (two's complement). -/
def foldInt (op : BinOp) (w : Nat) (x y : Int) : Option Int :=
  match Opt.foldConst op w (BitVec.ofInt w x) (BitVec.ofInt w y) with
  | some r => some r.toInt
  | none => none

/-- The LOCKED reference semantics, rendered the same way. -/
def refInt (op : BinOp) (w : Nat) (x y : Int) : Option Int :=
  match Spec.evalIntBin op w (BitVec.ofInt w x) (BitVec.ofInt w y) with
  | some r => some r.toInt
  | none => none

def foldC (name : String) (op : BinOp) (w : Nat) (x y : Int) (expected : Option Int) : Case :=
  eq s!"fold: {name}" (fun _ => foldInt op w x y) expected

/-- `foldConst` must agree with `Spec.evalIntBin` (obligations `fold_sound`/`fold_total_basic`). -/
def foldAgree (op : BinOp) (w : Nat) (x y : Int) : Case :=
  check s!"fold: agree {reprStr op} w={w} {x},{y}"
    (fun _ => foldInt op w x y == refInt op w x y)
    "foldConst disagrees with Spec.evalIntBin"

def foldRW (name : String) (op : BinOp) (w : Nat) (c : Nat) (expected : Option Opt.Rewrite) : Case :=
  eq s!"fold: rw {name}" (fun _ => Opt.rightConstRewrite op w c) expected

/-- rewrite + apply must compute the value `Spec.evalIntBin` gives. -/
def foldRWApply (name : String) (op : BinOp) (w : Nat) (c : Nat) (x : Int) (expected : Int) : Case :=
  eq s!"fold: rw apply {name}" (fun _ =>
    match Opt.rightConstRewrite op w c with
    | some r => some (Opt.Rewrite.apply r (BitVec.ofInt w x) |>.toInt)
    | none => none) (some expected)

def foldPins : List Case := [
  -- concrete values, pinned against Spec.evalIntBin (LOCKED reference)
  foldC "add 1+2 w32" .add 32 1 2 (some 3),
  foldC "add wrap w32" .add 32 2147483647 1 (some (-2147483648)),
  foldC "add w8" .add 8 200 100 (some 44),
  foldC "sub w32" .sub 32 5 8 (some (-3)),
  foldC "mul w32" .mul 32 7 6 (some 42),
  foldC "mul wrap w32" .mul 32 65536 65536 (some 0),
  foldC "or w32" .or 32 12 10 (some 14),
  foldC "xor w32" .xor 32 255 15 (some 240),
  foldC "and w32" .and 32 240 15 (some 0),
  foldC "shl w32" .shl 32 1 6 (some 64),
  foldC "lshr w32" .lshr 32 (-1) 28 (some 15),
  foldC "ashr w32" .ashr 32 (-16) 2 (some (-4)),
  foldC "add w1" .add 1 1 1 (some 0),
  foldC "add w64" .add 64 1099511627776 1 (some 1099511627777),
  -- undefined behaviour must not fold
  foldC "sdiv zero" .sdiv 32 7 0 none,
  foldC "udiv zero" .udiv 32 7 0 none,
  foldC "srem zero" .srem 32 7 0 none,
  foldC "urem zero" .urem 32 7 0 none,
  foldC "shl >= w" .shl 32 1 32 none,
  foldC "lshr >= w" .lshr 32 1 32 none,
  foldC "ashr >= w" .ashr 32 1 32 none,
  foldC "sdiv INT_MIN/-1" .sdiv 32 (-2147483648) (-1) none,
  foldC "srem INT_MIN/-1" .srem 32 (-2147483648) (-1) none,
  foldC "fadd is not an int op" .fadd 32 1 2 none,
  -- right-operand algebraic rewrites
  foldRW "add 0" .add 32 0 (some .left),
  foldRW "sub 0" .sub 32 0 (some .left),
  foldRW "mul 1" .mul 32 1 (some .left),
  foldRW "mul 0" .mul 32 0 (some (.const 0)),
  foldRW "mul 8" .mul 32 8 (some (.shl 3)),
  foldRW "or 0" .or 32 0 (some .left),
  foldRW "xor 0" .xor 32 0 (some .left),
  foldRW "and 0" .and 32 0 (some (.const 0)),
  foldRW "shl 0" .shl 32 0 (some .left),
  foldRW "sdiv 1" .sdiv 32 1 (some .left),
  foldRW "udiv 1" .udiv 32 1 (some .left),
  foldRW "add 5 none" .add 32 5 none,
  foldRW "mul 3 none" .mul 32 3 none,
  foldRW "sub 1 none" .sub 32 1 none,
  -- rewrite + apply computes the right value
  foldRWApply "mul 8 of 12345" .mul 32 8 12345 98760,
  foldRWApply "add 0 of 12345" .add 32 0 12345 12345
]

def foldAgrees : List Case := [
  foldAgree .sdiv 32 (-7) 2,
  foldAgree .srem 32 (-7) (-2),
  foldAgree .sdiv 32 100 7,
  foldAgree .udiv 32 1000000007 3,
  foldAgree .urem 32 123456789 1000,
  foldAgree .lshr 32 (-2147483648) 4,
  foldAgree .ashr 32 (-1000) 3,
  foldAgree .shl 32 3 5,
  foldAgree .sdiv 32 (-2147483648) 2,
  foldAgree .srem 32 2147483647 2,
  foldAgree .add 32 123 456,
  foldAgree .sub 32 123 456,
  foldAgree .mul 32 123 456,
  foldAgree .xor 32 123 456,
  foldAgree .and 32 123 456,
  foldAgree .or 32 123 456
]

def foldCases : List Case := foldPins ++ foldAgrees

/-! ### cfg: helpers -/

def nblocks (f : Func) : Nat := f.blocks.size

def entryLbl (f : Func) : Option Label := (f.blocks[0]?).map (·.label)

def instCount (f : Func) : Nat := f.blocks.foldl (fun a b => a + b.insts.size) 0

def succsOf (b : Block) : List Label :=
  match b.term with
  | .jmp l => [l]
  | .br _ t e => [t, e]
  | .switch _ _ cs d => cs.map (·.2) ++ [d]
  | _ => []

partial def reachAux (f : Func) (front : List Label) (seen : List Label) : List Label :=
  match front with
  | [] => seen
  | l :: rest =>
      if seen.contains l then reachAux f rest seen
      else
        match f.blocks.find? (fun b => b.label == l) with
        | none => reachAux f rest seen
        | some b => reachAux f (succsOf b ++ rest) (l :: seen)

def reachSet (f : Func) : List Label :=
  match f.blocks[0]? with
  | none => []
  | some b => reachAux f [b.label] []

def insLbl (l : List Label) (x : Label) : List Label :=
  match l with
  | [] => [x]
  | y :: ys => if x ≤ y then x :: y :: ys else y :: insLbl ys x

def sortLbls (l : List Label) : List Label := l.foldl insLbl []

def cfgCase {α : Type} [BEq α] [Repr α] (name : String) (f : Func)
    (actual : Func → α) (expected : α) : Case :=
  eq name (fun _ => actual (Opt.simplifyFunc f)) expected

def cfgCheck (name : String) (f : Func) (cond : Func → Bool) : Case :=
  check name (fun _ => cond (Opt.simplifyFunc f)) "condition is false after simplifyFunc"

/-! ### cfg: functions -/

def cSimple : Func := fnOf "f" [] .void [blkOf 0 [] (.ret none)] 0

/-- all four blocks are non-empty or multi-predecessor: nothing may be removed or merged
    (v1 is returned, so dead-instruction elimination cannot empty blocks 1 and 2) -/
def cDiamond : Func := fnOf "f" [] (.scalar .i32)
  [blkOf 0 [.copy 0 .i32 (im 1)] (.br (rg 0) 1 2),
   blkOf 1 [.copy 1 .i32 (im 2)] (.jmp 3),
   blkOf 2 [.copy 1 .i32 (im 3)] (.jmp 3),
   blkOf 3 [] (.ret (some (rg 1)))] 2

/-- block 2 is unreachable; the reachable blocks cannot merge (branch targets) -/
def cDead : Func := fnOf "f" [] .void
  [blkOf 0 [.copy 0 .i32 (im 1)] (.br (rg 0) 1 3),
   blkOf 1 [] (.ret none),
   blkOf 2 [] (.ret none),
   blkOf 3 [] (.ret none)] 1

/-- block 1 is empty and only jumps: threading makes it unreachable -/
def cThread : Func := fnOf "f" [] (.scalar .i32)
  [blkOf 0 [.copy 0 .i32 (im 7)] (.jmp 1),
   blkOf 1 [] (.jmp 2),
   blkOf 2 [.bin 1 .add .i32 (rg 0) (im 1)] (.ret (some (rg 1)))] 2

/-- block 1 is empty and falls into the return: merge it into the entry -/
def cMerge : Func := fnOf "f" [] (.scalar .i32)
  [blkOf 0 [.copy 0 .i32 (im 5)] (.jmp 1),
   blkOf 1 [] (.ret (some (rg 0)))] 1

/-- v0 is pure and unused: dead-instruction elimination removes it -/
def cDce : Func := fnOf "f" [] (.scalar .i32)
  [blkOf 0 [.bin 0 .add .i32 (im 1) (im 2), .bin 1 .mul .i32 (im 2) (im 3)]
       (.ret (some (rg 1)))] 2

/-- both instructions are used: both must survive -/
def cDceKeep : Func := fnOf "f" [] (.scalar .i32)
  [blkOf 0 [.bin 0 .add .i32 (im 1) (im 2), .bin 1 .add .i32 (rg 0) (im 3)]
       (.ret (some (rg 1)))] 2

def cSwitch : Func := fnOf "f" [] (.scalar .i32)
  [blkOf 0 [.copy 0 .i32 (im 2)] (.switch (rg 0) .i32 [(1, 1), (2, 2)] 3),
   blkOf 1 [] (.ret (some (im 10))),
   blkOf 2 [] (.ret (some (im 20))),
   blkOf 3 [] (.ret (some (im 30)))] 1

/-- block 0 branches to itself: the loop must survive -/
def cSelfLoop : Func := fnOf "f" [] .void
  [blkOf 0 [.copy 0 .i32 (im 1)] (.br (rg 0) 0 1),
   blkOf 1 [] (.ret none)] 1

/-- block 2 is unreachable behind a branch -/
def cDeadBr : Func := fnOf "f" [] .void
  [blkOf 0 [.copy 0 .i32 (im 1)] (.br (rg 0) 1 3),
   blkOf 1 [.copy 1 .i32 (im 2)] (.ret none),
   blkOf 2 [.copy 1 .i32 (im 3)] (.ret none),
   blkOf 3 [] (.ret none)] 2

def cfgCases : List Case := [
  cfgCase "cfg: entry kept simple" cSimple entryLbl (some 0),
  cfgCase "cfg: entry kept diamond" cDiamond entryLbl (some 0),
  cfgCase "cfg: entry kept dead" cDead entryLbl (some 0),
  cfgCase "cfg: unreachable removed" cDead nblocks 3,
  cfgCase "cfg: diamond blocks kept" cDiamond nblocks 4,
  cfgCase "cfg: thread empty block" cThread nblocks 1,
  cfgCase "cfg: merge into entry" cMerge nblocks 1,
  cfgCase "cfg: dce unused" cDce instCount 1,
  cfgCase "cfg: dce keeps used" cDceKeep instCount 2,
  cfgCase "cfg: switch blocks kept" cSwitch nblocks 4,
  cfgCase "cfg: self loop kept" cSelfLoop nblocks 2,
  cfgCase "cfg: dead branch target removed" cDeadBr nblocks 3,
  cfgCase "cfg: reachable preserved" cDiamond
    (fun f => sortLbls (reachSet f)) [0, 1, 2, 3],
  cfgCase "cfg: dead unreachable after" cDead
    (fun f => reachSet f |>.contains 2) false,
  cfgCheck "cfg: targets exist after" cDead Spec.branchTargetsExist,
  cfgCheck "cfg: labels unique after" cThread Spec.labelsUnique,
  cfgCheck "cfg: targets exist after thread" cThread Spec.branchTargetsExist,
  cfgCheck "cfg: labels unique after dead" cDead Spec.labelsUnique
]

def group : Group := { name := "ir", cases := cases }
where
  cases : List Case := interpCases ++ verifyCases ++ foldCases ++ cfgCases

end Tests.Unit.IR
