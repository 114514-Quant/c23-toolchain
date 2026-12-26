/-
  C23.Sema.ExprOps — operator typing rules and implicit conversions (§6.5.5–§6.5.17, §6.3):
  multiplicative/additive (incl. pointer arithmetic), shifts, relational/equality (pointers, null
  pointer constants, nullptr_t), bitwise, logical, conversion "as if by assignment" (§6.5.17.2
  constraints with diagnostics), explicit casts.

  OWNER: task W2-SOPS.
-/
import C23.Sema.Env
import C23.Sema.Types

namespace C23.Sema
open C23.TAST

/-! ## Implicit conversions -/

/-- Integer conversion of an rvalue to an integer/enum target type (§6.3.1.3). -/
def convertInt (e : TExpr) (t : QType) : TExpr :=
  if e.ty == t then e else mkCast .intToInt e t

/-- Conversion of an arithmetic rvalue to an arithmetic type (§6.3). -/
def convertArith (e : TExpr) (t : QType) : TExpr :=
  if e.ty == t then e
  else match e.ty.ty, t.ty with
    | .int _, .float _ => mkCast .intToFloat e t
    | .float _, .int _ => mkCast .floatToInt e t
    | .float _, .float _ => mkCast .floatToFloat e t
    | .decimal _, .decimal _ => mkCast .floatToFloat e t
    | .decimal _, .int _ => mkCast .floatToInt e t
    | .int _, .decimal _ => mkCast .intToFloat e t
    | .decimal _, .float _ => mkCast .floatToFloat e t
    | .float _, .decimal _ => mkCast .floatToFloat e t
    | _, _ => mkCast .intToInt e t

/-- Scalar → `bool` (§6.3.1.2): conditions and assignments/conversions to `_Bool`. -/
def toBoolOf (e : TExpr) : TExpr := mkCast .toBool e CType.boolT.q

/-- Is `e` a null pointer constant (§6.3.2.3p3): an integer constant expression with value 0,
    or such a constant cast to `void *`? -/
def isNullPtrConst (e : TExpr) : Bool :=
  match e.kind with
  | .intConst v => v == 0 && e.ty.ty.isInteger
  | _ => false

/-- Can `e` be converted to a pointer type as a null pointer (§6.3.2.3): a null pointer
    constant or a value of type `nullptr_t`? -/
partial def isNullPtrValue (e : TExpr) : Bool :=
  e.ty.ty == .nullptrT ||
  (match e.kind with
    | .intConst _ => isNullPtrConst e
    | .cast _ inner => isNullPtrValue inner && e.ty.ty == .voidPtr
    | _ => false)

/-- Convert a null pointer value to the pointer type `t` (§6.3.2.3). -/
def convertToPtr (e : TExpr) (t : QType) : TExpr := mkCast .nullToPtr e t

/-- The pointee type of a pointer type (identity for non-pointers). -/
def pointeeOf (t : QType) : QType :=
  match t.ty with
  | .pointer p => p
  | _ => t

/-- Size in bytes of the element type of a pointer (for pointer arithmetic). -/
def pointerElemSize (tags : TagTable) (t : QType) : Option Nat :=
  CType.sizeOf? tags (pointeeOf t).ty

/-! ## Complex arithmetic (`_Complex`, §6.2.5p13, §6.3, Annex G)

A complex value is represented as a compound literal of the complex type with the
real part stored at offset 0 and the imaginary part at offset `sizeof(T)` — the
`struct { T re, im; }` representation of §6.2.5p13. Access to a part is a member
load at those offsets; a complex value is materialized (a temporary object) wherever
its address or full value is needed. -/

/-- The floating kind of a complex type, `none` for a real type. -/
def complexOf (t : QType) : Option FloatKind :=
  match t.ty with | .complex k => some k | _ => none

/-- The floating kind of a real floating type, `none` otherwise. -/
def realFloatOf (t : QType) : Option FloatKind :=
  match t.ty with | .float k => some k | _ => none

/-- The complex type of floating kind `k`. -/
def complexTyOf (k : FloatKind) : QType := (CType.complex k).q

/-- The real floating type of floating kind `k`. -/
def floatTyOf (k : FloatKind) : QType := (CType.float k).q

/-- The common real type of two real floating types (§6.3.1.8 without integers):
    `long double` wins over `double` over `float`. -/
def complexCommonKind : FloatKind → FloatKind → FloatKind
  | .longDouble, _ => .longDouble
  | _, .longDouble => .longDouble
  | .double, .double => .double
  | .double, .float => .double
  | .float, .double => .double
  | _, _ => .float

/-- A floating constant of kind `k` with the given bit pattern. -/
def floatConst (k : FloatKind) (bits : Nat) (loc : SrcLoc) : TExpr :=
  TExpr.mk (.floatConst { kind := k, bits := bits }) (floatTyOf k) loc

/-- The additive-inverse bit pattern of a floating constant (exact sign flip, keeps ±0.0). -/
def floatNeg : FloatKind → Nat → Nat
  | .float, bits => bits ^^^ 0x80000000
  | .double, bits => bits ^^^ 0x8000000000000000
  | .longDouble, bits => bits ^^^ 0x80000000000000000000

