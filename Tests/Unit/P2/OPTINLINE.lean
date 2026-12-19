/-
  Tests.Unit.P2.OPTINLINE — unit tests of task PH2-OPT-INLINE (group "p2-optinline", phase 2 / ELEC-500): Opt.Inline (interpreter-checked).
  Case names must start with the prefix "p2-optinline:" (verify_task selects the cases by group).
  Every equivalence case runs the IR interpreter on the module before and after `inlineModule`
  and requires the same exit code and stdout; structural cases additionally require that the
  eligible calls were actually replaced (a no-op pass would fail them).
-/
import C23
import C23.Test.Unit
import C23.IR.Interp
import C23.IR.Verify
import C23.Opt.Inline
namespace Tests.Unit.P2.OPTINLINE
open C23 C23.Test C23.IR C23.Opt
/-! ### Constructors -/
def im (v : Int) : Val := .imm v
def rg (n : Nat) : Val := .reg n
def glob (s : String) : Val := .global s 0
def slotv (s : Nat) : Val := .slot s 0
def blkOf (l : Label) (is : List Inst) (t : Term) : Block :=
  { label := l, insts := is.toArray, term := t }
def fnOf (name : String) (ps : List Param) (rt : RetKind) (bs : List Block)
    (nv : Nat) (sl : List Slot := []) (static : Bool := false) : Func :=
  { name := name, params := ps, ret := rt, blocks := bs.toArray, slots := sl.toArray,
    numVRegs := nv, isStatic := static }
def modOf (fs : List Func) (gs : List Global := []) (es : List String := []) : Module :=
  { globals := gs.toArray, funcs := fs.toArray, externs := es }
def gBytes (name : String) (s : String) : Global :=
  { name := name, size := s.length, align := 1,
    init := some [.bytes (s.data.map (fun c => UInt8.ofNat c.toNat)).toArray] }
def gZero4 : Global := { name := "g", size := 4, align := 4, init := none }
def callOf (dst : VReg) (sym : String) (args : List Arg) : Inst :=
  .call (.scalar dst .i32) (glob sym) args false args.length
def hasCallTo (f : Func) (name : String) : Bool :=
  f.blocks.any (fun b => b.insts.any (fun i => match i with
    | .call _ (.global s _) _ _ _ => s == name | _ => false))
def mainOf (m : Module) : Option Func := m.funcs.find? (fun f => f.name == "main")
def hasFunc (m : Module) (name : String) : Bool :=
  m.funcs.any (fun f => f.name == name)
/-- Interpreter result before and after inlining must agree. -/
def interpSame (name : String) (m : Module) : Case :=
  check name (fun _ =>
    match interpMain m 200000, interpMain (inlineModule m) 200000 with
    | .ok a, .ok b => a.exitCode == b.exitCode && a.stdout == b.stdout
    | .error _, .error _ => true
    | _, _ => false)
    "interpreter result changed by inlining"
