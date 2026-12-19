/-
  Tests.Unit.P3.COMPLEX — unit tests of task PH2-P3-COMPLEX (group "p3-complex", phase 2 P3 / ELEC-500):
  `_Complex` types in Sema (§6.2.5p13, §6.3.1.6–§6.3.1.8, Annex G), the complex binary-operator
  expansion (`complexBinop`: component-wise ±, libgcc `__mulXc3`/`__divXc3` calls, the
  constant-folding path for static initializers) and the complex ABI classification.
  Case names must start with the prefix "p3-complex:" (verify_task selects the cases by group).
-/
import C23
import C23.Test.Unit

namespace Tests.Unit.P3.COMPLEX
open C23 C23.Test C23.Sema C23.TAST C23.IR C23.CG

/-! ## Helpers -/

private def qInt (k : IntKind) : QType := QType.mk (.int k) {}
private def qFloat (k : FloatKind) : QType := QType.mk (.float k) {}
private def qCx (k : FloatKind) : QType := complexTyOf k
private def qPtr (t : QType) : QType := QType.mk (.pointer t) {}
private def qCInt : QType := QType.mk (.int .int) { const := true }

private def fE (k : FloatKind) : TExpr :=
  TExpr.mk (.floatConst { kind := k, bits := 0 }) (qFloat k) {}
private def fc (k : FloatKind) : TExpr :=
  TExpr.mk (.var (.global "z")) (qCx k) {}
private def vE (t : QType) (s : String) : TExpr := TExpr.mk (.var (.global s)) t {}

/-- Run a `SemaM TExpr` action with an empty initial state; keep the value or the diagnostic. -/
private def runE (m : SemaM TExpr) : Except Diag TExpr :=
  match m.run {} with | .ok (e, _) => .ok e | .error d => .error d

/-- The action succeeds and yields an expression of type `t`. -/
private def okTy (m : SemaM TExpr) (t : QType) : Bool :=
  match runE m with | .ok e => e.ty == t | .error _ => false

/-- The action fails with a diagnostic. -/
private def fails (m : SemaM TExpr) : Bool :=
  match runE m with | .ok _ => false | .error _ => true

/-- The warnings emitted by the action (empty when it failed). -/
private def warnsOf (m : SemaM TExpr) : List String :=
  match m.run {} with
  | .ok (_, s) => s.warnings.toList.map (·.msg)
  | .error _ => []

/-- The callee name of a successful direct call, if the action produced one. -/
private def callName (m : SemaM TExpr) : Option String :=
  match runE m with
  | .ok e => match e.kind with
    | .call callee _ => match callee.kind with
      | .cast .funcDecay f => match f.kind with
        | .var (.global n) => some n
        | _ => none
      | _ => none
    | _ => none
  | .error _ => none

/-- The two stored part expressions of a successful complex compound-literal result. -/
private def partsOf (m : SemaM TExpr) : Option (TExpr × TExpr) :=
  match (m.run {}) with
  | .ok (e, _) => match e.kind with
    | .compoundLit _ init => match init with
      | .mk _ items => match items with
        | [.store 0 r1 _, .store _ r2 _] => some (r1, r2)
        | _ => none
    | _ => none
  | .error _ => none

/-- Is the expression a `binary op`? -/
private def isBin (e : TExpr) (op : TAST.BinOp) : Bool :=
  match e.kind with | .binary o _ _ => o == op | _ => false

/-- Is the expression a `member` load at offset `o`? -/
private def memberOff (e : TExpr) : Option Nat :=
  match e.kind with | .member _ o _ => some o | _ => none

/-- Is the expression a floating constant with bit pattern `bits`? -/
private def isFloatBits (e : TExpr) (bits : Nat) : Bool :=
  match e.kind with | .floatConst fb => fb.bits == bits | _ => false

private def hasSub (needle : String) (hay : String) : Bool := (hay.splitOn needle).length > 1

private def tc (name : String) (b : Bool) : Case :=
  check name (fun _ => b) "assertion failed"

private def loc : SrcLoc := {}

/-! ## The cases -/