/-- The real (im = false) or imaginary (im = true) part of a complex value: a member
    load at offset 0 / sizeof(T). A complex constant (a compound literal whose parts
    are stored expressions) folds to the stored part expression itself, so constant
    complex arithmetic stays constant-foldable for static initializers. -/
def complexPart (k : FloatKind) (z : TExpr) (im : Bool) : TExpr :=
  -- an lvalue conversion may wrap the compound literal (§6.3.2.1); look through it so a
  -- converted complex constant still folds to its stored part expressions
  let z := match z.kind with
    | .cast .lvalueToRvalue x => x
    | .cast .noop x => x
    | _ => z
  -- the part offset follows the operand's OWN complex kind, not the result kind: when a
  -- narrower complex operand has not been converted yet (e.g. `1.0 + I` with `I` of type
  -- `float _Complex`), its parts sit at offsets 0/4, not 0/8
  let zk : FloatKind := (complexOf z.ty).getD k
  let off := if im then zk.size else 0
  let fromInit : Option TExpr :=
    match z.kind with
    | .compoundLit _ init =>
      match init with
      | .mk zf items =>
        match items.filterMap (fun it =>
          match it with
          | .store o e none => if o == off then some e else none
          | _ => none) with
        | [e] => some (match e.kind with | .cast .lvalueToRvalue x => x | _ => e)
        | _ =>
          -- zero-filled initializer with no store at this offset: the part is +0.0
          if zf then some (TExpr.mk (.floatConst { kind := zk, bits := 0 }) (floatTyOf zk) z.loc) else none
    | _ => none
  match fromInit with
  | some e => e
  | none => TExpr.mk (.member z off none) (floatTyOf zk) z.loc

/-- Build a complex rvalue of kind `k` from the two part expressions (pure form). -/
def mkComplexP (k : FloatKind) (re im : TExpr) (loc : SrcLoc) : TExpr :=
  let ty := complexTyOf k
  let ti : TInit := TInit.mk false [InitItem.store 0 re none, InitItem.store k.size im none]
  TExpr.mk (.compoundLit (.local 0) ti) ty loc

/-- Build a complex rvalue of kind `k` from the two part expressions. -/
def mkComplex (k : FloatKind) (re im : TExpr) (loc : SrcLoc) : SemaM TExpr :=
  pure (mkComplexP k re im loc)

/-- An unconditional ISO-conformance pedwarn (GCC `pedwarn (loc, 0, ...)`): a warning,
    an error under `-pedantic-errors`. -/
def isoPedwarn (loc : SrcLoc) (msg : String) : SemaM Unit := do
  let o ← getOpts
  if o.warn.pedanticErrors then
    reportDiag { loc := loc, msg := msg, severity := .error, promoted := true }
  else
    reportDiag { loc := loc, msg := msg }

/-- Scalar → `bool` for conditions, `!`, `&&`, `||` and assignments to `_Bool`
    (§6.3.1.2): a complex value is true when either part is non-zero. -/
def scalarToBool (e : TExpr) : TExpr :=
  match complexOf e.ty with
  | some k =>
    let re := complexPart k e false
    let im := complexPart k e true
    let nz (x : TExpr) : TExpr := TExpr.mk (.cmp .ne x (TExpr.mk (.floatConst { kind := k, bits := 0 }) (floatTyOf k) e.loc)) CType.intT.q e.loc
    TExpr.mk (.logOr (nz re) (nz im)) CType.intT.q e.loc
  | none => toBoolOf e

/-! ## Binary operators -/

/-- Call the libgcc complex-arithmetic helper `__<pfx>sc3`/`__<pfx>dc3`/`__<pfx>xc3`
    (`__mulsc3`/`__muldc3`/`__mulxc3`, `__divsc3`/…) with the four real/imaginary part
    arguments; the helper follows the libgcc signature `T _Complex f(T a, T b, T c, T d)`
    and returns the complex result in the target's complex ABI (one/two SSE eightbytes,
    or `%st0`/`%st1` for `long double _Complex`). -/
def complexLibcall (pfx : String) (k : FloatKind) (args : List TExpr) (loc : SrcLoc) :
    SemaM TExpr := do
  let sfx : String := match k with
    | .float => "sc3" | .double => "dc3" | .longDouble => "xc3"
  let name := pfx ++ sfx
  let ret := complexTyOf k
  let ftys := [floatTyOf k, floatTyOf k, floatTyOf k, floatTyOf k]
  let fn : CType := .func ret ftys false true
  -- declare the helper as an external function so the IR module knows the symbol
  -- (an implicit declaration, like the `__builtin_<libfunc>` freestanding path)
  if (← lookupOrd name).isNone then
    declareOrd name (.global name fn.q .external)
  noteReferenced name
  -- the callee decays like any function designator (§6.3.2.1); the `funcDecay` cast is
  -- what the IR lowering uses to emit a *direct* call to the symbol (no load)
  let fnE : TExpr := TExpr.mk (.var (.global name)) fn.q loc
  let callee : TExpr := TExpr.mk (.cast .funcDecay fnE) (CType.pointer fn.q).q loc
  return TExpr.mk (.call callee args) ret.unqual loc

/-- The result kind of a complex/real mixed binary operation: the common real type
    (§6.3.1.8) of the complex kind and the real operand's floating kind (an integer
    operand converts to the complex kind's real type). -/