/-- Same result AND `callee` no longer called in `main`. -/
def inlinedCase (name : String) (m : Module) (callee : String) : Case :=
  check name (fun _ =>
    let m' := inlineModule m
    match interpMain m 200000, interpMain m' 200000 with
    | .ok a, .ok b =>
      a.exitCode == b.exitCode && a.stdout == b.stdout &&
      !(mainOf m').any (hasCallTo · callee)
    | _, _ => false)
    s!"{callee} must be inlined with the same interpreter result"
/-- Same result AND the call to `callee` is still there. -/
def keptCase (name : String) (m : Module) (callee : String) : Case :=
  check name (fun _ =>
    let m' := inlineModule m
    match interpMain m 200000, interpMain m' 200000 with
    | .ok a, .ok b =>
      a.exitCode == b.exitCode && a.stdout == b.stdout &&
      (mainOf m').any (hasCallTo · callee)
    | _, _ => false)
    s!"{callee} must NOT be inlined"
/-- Same result, the call was inlined, and the (non-static) callee body is still in the module. -/
def extCase (name : String) (m : Module) (callee : String) : Case :=
  check name (fun _ =>
    let m' := inlineModule m
    match interpMain m 200000, interpMain m' 200000 with
    | .ok a, .ok b =>
      a.exitCode == b.exitCode && hasFunc m' callee &&
      !(mainOf m').any (hasCallTo · callee)
    | _, _ => false)
    s!"{callee} must be inlined at the call site but kept in the module"
/-- The static callee was fully inlined and pruned from the module. -/
def prunedCase (name : String) (m : Module) (callee : String) : Case :=
  check name (fun _ =>
    let m' := inlineModule m
    match (interpMain m 200000, interpMain m' 200000) with
    | (.ok a, .ok b) =>
      a.exitCode == b.exitCode && !hasFunc m' callee &&
      !(mainOf m').any (hasCallTo · callee)
    | _ => false)
    s!"{callee} must be inlined and pruned"
/-- The inlined module passes the IR verifier. -/
def verifyOk (name : String) (m : Module) : Case :=
  check name (fun _ =>
    match verifyModule (inlineModule m) with
    | .ok () => true | .error _ => false)
    "inlined module must pass IR.verifyModule"
/-- The static callee stays because its address is taken (global initializer). -/
def addrTakenCase (name : String) (m : Module) (callee : String) : Case :=
  check name (fun _ =>
    let m' := inlineModule m
    match interpMain m 200000, interpMain m' 200000 with
    | .ok a, .ok b => a.exitCode == b.exitCode && hasFunc m' callee
    | _, _ => false)
    s!"{callee} must stay (address taken) while its call is inlined"
/-- The `asm` callee stays: the interpreter cannot run inline asm, so check the IR directly. -/
def asmCase (name : String) (m : Module) (callee : String) : Case :=
  check name (fun _ =>
    let m' := inlineModule m
    (mainOf m').any (hasCallTo · callee) && hasFunc m' callee)
    s!"{callee} must NOT be inlined"
/-- `g` inlined, `h` still called: one pass does not re-inline spliced bodies. -/
def chainCase (name : String) (m : Module) : Case :=
  check name (fun _ =>
    let m' := inlineModule m
    match interpMain m 200000, interpMain m' 200000 with
    | .ok a, .ok b =>
      a.exitCode == b.exitCode &&
      !(mainOf m').any (hasCallTo · "g") && (mainOf m').any (hasCallTo · "h")
    | _, _ => false)
    "g must be inlined, its own call to h must remain"
/-! ### Callees -/
/-- `sq`: static, `return x * x`. -/
def fSq : Func :=
  fnOf "sq" [Param.scalar 0 .i32] (.scalar .i32)
    [blkOf 0 [.bin 1 .mul .i32 (rg 0) (rg 0)] (.ret (some (rg 1)))] 2 [] true
/-- `pub`: external linkage, `return x + 1`. -/
def fPub : Func :=
  fnOf "pub" [Param.scalar 0 .i32] (.scalar .i32)
    [blkOf 0 [.bin 1 .add .i32 (rg 0) (im 1)] (.ret (some (rg 1)))] 2 [] false
/-- `sumto`: static, loops `n..1`, accumulates in slots (label + slot renaming). -/
def fSum : Func :=
  fnOf "sumto" [Param.scalar 0 .i32] (.scalar .i32)
    [blkOf 0 [.store .i32 (slotv 1) (rg 0), .copy 1 .i32 (im 0),
              .store .i32 (slotv 0) (rg 1)] (.jmp 1),
     blkOf 1 [.load 2 .i32 (slotv 1), .cmp 3 .sgt .i32 (rg 2) (im 0)] (.br (rg 3) 2 3),
     blkOf 2 [.load 4 .i32 (slotv 0), .bin 5 .add .i32 (rg 4) (rg 2),
              .store .i32 (slotv 0) (rg 5), .bin 6 .sub .i32 (rg 2) (im 1),
              .store .i32 (slotv 1) (rg 6)] (.jmp 1),
     blkOf 3 [.load 7 .i32 (slotv 0)] (.ret (some (rg 7)))] 8 [⟨4, 4⟩, ⟨4, 4⟩] true
/-- `abs`: static, two `ret`s (early return). -/
def fAbs : Func :=
  fnOf "abs" [Param.scalar 0 .i32] (.scalar .i32)
    [blkOf 0 [.cmp 1 .slt .i32 (rg 0) (im 0)] (.br (rg 1) 1 2),
     blkOf 1 [.bin 2 .sub .i32 (im 0) (rg 0)] (.ret (some (rg 2))),
     blkOf 2 [] (.ret (some (rg 0)))] 3 [] true
/-- `setG`: static void, stores into the global `g` (side effect must survive inlining). -/
def fSetG : Func :=
  fnOf "setG" [] .void
    [blkOf 0 [.store .i32 (glob "g") (im 99)] (.ret .none)] 0 [] true
/-- `rec`: static, calls itself (never inlined). -/
def fRec : Func :=
  fnOf "rec" [Param.scalar 0 .i32] (.scalar .i32)
    [blkOf 0 [.cmp 1 .eq .i32 (rg 0) (im 0)] (.br (rg 1) 2 1),
     blkOf 1 [.bin 2 .sub .i32 (rg 0) (im 1),
              .call (CallRet.scalar 3 .i32) (glob "rec") [Arg.scalar .i32 (rg 2)] false 1,
              .bin 4 .add .i32 (rg 3) (im 1)] (.ret (some (rg 4))),
     blkOf 2 [] (.ret (some (rg 0)))] 5 [] true
/-- `mutA`/`mutB`: statically mutually recursive (never inlined). -/
def fMutA : Func :=
  fnOf "mutA" [Param.scalar 0 .i32] (.scalar .i32)
    [blkOf 0 [.cmp 1 .eq .i32 (rg 0) (im 0)] (.br (rg 1) 2 1),
     blkOf 1 [.bin 2 .sub .i32 (rg 0) (im 1),
              .call (CallRet.scalar 3 .i32) (glob "mutB") [Arg.scalar .i32 (rg 2)] false 1,
              .bin 4 .add .i32 (rg 3) (im 1)] (.ret (some (rg 4))),
     blkOf 2 [] (.ret (some (rg 0)))] 5 [] true
/-- `mutB`: the other half of the mutual recursion cycle (calls `mutA`). -/
def fMutB : Func :=
  fnOf "mutB" [Param.scalar 0 .i32] (.scalar .i32)
    [blkOf 0 [.cmp 1 .eq .i32 (rg 0) (im 0)] (.br (rg 1) 2 1),
     blkOf 1 [.bin 2 .sub .i32 (rg 0) (im 1),
              .call (.scalar 3 .i32) (glob "mutA") [Arg.scalar .i32 (rg 2)] false 1,
              .bin 4 .add .i32 (rg 3) (im 1)] (.ret (some (rg 4))),
     blkOf 2 [] (.ret (some (rg 0)))] 5 [] true
/-- `h`: static, `return x + 1`; `g`: static, calls `h`. -/
def fH : Func :=
  fnOf "h" [Param.scalar 0 .i32] (.scalar .i32)
    [blkOf 0 [.bin 1 .add .i32 (rg 0) (im 1)] (.ret (some (rg 1)))] 2 [] true
def fG : Func :=
  fnOf "g" [Param.scalar 0 .i32] (.scalar .i32)
    [blkOf 0 [.call (CallRet.scalar 1 .i32) (glob "h") [Arg.scalar .i32 (rg 0)] false 1]
           (.ret (some (rg 1)))] 2 [] true
/-- `big`: 17 copy instructions (over the non-preferred budget of 16). -/
def fBig (static : Bool) : Func :=
  fnOf "big" [Param.scalar 0 .i32] (.scalar .i32)
    [blkOf 0 (List.range 17 |>.map (fun i => .copy (i + 1) .i32 (rg i)))
           (.ret (some (rg 17)))] 18 [] static
/-- `al`: static, uses `alloca` (never inlined). -/
def fAlloca : Func :=
  fnOf "al" [] .void
    [blkOf 0 [.alloca 0 (im 16) 8] (.ret .none)] 1 [] true
/-- `asm`: static, uses inline `asm` (never inlined). -/
def fAsm : Func :=
  fnOf "asm" [] .void
    [blkOf 0 [.asm { template := "nop", basic := true }] (.ret .none)] 0 [] true
/-- `va`: static variadic, returns its first argument (never inlined). -/
def fVa : Func :=
  { fnOf "va" [Param.scalar 0 .i32] (.scalar .i32)
      [blkOf 0 [] (.ret (some (rg 0)))] 1 [] false with variadic := true }
/-- `first`: static, aggregate parameter in its own slot, returns the first i64 field. -/
def aggInfo : AggInfo := { size := 16, align := 8, scalars := [(0, .i64), (8, .i64)] }
def fFirst : Func :=
  fnOf "first" [Param.agg 0 aggInfo] (.scalar .i64)
    [blkOf 0 [.load 1 .i64 (slotv 0)] (.ret (some (rg 1)))] 2 [⟨16, 8⟩] true
/-- `mk`: static, returns a 16-byte aggregate living in its own slot 0. -/
def fMk : Func :=
  fnOf "mk" [] (RetKind.agg aggInfo)
    [blkOf 0 [.store .i64 (slotv 0) (im 5), .store .i64 (.slot 0 8) (im 7)]
           (.ret (some (slotv 0)))] 0 [⟨16, 8⟩] true
def mSq : Module := modOf [fSq, fnOf "main" [] (.scalar .i32)
  [blkOf 0 [callOf 1 "sq" [.scalar .i32 (im 9)]] (.ret (some (rg 1)))] 2]
def mTwo : Module := modOf [fSq, fnOf "main" [] (.scalar .i32)
  [blkOf 0 [callOf 1 "sq" [.scalar .i32 (im 3)], callOf 2 "sq" [.scalar .i32 (im 4)],
            .bin 3 .add .i32 (rg 1) (rg 2)] (.ret (some (rg 3)))] 4]
def mAbs : Module := modOf [fAbs, fnOf "main" [] (.scalar .i32)
  [blkOf 0 [callOf 1 "abs" [.scalar .i32 (im (-7))]] (.ret (some (rg 1)))] 2]
def mSum : Module := modOf [fSum, fnOf "main" [] (.scalar .i32)
  [blkOf 0 [callOf 1 "sumto" [.scalar .i32 (im 5)]] (.ret (some (rg 1)))] 2]
def mVoid : Module := modOf [fSetG, fnOf "main" [] (.scalar .i32)
    [blkOf 0 [.call .none (glob "setG") [] false 0, .load 1 .i32 (glob "g")]
           (.ret (some (rg 1)))] 2]
  [gZero4]
def mRec : Module := modOf [fRec, fnOf "main" [] (.scalar .i32)
  [blkOf 0 [callOf 1 "rec" [.scalar .i32 (im 4)]] (.ret (some (rg 1)))] 2]
def mMutual : Module := modOf [fMutA, fMutB, fnOf "main" [] (.scalar .i32)
  [blkOf 0 [callOf 1 "mutA" [.scalar .i32 (im 4)]] (.ret (some (rg 1)))] 2]
def mChain : Module := modOf [fH, fG, fnOf "main" [] (.scalar .i32)
  [blkOf 0 [callOf 1 "g" [.scalar .i32 (im 9)]] (.ret (some (rg 1)))] 2]
def mStatic : Module := modOf [fBig true, fnOf "main" [] (.scalar .i32)
  [blkOf 0 [callOf 1 "big" [.scalar .i32 (im 7)]] (.ret (some (rg 1)))] 2]
def mBig : Module := modOf [fBig false, fnOf "main" [] (.scalar .i32)
  [blkOf 0 [callOf 1 "big" [.scalar .i32 (im 7)]] (.ret (some (rg 1)))] 2]
def mAlways : Module := modOf [{ fBig false with alwaysInline := true },
  fnOf "main" [] (.scalar .i32)
    [blkOf 0 [callOf 1 "big" [.scalar .i32 (im 7)]] (.ret (some (rg 1)))] 2]
def mPub : Module := modOf [fPub, fnOf "main" [] (.scalar .i32)
  [blkOf 0 [callOf 1 "pub" [.scalar .i32 (im 2)]] (.ret (some (rg 1)))] 2]
def mNoInline : Module := modOf [{ fSq with noinline := true }, fnOf "main" [] (.scalar .i32)
  [blkOf 0 [callOf 1 "sq" [.scalar .i32 (im 3)]] (.ret (some (rg 1)))] 2]
def mVariadic : Module := modOf [fVa, fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.call (.scalar 1 .i32) (glob "va") [.scalar .i32 (im 5)] true 1]
         (.ret (some (rg 1)))] 2]
def mBadSite : Module := modOf [fnOf "c5" [] .void [blkOf 0 [] (.ret .none)] 0 [] true,
  fnOf "main" [] (.scalar .i32)
    [blkOf 0 [.call .none (glob "c5") [.scalar .i32 (im 1)] false 1] (.ret (some (im 5)))] 1]
def mAlloca : Module := modOf [fAlloca, fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.call .none (glob "al") [] false 0] (.ret (some (im 5)))] 1]
def mAsm : Module := modOf [fAsm, fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.call .none (glob "asm") [] false 0] (.ret (some (im 6)))] 1]
def mAggParam : Module := modOf [fFirst, fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.store .i64 (glob "buf") (im 42), .store .i64 (.global "buf" 8) (im 7),
            .call (.scalar 1 .i64) (glob "first") [Arg.agg (glob "buf") aggInfo] false 1,
            .conv 2 .trunc .i64 .i32 (rg 1)] (.ret (some (rg 2)))] 3]
  [gBytes "buf" "0123456789abcdef"]