def cases : List Case := [
  -- ### type predicates (§6.2.5p11, §6.2.5p13, §6.2.5p18)
  tc "p3-complex: isComplex double _Complex" (CType.isComplex (.complex .double)),
  tc "p3-complex: isComplex float _Complex" (CType.isComplex (.complex .float)),
  tc "p3-complex: isComplex false for double" (!CType.isComplex (.float .double)),
  tc "p3-complex: complex is arithmetic" (CType.isArithmetic (.complex .float)),
  tc "p3-complex: complex is scalar" (CType.isScalar (.complex .float)),
  -- sizes: 2 × sizeof(T) (§6.2.5p13 representation)
  tc "p3-complex: sizeof float _Complex = 8" ((CType.complex .float).sizeOf? #[] == some 8),
  tc "p3-complex: sizeof double _Complex = 16" ((CType.complex .double).sizeOf? #[] == some 16),
  tc "p3-complex: sizeof long double _Complex = 32" ((CType.complex .longDouble).sizeOf? #[] == some 32),

  -- ### conversions (§6.3.1.6–§6.3.1.8)
  tc "p3-complex: common kind float+double" (complexCommonKind .float .double == .double),
  tc "p3-complex: common kind double+float" (complexCommonKind .double .float == .double),
  tc "p3-complex: common kind float+float" (complexCommonKind .float .float == .float),
  tc "p3-complex: long double wins" (complexCommonKind .double .longDouble == .longDouble),
  tc "p3-complex: result kind with real double operand" (complexResultKind .float (fE .double) == .double),
  tc "p3-complex: result kind with integer operand keeps k" (complexResultKind .double (vE (qInt .int) "i") == .double),
  tc "p3-complex: assign float _Complex → double _Complex" (okTy (convertAssignCtx .assign SemaHooks.exhausted (fc .float) (qCx .double) loc) (qCx .double)),
  tc "p3-complex: assign double → double _Complex" (okTy (convertAssignCtx .assign SemaHooks.exhausted (fE .double) (qCx .double) loc) (qCx .double)),
  tc "p3-complex: assign double _Complex → double" (okTy (convertAssignCtx .assign SemaHooks.exhausted (fc .double) (qFloat .double) loc) (qFloat .double)),
  tc "p3-complex: assign double _Complex → _Bool" (okTy (convertAssignCtx .assign SemaHooks.exhausted (fc .double) (qInt .bool) loc) (qInt .int)),

  -- ### ABI classification (psABI: complex returns in xmm0/xmm1, x87 in %st0/%st1)
  tc "p3-complex: aggInfo double _Complex" (let i := aggInfoOfX #[] (.complex .double); i == { size := 16, align := 8, scalars := [(0, .f64), (8, .f64)], x87Complex := false }),
  tc "p3-complex: aggInfo float _Complex" (let i := aggInfoOfX #[] (.complex .float); i == { size := 8, align := 4, scalars := [(0, .f32), (4, .f32)], x87Complex := false }),
  tc "p3-complex: long double _Complex is x87" (let i := aggInfoOfX #[] (.complex .longDouble); i.x87Complex && i.size == 32),
  tc "p3-complex: eightbyte class double _Complex" (eightbyteCls (aggInfoOfX #[] (.complex .double)) == [Cls.sse, Cls.sse]),
  tc "p3-complex: long double _Complex classifies MEMORY" ((eightbyteCls (aggInfoOfX #[] (.complex .longDouble))).isEmpty),

  -- ### part access (§6.2.5p13 representation)
  tc "part: var complex reads member at 0 / sizeof(T)" (
    let z := vE (qCx .double) "z"
    match complexPart .double z false, complexPart .double z true with
    | re, im => memberOff re == some 0 && memberOff im == some 8),
  tc "part: float _Complex imaginary at offset 4" (
    memberOff (complexPart .float (vE (qCx .float) "z") true) == some 4),

  -- ### scalar → bool (§6.3.1.2): either part non-zero
  tc "complex to bool is logOr of part tests" (
    match scalarToBool (vE (qCx .double) "z") with
    | e => match e.kind with | .logOr _ _ => true | _ => false),

  -- ### binary operators (§6.5.5–§6.5.9, Annex G)
  tc "add: complex+complex component-wise" (
    let a := vE (qCx .double) "a"; let b := vE (qCx .double) "b"
    match partsOf (complexBinop .add a b loc) with
    | some (re, im) => isBin re .add && isBin im .add
    | none => false),
  tc "add: result type is the common complex type" (okTy (complexBinop .add (vE (qCx .float) "a") (vE (qCx .double) "b") loc) (qCx .double)),
  -- regression: real − complex negates the imaginary part (`0 − bim`)
  tc "real−complex sub negates imaginary part" (
    match partsOf (complexBinop .sub (fE .double) (vE (qCx .double) "b") loc) with
    | some (re, im) => isBin re .sub && match im.kind with
      | .binary .sub l _ => isFloatBits l 0
      | _ => false
    | none => false),
  tc "real+complex add keeps imaginary part" (
    match (complexBinop .add (fE .double) (vE (qCx .double) "b") loc) with
    | m => match partsOf m with
      | some (re, im) => isBin re .add && match im.kind with
        | .binary .add l _ => isFloatBits l 0
        | _ => false
      | none => false),

  -- complex×complex with non-constant parts: the libgcc helper
  tc "__muldc3 for double×double" (callName (complexBinop .mul (vE (qCx .double) "a") (vE (qCx .double) "b") loc) == some "__muldc3"),
  tc "__mulsc3 for float×float" (callName (complexBinop .mul (vE (qCx .float) "a") (vE (qCx .float) "b") loc) == some "__mulsc3"),
  tc "__mulxc3 for long double×long double" (callName (complexBinop .mul (vE (qCx .longDouble) "a") (vE (qCx .longDouble) "b") loc) == some "__mulxc3"),
  tc "__divdc3 for double÷double" (callName (complexBinop .div (vE (qCx .double) "a") (vE (qCx .double) "b") loc) == some "__divdc3"),
  tc "__divdc3 for real÷complex" (callName (complexBinop .div (fE .double) (vE (qCx .double) "b") loc) == some "__divdc3"),
  tc "__divsc3 for float÷float" (callName (complexBinop .div (vE (qCx .float) "a") (vE (qCx .float) "b") loc) == some "__divsc3"),

  -- constant complex×complex / complex÷complex stay component-wise so static
  -- initializers fold (§6.6); no libcall
  tc "const mul stays component-wise" (
    let c := mkComplexP .double (fE .double) (fE .double) loc
    match partsOf (complexBinop .mul c c loc) with
    | some (re, im) => isBin re .sub && isBin im .add
    | none => false),
  tc "const div stays component-wise" (
    let c := mkComplexP .double (fE .double) (fE .double) loc
    match partsOf (complexBinop .div c c loc) with
    | some (re, _) => isBin re .div
    | none => false),
  tc "real×complex is component-wise" (
    match partsOf (complexBinop .mul (fE .double) (vE (qCx .double) "b") loc) with
    | some _ => true | none => false),
  tc "real÷complex is component-wise" (
    match partsOf (complexBinop .div (vE (qCx .double) "a") (fE .double) loc) with
    | some _ => true | none => false),

  -- ### equality (§6.5.9): component-wise
  tc "eq is logAnd of part compares" (
    match complexBinop .eq (vE (qCx .double) "a") (vE (qCx .double) "b") loc with
    | m => match runE m with
      | .ok e => e.ty == qInt .int && match e.kind with | .logAnd _ _ => true | _ => false
      | .error _ => false),
  tc "p3-complex: ne is logOr of part compares" (
    match runE (complexBinop .ne (vE (qCx .double) "a") (vE (qCx .double) "b") loc) with
    | .ok e => match e.kind with | .logOr _ _ => true | _ => false
    | .error _ => false),
  tc "p3-complex: eq with real operand compares against +0.0 imaginary" (
    match complexBinop .eq (fE .double) (vE (qCx .double) "b") loc with
    | m => match runE m with
      | .ok e => match e.kind with
        | .logAnd _ im => match im.kind with | .cmp .eq l _ => isFloatBits l 0 | _ => false
        | _ => false
      | .error _ => false),

  -- ### invalid operators
  tc "p3-complex: mod on complex fails" (fails (complexBinop .mod (vE (qCx .double) "a") (vE (qCx .double) "b") loc)),
  tc "p3-complex: bitand on complex fails" (fails (complexBinop .bitAnd (vE (qCx .double) "a") (vE (qCx .double) "b") loc)),

  -- ### explicit casts (§6.5.4p5, Annex G)
  tc "p3-complex: cast float _Complex → double _Complex converts both parts" (okTy (convertComplexCast (fc .float) (qCx .double) loc) (qCx .double)),
  tc "p3-complex: cast double _Complex → double keeps the real part" (okTy (convertComplexCast (fc .double) (qFloat .double) loc) (qFloat .double)),
  tc "p3-complex: cast double _Complex → _Bool is the zero test" (
    match runE (convertComplexCast (fc .double) (qInt .bool) loc) with
    | .ok e => match e.kind with | .logOr _ _ => true | _ => false
    | .error _ => false),

  -- ### real → complex: zero imaginary part (§6.3.1.7)
  tc "p3-complex: real→complex has +0.0 imaginary" (
    match partsOf (complexFromReal (fE .double) (qCx .double)) with
    | some (_, im) => isFloatBits im 0
    | none => false),

  -- ### warnings for pointer-conversion qualifier discards (GCC -Wdiscarded-qualifiers)
  tc "qual: discarded 'const' warns" (
    (warnsOf (convertPointerAssign .assign #[] (vE (qPtr (qCInt)) "pc") (qPtr (qInt .int)) loc)).any (hasSub "discards 'const' qualifier")),
  tc "qual: char* → const char* does not warn" ((warnsOf (convertPointerAssign .assign #[] (vE (qPtr (qInt .int)) "pi") (qPtr (qCInt)) loc)).isEmpty),
  tc "qual: two qualifiers use plural wording" (discardedQualNames { const := true, volatile := true } {} == "const and volatile"),
  tc "qual: deeper qualifier mismatch is an error" (fails (convertPointerAssign .assign #[] (vE (qPtr (qPtr (qCInt))) "ppc") (qPtr (qPtr (qInt .int))) loc))
]

def group : Group := { name := "p3-complex", cases := cases }

end Tests.Unit.P3.COMPLEX