def complexResultKind (k : FloatKind) (other : TExpr) : FloatKind :=
  match realFloatOf other.ty with
  | some kr => complexCommonKind k kr
  | none => k

/-- Is `e` a floating-point constant expression: a `floatConst`/`intConst`, possibly
    wrapped in arithmetic conversions, negations, or constant `+`/`-`/`*`/`/` (the shapes
    the static-initializer float folder accepts)?  Used to keep complex×complex and
    complex÷complex on constants component-wise (Smith's algorithm without the inf/nan
    recovery), so the expression stays a floating constant and static initializers fold. -/
partial def isFloatConstE (e : TExpr) : Bool :=
  match e.kind with
  | .floatConst _ => true
  | .intConst _ => true
  | .cast c x =>
    match c with
    | .intToFloat | .floatToFloat | .noop => isFloatConstE x
    | _ => false
  | .unary .neg x => isFloatConstE x
  | .binary o a b =>
    match o with
    | .add | .sub | .mul | .div => isFloatConstE a && isFloatConstE b
    | _ => false
  | _ => false

/-- Binary operations with at least one complex operand (§6.5.5–§6.5.9, Annex G).
    `+`/`-` are component-wise (a real operand participates in the real part only);
    complex×complex and complex÷complex (and real÷complex) call the libgcc helpers
    `__mulXc3`/`__divXc3` (the Annex G.5.1 algorithm with inf/nan recovery, as GCC's
    default `-fno-cx-limited-range`); real×complex and complex÷real are component-wise. -/