def mAggRet : Module := modOf [fMk, fnOf "main" [] (.scalar .i32)
  [blkOf 0 [.call (CallRet.agg (slotv 0) aggInfo) (glob "mk") [] false 0,
            .load 1 .i64 (slotv 0), .conv 2 .trunc .i64 .i32 (rg 1)] (.ret (some (rg 2)))] 3 [⟨16, 8⟩]]
/-- `fp`: static, `return x + 1`. -/
def fFp : Func :=
  fnOf "fp" [Param.scalar 0 .i32] (.scalar .i32)
    [blkOf 0 [.bin 1 .add .i32 (rg 0) (im 1)] (.ret (some (rg 1)))] 2 [] true
/-- `main` calling `fp` whose address is also stored into `fpvar`. -/
def mAddr : Module := modOf [fFp,
  fnOf "main" [] (.scalar .i32)
    [blkOf 0 [.store .i64 (glob "fpvar") (glob "fp"), callOf 1 "fp" [.scalar .i32 (im 2)]]
           (.ret (some (rg 1)))] 2]
  [({ name := "fpvar", size := 8, align := 8, init := some [DataItem.addr "fp" 0 8] } : Global)]
/-! ### Weak and alias callees -/
/-- `wk`: weak definition, `return x - 1` (a weak definition must not be inlined). -/
def fWk : Func := { fnOf "wk" [Param.scalar 0 .i32] (.scalar .i32)
    [blkOf 0 [.bin 1 .sub .i32 (rg 0) (im 1)] (.ret (some (rg 1)))] 2 [] false
  with isWeak := true }