def complexBinop (op : AST.BinaryOp) (a b : TExpr) (loc : SrcLoc) : SemaM TExpr := do
  let ka := complexOf a.ty
  let kb := complexOf b.ty
  let kind : FloatKind :=
    match ka, kb with
    | some x, some y => complexCommonKind x y
    | some x, none => complexResultKind x b
    | none, some x => complexResultKind x a
    | none, none => .double
  let ft := floatTyOf kind
  let conv (e : TExpr) : TExpr := convertArith e ft
  let fbin (o : BinOp) (x y : TExpr) : TExpr := TExpr.mk (.binary o x y) ft loc
  let fcmp (o : CmpOp) (x y : TExpr) : TExpr := TExpr.mk (.cmp o x y) CType.intT.q loc
  match op with
  | .add | .sub =>
    let o : BinOp := if op == AST.BinaryOp.add then .add else .sub
    match ka, kb with
    | some _, some _ =>
      -- complex ± complex: component-wise
      mkComplex kind (fbin o (conv (complexPart kind a false)) (conv (complexPart kind b false)))
        (fbin o (conv (complexPart kind a true)) (conv (complexPart kind b true))) loc
    | some _, none =>
      -- complex ± real: only the real part is affected (GCC tree-complex expansion)
      mkComplex kind (fbin o (conv (complexPart kind a false)) (conv b))
        (conv (complexPart kind a true)) loc
    | none, some _ =>
      -- real ± complex: only the real part is affected; the imaginary part is
      -- `0 ± bim` (for `-` it is the *negation* of the operand's imaginary part)
      mkComplex kind (fbin o (conv a) (conv (complexPart kind b false)))
        (fbin o (TExpr.mk (.floatConst { kind := kind, bits := 0 }) ft loc)
          (conv (complexPart kind b true))) loc
    | none, none => semaFail loc "internal: complex operands expected"
  | .mul =>
    match ka, kb with
    | some _, some _ =>
      let are := conv (complexPart kind a false)
      let aim := conv (complexPart kind a true)
      let bre := conv (complexPart kind b false)
      let bim := conv (complexPart kind b true)
      if isFloatConstE are && isFloatConstE aim && isFloatConstE bre && isFloatConstE bim then
        -- all four parts are constants: component-wise (Smith's algorithm without
        -- inf/nan recovery), so the result stays a floating constant and static
        -- initializers fold (§6.6); non-constant operands keep the libgcc helper
        mkComplex kind (fbin .sub (fbin .mul are bre) (fbin .mul aim bim))
          (fbin .add (fbin .mul are bim) (fbin .mul aim bre)) loc
      else
        complexLibcall "__mul" kind [are, aim, bre, bim] loc
    | some _, none =>
      let r := conv b
      mkComplex kind (fbin .mul (conv (complexPart kind a false)) r)
        (fbin .mul (conv (complexPart kind a true)) r) loc
    | none, some _ =>
      let r := conv a
      mkComplex kind (fbin .mul r (conv (complexPart kind b false)))
        (fbin .mul r (conv (complexPart kind b true))) loc
    | none, none => semaFail loc "internal: complex operands expected"
  | .div =>
    match ka, kb with
    | some _, none =>
      -- complex ÷ real is component-wise
      mkComplex kind (fbin .div (conv (complexPart kind a false)) (conv b))
        (fbin .div (conv (complexPart kind a true)) (conv b)) loc
    | _, _ =>
      -- complex ÷ complex, real ÷ complex: the libgcc helper (Annex G.5.1)
      let are := conv (match ka with | some _ => complexPart kind a false | none => a)
      let aim := conv (match ka with | some _ => complexPart kind a true | none => TExpr.mk (.floatConst { kind := kind, bits := 0 }) ft loc)
      let bre := conv (match kb with | some _ => complexPart kind b false | none => b)
      let bim := conv (match kb with | some _ => complexPart kind b true | none => TExpr.mk (.floatConst { kind := kind, bits := 0 }) ft loc)
      if isFloatConstE are && isFloatConstE aim && isFloatConstE bre && isFloatConstE bim then
        -- all four parts are constants: component-wise (Smith's algorithm without
        -- inf/nan recovery), so the result stays a floating constant and static
        -- initializers fold (§6.6); non-constant operands keep the libgcc helper
        let den := fbin .add (fbin .mul bre bre) (fbin .mul bim bim)
        mkComplex kind (fbin .div (fbin .add (fbin .mul are bre) (fbin .mul aim bim)) den)
          (fbin .div (fbin .sub (fbin .mul aim bre) (fbin .mul are bim)) den) loc
      else
        complexLibcall "__div" kind [are, aim, bre, bim] loc
  | .eq | .ne =>
    -- component-wise equality (GCC expands the same way); a real operand has an
    -- imaginary part of +0.0 and its real part is the operand itself
    let are := conv (match ka with | some _ => complexPart kind a false | none => a)
    let aim := conv (match ka with | some _ => complexPart kind a true | none => TExpr.mk (.floatConst { kind := kind, bits := 0 }) ft loc)
    let bre := conv (match kb with | some _ => complexPart kind b false | none => b)
    let bim := conv (match kb with | some _ => complexPart kind b true | none => TExpr.mk (.floatConst { kind := kind, bits := 0 }) ft loc)
    if op == AST.BinaryOp.eq then
      pure (TExpr.mk (.logAnd (fcmp .eq are bre) (fcmp .eq aim bim)) CType.intT.q loc)
    else
      pure (TExpr.mk (.logOr (fcmp .ne are bre) (fcmp .ne aim bim)) CType.intT.q loc)
  | _ =>
    let opname : String := match op with
      | .mod => "%" | .bitAnd => "&" | .bitXor => "^" | .bitOr => "|"
      | .lt => "<" | .gt => ">" | .le => "<=" | .ge => ">="
      | .shl => "<<" | .shr => ">>" | _ => "?"
    semaFail loc s!"invalid operands to binary '{opname}' (complex types support only '+', '-', '*', '/', '==' and '!=')"

/-- Binary arithmetic with at least one decimal floating operand (C23 §6.3.1.8p3-4):
    the common type is the greater-rank decimal type, an integer operand converts to the
    decimal type; a standard floating / complex operand is a constraint violation. -/
private def decimalBinop (op : AST.BinaryOp) (a b : TExpr) (loc : SrcLoc) : SemaM TExpr := do
  unless a.ty.ty.isArithmetic && b.ty.ty.isArithmetic do
    semaFail loc "invalid operands to binary operator"
  let common ←
    match usualArithDec? a.ty.ty b.ty.ty with
    | some t => pure t
    | none => semaFail loc "decimal floating operand with standard floating or complex operand"
  let commonQ := common.q
  let a' := convertArith a commonQ
  let b' := convertArith b commonQ
  match op with
  | .add => pure (mkExpr (.binary .add a' b') commonQ loc)
  | .sub => pure (mkExpr (.binary .sub a' b') commonQ loc)
  | .mul => pure (mkExpr (.binary .mul a' b') commonQ loc)
  | .div => pure (mkExpr (.binary .div a' b') commonQ loc)
  | .eq => pure (mkExpr (.cmp .eq a' b') CType.intT.q loc)
  | .ne => pure (mkExpr (.cmp .ne a' b') CType.intT.q loc)
  | .lt => pure (mkExpr (.cmp .lt a' b') CType.intT.q loc)
  | .gt => pure (mkExpr (.cmp .gt a' b') CType.intT.q loc)
  | .le => pure (mkExpr (.cmp .le a' b') CType.intT.q loc)
  | .ge => pure (mkExpr (.cmp .ge a' b') CType.intT.q loc)
  | _ =>
    let opname : String := match op with
      | .mod => "%" | .bitAnd => "&" | .bitXor => "^" | .bitOr => "|"
      | .shl => "<<" | .shr => ">>" | _ => "?"
    semaFail loc s!"invalid operands to binary '{opname}' (decimal floating types support only '+', '-', '*', '/' and the comparison operators)"
private def arithBinary (op : AST.BinaryOp) (a b : TExpr) (loc : SrcLoc) : SemaM TExpr := do
  let tags := (← get).tags
  if a.ty.ty.isDecimal || b.ty.ty.isDecimal then
    decimalBinop op a b loc
  else
  match arithOf? tags a.ty.ty, arithOf? tags b.ty.ty with
  | some aa, some ab =>
    let common := (usualArith aa ab).toCType.q
    let a' := convertArith a common
    let b' := convertArith b common
    let arith (o : BinOp) : SemaM TExpr := return mkExpr (.binary o a' b') common loc
    let cmp (o : CmpOp) : SemaM TExpr := return mkExpr (.cmp o a' b') CType.intT.q loc
    match op with
    | .add => arith .add
    | .sub => arith .sub
    | .mul => arith .mul
    | .div => arith .div
    | .mod =>
      if common.ty.isInteger then arith .mod
      else semaFail loc "invalid operands to operator '%' (integer types required)"
    | .bitAnd => arith .bitAnd
    | .bitXor => arith .bitXor
    | .bitOr => arith .bitOr
    | .lt => cmp .lt
    | .gt => cmp .gt
    | .le => cmp .le
    | .ge => cmp .ge
    | .eq => cmp .eq
    | .ne => cmp .ne
    | _ => semaFail loc "invalid arithmetic operator"
  | _, _ => semaFail loc "invalid arithmetic operands"

/-- The run-time byte size of the VLA element type behind a decayed VLA object.
    For a block-scope VLA the recorded `LocalVar.vlaSize` is the full allocation
    product `count · (row bytes)`, so stepping the decayed object advances by the
    row bytes (the tail of the outermost factor); for a pointer to a VLA row (a
    decayed VLA parameter or a `T (*)[n]` object, whose local type is already a
    pointer) the recorded size is already the row step. -/
private def vlaSizeOfLocal (id : Nat) : SemaM (Option TExpr) := do
  match (← get).fn with
  | some f =>
    match f.locals[id]? with
    | some l =>
      match l.vlaSize with
      | some e =>
        if l.ty.ty.isPointer then
          return some e
        else
          match e.kind with
          | .binary .mul _ sz => return some sz
          | _ => return some e
      | none => return none
    | none => return none
  | none => return none

def vlaElemBytesOf (p : TExpr) : SemaM (Option TExpr) := do
  match p.kind with
  | .cast .arrayDecay inner =>
    match inner.kind with
    | .var (.local id) => vlaSizeOfLocal id
    -- `a[i]` of a multi-dimensional VLA: the decayed `a[i]` is
    -- `arrayDecay (deref (ptrAdd _ _ _ _ (some sz)))` where `sz` is the row size
    -- stepped by the previous subscript; the next step is its tail (the size of
    -- the element array, the last factor of the right-nested size product)
    | .deref d =>
      match d.kind with
      | .ptrAdd _ _ _ _ (some sz) =>
        match sz.kind with
        | .binary .mul _ tail => pure (some tail)
        | _ => pure (some sz)
      | _ => return none
    | _ => return none
  -- a VLA parameter (or a pointer-to-VLA object) decays at declaration: the local's type
  -- is already `pointer to array(...)`, so there is no decay cast to look through; the
  -- rvalue conversion of the pointer lvalue wraps it in a `.lvalueToRvalue` cast
  | .cast .lvalueToRvalue inner =>
    match inner.kind with
    | .var (.local id) => vlaSizeOfLocal id
    | _ => return none
  | .var (.local id) => vlaSizeOfLocal id
  | _ => return none

/-- `p ± i` where `p` is a pointer and `i` an integer (§6.5.6p7). -/
private def ptrAddSub (op : AST.BinaryOp) (p i : TExpr) (loc : SrcLoc) : SemaM TExpr := do
  let tags := (← get).tags
  let longT : QType := CType.ptrdiffT.q
  match p.ty.ty with
  | .pointer elem =>
    match CType.sizeOf? tags elem.ty with
    | some n =>
      let i := convertInt i longT
      return .mk (.ptrAdd p i (op == AST.BinaryOp.sub) (some n) none) p.ty loc
    | none =>
      -- VLA row (§6.5.6p7): the step is the run-time row size
      match ← vlaElemBytesOf p with
      | some sz =>
        let i := convertInt i longT
        return .mk (.ptrAdd p i (op == AST.BinaryOp.sub) none (some sz)) p.ty loc
      | none => semaFail loc "arithmetic on pointer to incomplete or variable-size type"
  | _ => semaFail loc "internal: expected pointer type"

/-- Pointer arithmetic (§6.5.6): `p ± i`, `i + p`, `p - q`. -/
private def pointerArith (op : AST.BinaryOp) (a b : TExpr) (loc : SrcLoc) : SemaM TExpr := do
  let tags := (← get).tags
  let longT : QType := CType.ptrdiffT.q
  let isIntTy (e : TExpr) : Bool :=
    match arithOf? tags e.ty.ty with | some (.int _) => true | _ => false
  if a.ty.ty.isPointer && isIntTy b then
    -- `p ± i`: the integer operand is converted to `long` (§6.5.6p7)
    ptrAddSub op a b loc
  else if isIntTy a && b.ty.ty.isPointer && op == .add then
    -- `i + p` (commutative)
    ptrAddSub op b a loc
  else if a.ty.ty.isPointer && b.ty.ty.isPointer && op == .sub then
    -- `p - q`: pointee types must be compatible, ignoring qualifiers (§6.5.6p3)
    match a.ty.ty, b.ty.ty with
    | .pointer pa, .pointer pb =>
      unless compatible tags pa.unqual pb.unqual do
        semaFail loc "subtraction of pointers to incompatible types"
      match pointerElemSize tags a.ty with
      | some n =>
        return .mk (.ptrDiff a b (some n) none) longT loc
      | none =>
        -- VLA rows (§6.5.6p3): the element size is the run-time row size
        match ← vlaElemBytesOf a with
        | some sz => return .mk (.ptrDiff a b none (some sz)) longT loc
        | none => semaFail loc "subtraction of pointers to incomplete types"
    | _, _ => semaFail loc "internal: expected pointer types"
  else
    semaFail loc "invalid operands to binary operator"

/-- Relational/equality operators on pointer operands (§6.5.8, §6.5.9). -/
private def pointerCmp (op : AST.BinaryOp) (a b : TExpr) (loc : SrcLoc) : SemaM TExpr := do
  let isPtrTy (t : QType) : Bool := t.ty.isPointer || t.ty == .nullptrT
  -- a null pointer constant / `nullptr_t` operand is allowed against any pointer (§6.5.9)
  unless (isPtrTy a.ty || isNullPtrValue a) && (isPtrTy b.ty || isNullPtrValue b) do
    semaFail loc "comparison between pointer and non-pointer"
  -- null pointer constants / nullptr_t compare equal against any pointer; any two
  -- object/function pointers may be compared (§6.5.9, as in the usual implementations)
  -- a null pointer constant / `nullptr_t` side is converted to the other side's pointer
  -- type unconditionally (§6.5.9): two null constants of different kinds (e.g. `(void*)0`
  -- vs `0`) must still end up with matching IR operand types
  let a' := if !isPtrTy a.ty && isNullPtrValue a && isPtrTy b.ty then convertToPtr a b.ty else a
  let b' := if !isPtrTy b.ty && isNullPtrValue b && isPtrTy a'.ty then convertToPtr b a'.ty else b
  let o : CmpOp := match op with
    | .lt => .lt | .gt => .gt | .le => .le | .ge => .ge | .eq => .eq | _ => .ne
  return .mk (.cmp o a' b') CType.intT.q loc

/-- Binary operators on already-converted rvalue operands (§6.5.5–§6.5.14). -/
def checkBinary (h : SemaHooks) (op : AST.BinaryOp) (a b : TExpr) (loc : SrcLoc) : SemaM TExpr := do
  let _ := h
  let tags := (← get).tags
  match op with
  | .logAnd | .logOr =>
    -- §6.5.13p2/§6.5.14p2: the operands of && and || shall have scalar type
    unless (a.ty.ty.isScalar && b.ty.ty.isScalar) do
      semaFail loc "logical operator requires scalar operands"
    if op == .logAnd then
      return mkExpr (.logAnd (scalarToBool a) (scalarToBool b)) CType.intT.q loc
    else
      return mkExpr (.logOr (scalarToBool a) (scalarToBool b)) CType.intT.q loc
  | .bitAnd | .bitXor | .bitOr =>
    -- §6.5.10p2: the operands of &, ^ and | shall have integer type
    match arithOf? tags a.ty.ty, arithOf? tags b.ty.ty with
    | some (.int _), some (.int _) => arithBinary op a b loc
    | _, _ => semaFail loc "invalid operands to bitwise operators"
  | .shl | .shr =>
    -- each operand individually promoted (§6.5.10p3); the result is the promoted left type
    match arithOf? tags a.ty.ty, arithOf? tags b.ty.ty with
    | some (.int ka), some (.int kb) =>
      let kl := integerPromote ka
      let kr := integerPromote kb
      let a' := convertInt a (CType.int kl).q
      let b' := convertInt b (CType.int kr).q
      let op' : BinOp := if op == AST.BinaryOp.shl then .shl else .shr
      return mkExpr (.binary op' a' b') (CType.int kl).q loc
    | _, _ => semaFail loc "shift operands must have integer type"
  | _ =>
    -- decimal first: a decimal/complex mix is a constraint violation reported by
    -- `decimalBinop` (C23 6.3.1.8p4), not silently handled as a complex operation
    if a.ty.ty.isDecimal || b.ty.ty.isDecimal then
      decimalBinop op a b loc
    else if a.ty.ty.isComplex || b.ty.ty.isComplex then
      complexBinop op a b loc
    else if (arithOf? tags a.ty.ty).isSome && (arithOf? tags b.ty.ty).isSome then
      arithBinary op a b loc
    else if op == .add || op == .sub then
      pointerArith op a b loc
    else
      pointerCmp op a b loc

/-! ## Conversions "as if by assignment" and explicit casts -/

/-- Pointee compatibility for pointer assignment (§6.5.16.1p2 with §6.7.3p9): along array
    types the element types are compared recursively, and at every level the target may
    carry the source's qualifiers plus more, never fewer (an array's qualifiers qualify
    its elements, so they live on the element types, not on the array itself). -/
def pointeeAssignCompat (tags : TagTable) : QType → QType → Bool
  | .mk (.array ea la) qa, .mk (.array eb lb) qb =>
    qa.subset qb && lensCompatible la lb && pointeeAssignCompat tags ea eb
  | s, t => compatible tags s.unqual t.unqual && s.quals.subset t.quals

/-- Pointee compatibility for a qualifier-discard conversion: the pointees are
    compatible when their unqualified types are compatible and every qualifier
    difference is confined to the top level (deeper levels must match exactly, so
    `char *` ← `const char *` warns but `char **` ← `const char **` is an
    incompatible-pointer-types error, as in GCC). -/
def pointeeCompatDropTop (tags : TagTable) : QType → QType → Bool
  | .mk (.array ea la) _, .mk (.array eb lb) _ =>
    lensCompatible la lb && pointeeCompatDropTop tags ea eb
  | .mk (.pointer pa) _, .mk (.pointer pb) _ =>
    compatible tags pa.unqual pb.unqual && pointeeAssignCompat tags pa pb
  | s, t => compatible tags s.unqual t.unqual

/-- The assignment context, for the GCC wording of the qualifier-discard warning. -/
inductive AssignCtx where
  /-- plain assignment `=` -/
  | assign
  /-- initialization (declaration or compound-literal initializer) -/
  | init
  /-- argument passing in a prototyped call -/
  | arg (fn : Option String) (idx : Nat)
  /-- `return` -/
  | ret

def AssignCtx.word : AssignCtx → String
  | .assign => "assignment"
  | .init => "initialization"
  | .arg fn i => s!"passing argument {i} of '{fn.getD "function"}'"
  | .ret => "return"

/-- GCC-style `pedwarn (..., OPT_Wdiscarded_qualifiers, ...)`: a warning controlled by
    `-Wdiscarded-qualifiers` (on by default), an error under `-pedantic-errors`,
    `-Werror` or `-Werror=discarded-qualifiers`. -/
def qualDiscardWarn (loc : SrcLoc) (ctx : AssignCtx) (msg : String) : SemaM Unit := do
  let o ← getOpts
  if o.warn.pedanticErrors then
    reportDiag { loc := loc, msg := msg, flag := some "discarded-qualifiers",
                 severity := .error, promoted := true }
  else
    warnFlag "discarded-qualifiers" loc msg

/-- The qualifier names discarded by a pointer conversion, for the warning text. -/
def discardedQualNames (src dst : Quals) : String :=
  let names : List String :=
    (if src.const && !dst.const then ["const"] else []) ++
    (if src.volatile && !dst.volatile then ["volatile"] else []) ++
    (if src.restrict && !dst.restrict then ["restrict"] else [])
  match names with
  | [] => ""
  | [n] => n
  | _ => String.intercalate " and " names

/-- The real part of a complex value, for a complex -> real conversion; the identity
    for a real operand. -/
def complexRealPart (e : TExpr) : TExpr :=
  match complexOf e.ty with
  | some k => complexPart k e false
  | none => e

/-- Convert a real/integer rvalue to a complex type: the imaginary part is zero
    (§6.3.1.7). -/
def complexFromReal (e : TExpr) (t : QType) : SemaM TExpr := do
  match complexOf t with
  | some k =>
    let ft := floatTyOf k
    mkComplex k (convertArith e ft)
      (TExpr.mk (.floatConst { kind := k, bits := 0 }) ft e.loc) e.loc
  | none => return e

/-- Explicit cast involving complex types (§6.5.4p5, Annex G): complex -> complex
    converts both parts, complex -> real discards the imaginary part, real -> complex
    gives a zero imaginary part, complex -> `_Bool` is the zero test. -/
def convertComplexCast (e : TExpr) (t : QType) (loc : SrcLoc) : SemaM TExpr := do
  match complexOf e.ty, complexOf t with
  | some ke, some kt =>
    let ft := floatTyOf kt
    return ← mkComplex kt (convertArith (complexPart ke e false) ft)
      (convertArith (complexPart ke e true) ft) loc
  | some _, _ =>
    if t.ty == .int .bool then
      return scalarToBool e
    else
      return convertArith (complexRealPart e) t
  | none, some _ => complexFromReal e t
  | none, none => semaFail loc "invalid cast"

/-- Pointer conversion "as if by assignment" (§6.5.16.1p2 with §6.7.3p9): compatible
    pointees or `void *` on either side convert; a qualifier discard at the top level
    is a `-Wdiscarded-qualifiers` warning (GCC's default-on pedwarn), a deeper
    qualifier mismatch or an incompatible pointee is an error. -/
def convertPointerAssign (ctx : AssignCtx) (tags : TagTable) (e : TExpr) (t : QType)
    (loc : SrcLoc) : SemaM TExpr := do
  match e.ty.ty, t.ty with
  | .pointer pe, .pointer pt =>
    if pe.ty == .void || pt.ty == .void || pointeeCompatDropTop tags pe pt then
      if pe.quals.subset pt.quals then
        return mkCast .ptrToPtr e t
      else
        let qn := discardedQualNames pe.quals pt.quals
        let qw := if (qn.splitOn " and ").length > 1 then "qualifiers" else "qualifier"
        qualDiscardWarn loc ctx
          s!"{ctx.word} discards '{qn}' {qw} from pointer target type"
        return mkCast .ptrToPtr e t
    else
      semaFail loc "incompatible pointer types"
  | _, _ => semaFail loc "incompatible types in assignment"

/-- Implicit conversion "as if by assignment" (§6.5.17.2): assignment, initialisation,
    argument passing and `return`. Emits the §6.5.17.2 constraint diagnostics and the
    GCC `-Wdiscarded-qualifiers` pedwarn for pointer qualifier discards. -/
def convertAssignCtx (ctx : AssignCtx) (h : SemaHooks) (e : TExpr) (t : QType) (loc : SrcLoc) :
    SemaM TExpr := do
  let _ := h
  let tags := (← get).tags
  if e.ty == t then
    return e
  -- complex arithmetic conversions (§6.3.1.6-§6.3.1.8)
  else if e.ty.ty.isComplex then
    if t.ty.isComplex then
      let some ke := complexOf e.ty | semaFail loc "internal: complex type expected"
      let some kt := complexOf t | semaFail loc "internal: complex type expected"
      let ft := floatTyOf kt
      return ← mkComplex kt (convertArith (complexPart ke e false) ft)
        (convertArith (complexPart ke e true) ft) loc
    else if t.ty == .int .bool then
      return scalarToBool e
    else
      return convertArith (complexRealPart e) t
  else if t.ty.isComplex then
    -- real/integer -> complex: the imaginary part is zero (§6.3.1.7)
    complexFromReal e t
  else if t.ty == .int .bool && e.ty.ty.isScalar then
    return scalarToBool e
  else if e.ty.ty.isDecimal || t.ty.isDecimal then
    -- decimal floating conversions (C23 D.4 as implemented by GCC): decimal ↔ decimal
    -- (width change), decimal ↔ integer; a decimal and a standard floating type cannot
    -- be implicitly converted between each other (constraint violation, as in GCC).
    match e.ty.ty, t.ty with
    | .decimal _, .decimal _ => pure (mkCast .floatToFloat e t)
    | .decimal _, ty => if ty.isInteger then pure (mkCast .floatToInt e t)
                        else semaFail loc "incompatible types in assignment"
    | _, ty => if e.ty.ty.isInteger then pure (mkCast .intToFloat e t)
               else semaFail loc "incompatible types in assignment"
  else if e.ty.ty.isInteger && t.ty.isInteger then
    return convertInt e t
  else if e.ty.ty.isInteger && t.ty.isFloating then
    return mkCast .intToFloat e t
  else if e.ty.ty.isFloating && t.ty.isInteger then
    return mkCast .floatToInt e t
  else if e.ty.ty.isFloating && t.ty.isFloating then
    return mkCast .floatToFloat e t
  else if e.ty.ty.isPointer && t.ty.isPointer then
    convertPointerAssign ctx tags e t loc
  else match e.ty.ty, t.ty with
    | _, .pointer _ =>
      -- §6.3.2.3: a null pointer constant / `nullptr_t` converts to any pointer type.
      if isNullPtrValue e then
        return convertToPtr e t
      else
        semaFail loc "incompatible types in assignment"
    | _, _ => semaFail loc "incompatible types in assignment"

/-- Implicit conversion "as if by assignment" for the `SemaHooks` entry point
    (plain assignment context). -/
def convertAssign (h : SemaHooks) (e : TExpr) (t : QType) (loc : SrcLoc) : SemaM TExpr :=
  convertAssignCtx .assign h e t loc

/-- Explicit conversion cast `(T)e` (§6.5.4). -/
def convertCast (h : SemaHooks) (e : TExpr) (t : QType) (loc : SrcLoc) : SemaM TExpr := do
  let _ := h
  let e := rvalueOf e
  if e.ty == t then
    return e
  -- §6.3.1.6-§6.3.1.8: complex conversions (both parts, or drop the imaginary part)
  else if e.ty.ty.isComplex || t.ty.isComplex then
    convertComplexCast e t loc
  -- §6.3.1.2: any scalar → `_Bool` is the zero test, not a numeric truncation
  else if t == CType.boolT.q && e.ty.ty.isScalar then
    return toBoolOf e
  else if t.ty == .void then
    return mkCast .toVoid e t
  -- explicit casts allow every decimal <-> arithmetic conversion (C23 D.4):
  -- decimal <-> decimal (width change), decimal <-> integer, decimal <-> standard float
  else if e.ty.ty.isDecimal || t.ty.isDecimal then
    match e.ty.ty, t.ty with
    | .decimal _, .decimal _ => pure (mkCast .floatToFloat e t)
    | .decimal _, ty => if ty.isInteger then pure (mkCast .floatToInt e t)
                        else if ty.isFloating then pure (mkCast .floatToFloat e t)
                        else semaFail loc "invalid cast"
    | _, ty => if e.ty.ty.isInteger then pure (mkCast .intToFloat e t)
               else if e.ty.ty.isFloating then pure (mkCast .floatToFloat e t)
               else semaFail loc "invalid cast"
  else if e.ty.ty.isInteger && t.ty.isInteger then
    -- Stamp the node with the written cast's location: implicit conversions
    -- share their operand's location (`mkCast`), so diagnostics can tell an
    -- explicit `(T)e` from an implicit conversion by location alone.  A cast
    -- written inside a macro expansion shares the invocation's location with
    -- its operand (every expansion token carries it), so shift the column to
    -- keep the node distinguishable from an implicit conversion.
    let loc' := if loc == e.loc then { loc with col := loc.col + 1 } else loc
    let r := (convertInt e t)
    pure (TExpr.mk r.kind r.ty loc')
  else if e.ty.ty.isInteger && t.ty.isFloating then
    return mkCast .intToFloat e t
  else if e.ty.ty.isFloating && t.ty.isInteger then
    return mkCast .floatToInt e t
  else if e.ty.ty.isFloating && t.ty.isFloating then
    return mkCast .floatToFloat e t
  else if e.ty.ty == .nullptrT && t.ty.isPointer then
    return convertToPtr e t
  else if isNullPtrValue e && t.ty.isPointer then
    return convertToPtr e t
  else if e.ty.ty.isPointer && t.ty.isPointer then
    return mkCast .ptrToPtr e t
  else if e.ty.ty.isInteger && t.ty.isPointer then
    return mkCast .intToPtr e t
  else if e.ty.ty.isPointer && t.ty.isInteger then
    return mkCast .ptrToInt e t
  else
    semaFail loc "invalid cast"

end C23.Sema