def mWeak : Module := modOf [fWk, fnOf "main" [] (.scalar .i32)
  [blkOf 0 [callOf 1 "wk" [.scalar .i32 (im 9)]] (.ret (some (rg 1)))] 2]
/-- `main` calls `a`, an alias for the static `f`: the alias target must not be inlined. -/
def mAlias : Module :=
  { modOf [fnOf "f" [Param.scalar 0 .i32] (.scalar .i32)
             [blkOf 0 [.bin 1 .add .i32 (rg 0) (im 2)] (.ret (some (rg 1)))] 2 [] true,
           fnOf "main" [] (.scalar .i32)
             [blkOf 0 [callOf 1 "a" [.scalar .i32 (im 7)]] (.ret (some (rg 1)))] 2] with
    aliases := [("a", "f")] }
/-! ### Cases -/
def cases : List Case := [
  -- eligible callees are inlined with identical interpreter results
  inlinedCase "p2-optinline: static callee inlined" mSq "sq",
  inlinedCase "p2-optinline: two call sites inlined" mTwo "sq",
  inlinedCase "p2-optinline: callee with branches inlined" mAbs "abs",
  inlinedCase "p2-optinline: callee with a loop inlined" mSum "sumto",
  inlinedCase "p2-optinline: void call side effect survives" mVoid "setG",
  inlinedCase "p2-optinline: aggregate parameter inlined" mAggParam "first",
  inlinedCase "p2-optinline: agg return value inlined" mAggRet "mk",
  inlinedCase "p2-optinline: static callee over the default budget" mStatic "big",
  inlinedCase "p2-optinline: alwaysInline callee over the budget" mAlways "big",
  -- ineligible callees stay
  keptCase "p2-optinline: noinline callee kept" mNoInline "sq",
  keptCase "p2-optinline: recursive callee kept" mRec "rec",
  keptCase "p2-optinline: mutually recursive callees kept" mMutual "mutA",
  keptCase "p2-optinline: variadic callee kept" mVariadic "va",
  keptCase "p2-optinline: alloca callee kept" mAlloca "al",
  asmCase "p2-optinline: asm callee kept" mAsm "asm",
  keptCase "p2-optinline: large external callee kept" mBig "big",
  keptCase "p2-optinline: incompatible call site kept" mBadSite "c5",
  keptCase "p2-optinline: weak definition kept" mWeak "wk",
  -- the interpreter cannot resolve the alias symbol, so check the IR directly (as with `asm`)
  check "p2-optinline: alias target kept" (fun _ =>
    let m' := inlineModule mAlias
    (mainOf m').any (hasCallTo · "a") && hasFunc m' "f") "alias target must NOT be inlined",
  -- callee disposition
  prunedCase "p2-optinline: fully inlined static callee pruned" mSq "sq",
  extCase "p2-optinline: external callee kept after inlining" mPub "pub",
  addrTakenCase "p2-optinline: address-taken static callee kept" mAddr "fp",
  chainCase "p2-optinline: nested call not re-inlined in one pass" mChain,
  -- the transformed module is well-formed IR
  verifyOk "p2-optinline: inlined loop module verifies" mSum,
  verifyOk "p2-optinline: inlined branch module verifies" mAbs,
  verifyOk "p2-optinline: inlined two-site module verifies" mTwo,
  verifyOk "p2-optinline: inlined agg-return module verifies" mAggRet
]

def group : Group := { name := "p2-optinline", cases := cases }

end Tests.Unit.P2.OPTINLINE
