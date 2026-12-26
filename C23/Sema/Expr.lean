/-
  C23.Sema.Expr — expression checking (§6.5): primary expressions (§6.5.1: identifiers,
  constants with §6.4.4.1 type selection, string literals → static objects, `true/false/nullptr`),
  `_Generic` selections (§6.5.1.1), postfix operators (§6.5.2: subscript, calls with
  prototype/variadic argument conversion, member access incl. anonymous members and bit-fields,
  `++`/`--`, compound literals), unary operators (§6.5.3: `& * + - ~ !`, `sizeof`, `_Alignof`),
  casts (§6.5.4), conditional (§6.5.15), assignment and compound assignment (§6.5.16-17),
  comma (§6.5.17), `__builtin_va_arg`, `__builtin_offsetof` and the `__builtin_*` builtins.

  OWNER: task W2-SEXPR. STATUS: implemented.
-/
import C23.Sema.Env
import C23.Sema.Types
import C23.Sema.ExprOps
import C23.Sema.ConstEval
import C23.Sema.Decl
import C23.Lex.Literal
import C23.Lex.Literal.Decimal
import C23.Sema.GnuExpr
import C23.Sema.Atomic

namespace C23.Sema
open C23.TAST

/-! ## Small helpers -/

/-- The integer kind of an integer/enum type (enums via their underlying type). -/
private def intKindOf? (tags : TagTable) (t : CType) : Option IntKind :=
  match arithOf? tags t with
  | some (.int k) => some k
  | _ => none

/-- Integer promotion (§6.3.1.1p2) of an integer/enum rvalue of kind `k`. -/
private def promoteInt (e : TExpr) (k : IntKind) : TExpr :=
  let k' := integerPromote k
  if e.ty.ty == (CType.int k') then e else mkCast .intToInt e (CType.int k').q

/-- The integer promotion of a bit-field (§6.3.1.1p2): `int` when `int` can represent
    all its values (width < 32, or a signed field of width 32), `unsigned int` when
    `unsigned int` can (unsigned field of width 32), else the declared kind. -/
private def bitfieldPromoteKind (k : IntKind) (w : Nat) : IntKind :=
  if w < 32 then .int
  else if w == 32 then (if k.isSigned then .int else .uint)
  else k

/-- Bit-field promotion (§6.3.1.1p2) of an rvalue read from a bit-field member:
    the declared type is the node type, but value use promotes per the field width. -/
private def promoteBitfield (e : TExpr) : TExpr :=
  let bf? : Option BitField :=
    match e.kind with
    | .cast _ inner =>
        match inner.kind with
        | .member _ _ bf => bf
        | _ => none
    | _ => none
  match bf?, e.ty.ty with
  | some bf, .int k =>
      let k' := bitfieldPromoteKind k bf.width
      if k' == k then e else mkCast .intToInt e (CType.int k').q
  | _, _ => e

/-- Default argument promotions (§6.5.2.2p6, §6.3.1.1p2): integer promotions and
    `float` → `double`. -/
private def defaultPromote (tags : TagTable) (e : TExpr) : TExpr :=
  match arithOf? tags e.ty.ty with
  | some (.int k) => promoteInt e k
  | some (.float .float) => mkCast .floatToFloat e (CType.float .double).q
  | _ =>
    -- default argument promotions on complex types: `float _Complex` -> `double _Complex`
    match e.ty.ty with
    | .complex .float => mkCast .floatToFloat e (complexTyOf .double)
    | _ => e

/-- Integer constant type selection (§6.4.4.1p5). -/
private def intConstType (v : Nat) (dec : Bool) (uns : Bool) (sz : IntSize) (loc : SrcLoc) : SemaM TExpr := do
  let vi : Int := Int.ofNat v
  let pick (ks : List IntKind) : SemaM TExpr :=
    match ks.find? (fun k => k.inRange vi) with
    | some k => return intConstOf vi k loc
    | none => semaFail loc "integer constant is too large"
  match sz with
  | .none =>
    if uns then pick [.uint, .ulong, .ullong]
    else if dec then pick [.int, .long, .llong]
    else pick [.int, .uint, .long, .ulong, .llong, .ullong]
  | .long =>
    if uns then pick [.ulong, .ullong]
    else if dec then pick [.long, .llong]
    else pick [.long, .ulong, .llong, .ullong]
  | .llong =>
    if uns then pick [.ullong]
    else pick [.llong, .ullong]
  | .bitInt =>
    let sgn := !uns
    -- C23 6.4.4.1p5: the smallest width N that can represent the value; unsigned may be 1,
    -- signed needs at least 2 (sign + value bit).  Wide `_BitInt` literals go up to 65535 bits.
    let bw : Nat := if v = 0 then 0 else Nat.log2 v + 1
    let w : Nat :=
      if sgn then max 2 (bw + 1) else max 1 bw
    if w > 65535 then semaFail loc "integer constant is too large"
    else return intConstOf vi (.bitInt sgn w) loc

/-- The element kind of a string literal (§6.4.5). Before C23 (C11 §6.4.5p7) a UTF-8
    string literal has type `char[]`; only C23 gives it `char8_t` (= `unsigned char`). -/
private def strElemKind (o : LangOpts) : Encoding → IntKind
  | .plain => .char
  | .utf8 => if o.isC23 then .uchar else .char
  | .utf16 => .ushort
  | .utf32 => .uint
  | .wide => .int

private def encBytes (u : Nat) (sz : Nat) : Array UInt8 :=
  (Array.range sz).map (fun i => UInt8.ofNat ((u >>> (8 * i)) &&& 0xFF))

/-- Create the static object of a string literal (§6.4.5p6-7): array of the code-unit type with
    the terminating zero, internal linkage, in `.rodata`. Identical literals (same code-unit
    type and contents) share one object (§6.5.1p4 leaves this unspecified; merging matches
    GCC/clang and makes address arithmetic on equal literals behave as on one object). -/
private def strLitObj (enc : Encoding) (units : Array Nat) (loc : SrcLoc) : SemaM TExpr := do
  let k := strElemKind (← getOpts) enc
  let sz := k.size
  let bytes := (units.flatMap (fun u => encBytes u sz)) ++ encBytes 0 sz
  let ty : QType := QType.mk (.array (CType.int k).q (.known (units.size + 1))) {}
  let init : Option (List DataItem) := some [.bytes bytes]
  match (← get).globals.find? (fun g => g.readOnly && g.isStatic && g.ty == ty && g.init == init) with
  | some g => return TExpr.mk (.strLit g.name) ty loc
  | none =>
    let name ← freshName ".Lstr"
    addGlobal { name := name, ty := ty, align := sz, init := init, isStatic := true, readOnly := true, loc := loc }
    return TExpr.mk (.strLit name) ty loc

/-- Decode IEEE binary32/binary64 and x87 80-bit float bits to `±mant · 2^e2` with an
    integral mantissa; `none` for inf/NaN (§6.6p8: only finite values can enter an
    integer constant expression). Zero is `(false, 0, 0)`. -/
private def floatBitsValue? (f : FloatBits) : Option (Bool × Nat × Int) :=
  match f.kind with
  | .double =>
    let sign := (f.bits >>> 63) % 2 == 1
    let exp := (f.bits >>> 52) &&& 0x7FF
    let frac := f.bits &&& ((1 <<< 52) - 1)
    if exp == 0x7FF then none
    else if exp == 0 then
      if frac == 0 then some (false, 0, 0)
      else some (sign, frac, -1074)
    else some (sign, frac + (1 <<< 52), (exp - 1023 - 52 : Int))
  | .float =>
    let sign := (f.bits >>> 31) % 2 == 1
    let frac := f.bits &&& ((1 <<< 23) - 1)
    let exp := (f.bits >>> 23) &&& 0xFF
    if exp == 0xFF then none
    else if exp == 0 then
      if frac == 0 then some (false, 0, 0)
      else some (sign, frac, -149)
    else some (sign, frac + (1 <<< 23), (exp - 127 - 23 : Int))
  | .longDouble =>
    let sign := (f.bits >>> 79) % 2 == 1
    let exp := (f.bits >>> 64) &&& 0x7FFF
    let frac := f.bits &&& ((1 <<< 64) - 1)
    if exp == 0x7FFF then none
    else if exp == 0 then
      if frac == 0 then some (false, 0, 0)
      else some (sign, frac, -16382 - 63)
    else some (sign, frac, (exp - 16383 - 63 : Int))

/-- Truncate a floating constant toward zero and wrap to the integer kind `k`
    (§6.6p8: a cast of a floating constant to an integer type is a constant expression). -/
private def floatTruncToInt? (f : FloatBits) (k : IntKind) : Option Int := do
  let (neg, mant, e2) ← floatBitsValue? f
  let v : Int :=
    if mant == 0 then 0
    else if e2 ≥ 0 then (mant : Int) * (2 : Int) ^ e2.toNat
    else (mant : Int) / (2 : Int) ^ (-e2).toNat
  pure (k.wrap (if neg then -v else v))

/-- Fold a `.floatToInt` cast of a floating constant into an integer constant, so that
    it can take part in integer constant expressions (§6.6p8); other nodes unchanged. -/
private def foldFloatToIntCast (c : TExpr) (loc : SrcLoc) : TExpr :=
  match c.kind with
  | .cast .floatToInt x =>
    match c.ty.ty, x.kind with
    | .int k, .floatConst fb =>
      match floatTruncToInt? fb k with
      | some v => intConstOf v k loc
      | none => c
    | _, _ => c
  | _ => c

/-! ## Member lookup -/

/-- Find a member by name in a record, walking through anonymous struct/union members
    (§6.7.2.1p13); returns the member and its byte offset relative to the record start. -/
private partial def findMember (tags : TagTable) (ti : TagInfo) (name : String) :
    Option (Nat × Member) :=
  ti.members.findSome? (fun m =>
    match m.name with
    | some n => if n == name then some (m.offset, m) else none
    | none =>
      match m.ty.ty with
      | .struct id | .union id =>
        match tags[id]? with
        | some sub => (findMember tags sub name).map (fun (off, m') => (off + m.offset, m'))
        | none => none
      | _ => none)

/-- Is the pointee type complete (§6.2.5)? Records must be defined; every other type is. -/
private def pointeeComplete (tags : TagTable) (t : CType) : SemaM Bool := do
  match t with
  | .struct id | .union id =>
    match tags[id]? with
    | some ti => pure ti.complete
    | none => pure false
  | _ => pure true

/-! ## Modifiable lvalues (§6.3.2.1p1, §6.5.16p2) -/

/-- Does the type contain a const-qualified subobject? A struct/union with a (possibly
    nested) const member, or an array of such elements (§6.3.2.1p1). -/
private partial def hasConstSubobject (tags : TagTable) (t : CType) : Bool :=
  match t with
  | .struct id | .union id =>
    match tags[id]? with
    | none => true   -- incomplete: be conservative
    | some ti => ti.members.any (fun m => m.ty.quals.const || hasConstSubobject tags m.ty.ty)
  | .array elem _ => elem.quals.const || hasConstSubobject tags elem.ty
  | _ => false

/-- The left operand of assignment, compound assignment and `++`/`--` must be a *modifiable*
    lvalue: not const-qualified, and not a struct/union with a const member. -/
private def checkModifiable (tags : TagTable) (e : TExpr) (loc : SrcLoc) : SemaM Unit :=
  if e.ty.quals.const || hasConstSubobject tags e.ty.ty then
    throw { loc := loc, msg := "assignment of read-only object" }
  else pure ()

/-! ## Sub-expressions -/

/-- `_Generic` selection (§6.5.1.1): the controlling expression (not evaluated) is matched
    against the associated types; exactly one must be compatible, else `default`. -/
private def checkGeneric (h : SemaHooks) (ctrl : AST.Expr)
    (assocs : List (Option AST.TypeName × AST.Expr)) (loc : SrcLoc) : SemaM TExpr := do
  let c ← h.rvalue ctrl
  let cty := c.ty.unqual
  let tags := (← get).tags
  let mut hits : List AST.Expr := []
  let mut deflt : Option AST.Expr := none
  for (tn, ex) in assocs do
    match tn with
    | some t =>
      let ty ← h.typeName t
      -- §6.5.1.1p2: the type in a generic association shall be a complete object type
      if ty.ty == .void then semaFail loc "generic association cannot have 'void' type"
      if compatible tags cty ty then hits := ex :: hits
    | none =>
      if deflt.isSome then semaFail loc "multiple default associations in _Generic"
      deflt := some ex
  match hits with
  | [ex] => h.rvalue ex
  | [] =>
    match deflt with
    | some ex => h.rvalue ex
    | none => semaFail loc "no matching association in _Generic"
  | _ => semaFail loc "more than one matching type in _Generic"

/-- Unary operators (§6.5.3): `+ - ~ !`, `&`, `*`, prefix/postfix `++`/`--`. -/
private def checkUnary (h : SemaHooks) (op : AST.UnaryOp) (a : AST.Expr) (loc : SrcLoc) :
    SemaM TExpr := do
  let tags := (← get).tags
  match op with
  | .plus =>
    let te ← h.rvalue a
    unless (arithOf? tags te.ty.ty).isSome || te.ty.ty.isComplex || te.ty.ty.isDecimal do
      semaFail loc "unary '+' requires arithmetic type"
    pure (defaultPromote tags te)
  | .neg =>
    -- C23 §6.5.3.3: unary `-` on a floating operand negates the value (keeping `-0.0`),
    -- on an integer operand it is the two's-complement negation of the promoted type.
    let te ← h.rvalue a
    if te.ty.ty.isDecimal then
      -- decimal: exact sign-bit flip (a decimal constant folds to a constant)
      match te with
      | .mk (.decConst k bits) _ _ =>
        let fmt : C23.Lex.Literal.Decimal.Fmt := match k with
          | .d32 => .df | .d64 => .dd | .d128 => .dl
        pure (mkExpr (.decConst k (C23.Lex.Literal.Decimal.negate fmt bits)) te.ty loc)
      | _ => pure (mkExpr (.unary .neg te) te.ty loc)
    else
    match arithOf? tags te.ty.ty with
    | none =>
      -- `-z` negates both parts (exact sign flip of a constant part, keeping ±0.0)
      match complexOf te.ty with
      | some k =>
        let neg (x : TExpr) : TExpr :=
          match x.kind with
          | .floatConst fb => TExpr.mk (.floatConst { kind := fb.kind, bits := floatNeg fb.kind fb.bits }) x.ty x.loc
          | _ => mkExpr (.unary .neg x) x.ty x.loc
        pure (mkComplexP k (neg (complexPart k te false)) (neg (complexPart k te true)) te.loc)
      | none => semaFail loc "unary '-' requires arithmetic type"
    | some (.int k) =>
      let te := promoteInt te k
      pure (mkExpr (.unary .neg te) te.ty loc)
    | some (.float _) =>
      -- Negating a floating constant is exact sign-bit flip (keeps `-0.0`); a non-constant
      -- operand falls back to `0 - x`, which the backend already lowers correctly.
      match te.kind with
      | .floatConst fb =>
        let mask : Nat := match fb.kind with
          | .float => 0x80000000
          | .double => 0x8000000000000000
          | .longDouble => 0x80000000000000000000
        pure (mkExpr (.floatConst { kind := fb.kind, bits := fb.bits ^^^ mask }) te.ty loc)
      | _ => pure (mkExpr (.unary .neg te) te.ty loc)
  | .bitNot =>
    let te ← h.rvalue a
    match intKindOf? tags te.ty.ty with
    | none => semaFail loc "unary '~' requires integer type"
    | some k =>
      let te := promoteInt te k
      pure (mkExpr (.unary .bitNot te) te.ty loc)
  | .logNot =>
    -- `!x` has type `int` and the value `x == 0` (§6.5.3.4p5)
    let te ← h.rvalue a
    unless te.ty.ty.isScalar do semaFail loc "unary '!' requires scalar type"
    pure (mkExpr (.unary .logNot (scalarToBool te)) CType.intT.q loc)
  | .deref =>
    let te ← h.rvalue a
    match te.ty.ty with
    | .pointer elem =>
      if elem.ty == .void then semaFail loc "dereferencing 'void *' pointer"
      -- §6.5.3.2p4: the pointee shall be a complete object type (or a function type)
      unless ← pointeeComplete tags elem.ty do
        semaFail loc "dereferencing pointer to incomplete type"
      pure (TExpr.mk (.deref te) elem loc)
    | _ => semaFail loc "cannot dereference a non-pointer"
  | .addrOf =>
    let te ← h.expr a
    match te.kind with
    | .deref inner => pure inner   -- `&*p` is `p` (§6.5.3.2p4)
    | _ =>
      -- §6.5.3.2p3: & shall not be applied to a bit-field
      match te.kind with
      | .member _ _ (some _) => semaFail loc "cannot take the address of a bit-field"
      | _ => pure ()
      -- §6.7.1p6: the address of an object declared with register shall not be taken
      match te.kind with
      | .var (.local id) =>
        if let some f := (← get).fn then
          if f.locals[id]?.map (·.isRegister) == some true then
            semaFail loc "address of register variable requested"
      | _ => pure ()
      match te.ty.ty with
      | .func .. => pure (TExpr.mk (.addrOf te) (CType.pointer te.ty).q loc)
      | _ =>
        unless te.isLvalue do semaFail loc "cannot take the address of an rvalue"
        pure (TExpr.mk (.addrOf te) (CType.pointer te.ty).q loc)
  | .preInc | .preDec | .postInc | .postDec =>
    let te ← h.expr a
    unless te.isLvalue do semaFail loc "lvalue required as increment/decrement operand"
    checkModifiable tags te loc
    unless (arithOf? tags te.ty.ty).isSome || te.ty.ty.isPointer || te.ty.ty.isComplex ||
        te.ty.ty.isDecimal do
      semaFail loc "increment/decrement of non-arithmetic type"
    if te.ty.ty.isComplex then
      pedWarn loc "ISO C does not support '++' and '--' on complex types"
    let delta : Nat ←
      match te.ty.ty with
      | .pointer elem =>
        match CType.sizeOf? tags elem.ty with
        | some n => pure n
        | none => semaFail loc "arithmetic on pointer to incomplete type"
      | _ => pure 1
    let pre := op == .preInc || op == .preDec
    let inc := op == .preInc || op == .postInc
    pure (mkExpr (.incDec pre inc te delta) te.ty.unqual loc)

/-- Simple assignment `a = b` (§6.5.16.2). -/
private def checkAssign (h : SemaHooks) (target value : AST.Expr) (loc : SrcLoc) :
    SemaM TExpr := do
  let lhs ← h.expr target
  unless lhs.isLvalue do semaFail loc "expression is not assignable"
  match lhs.ty.ty with
  | .array .. | .func .. => semaFail loc "expression is not assignable"
  | _ => pure ()
  checkModifiable (← get).tags lhs loc
  let rhs ← convertAssignCtx .assign h (← h.rvalue value) lhs.ty.unqual loc
  pure (mkExpr (.assign lhs rhs) lhs.ty.unqual loc)

/-- The TAST binary operator of a compound assignment (only the arithmetic/bitwise/shift
    operators can appear in `op=`). -/
private def assignBinOp : AST.BinaryOp → BinOp
  | .mul => .mul | .div => .div | .mod => .mod
  | .add => .add | .sub => .sub | .shl => .shl | .shr => .shr
  | .bitAnd => .bitAnd | .bitXor => .bitXor | .bitOr => .bitOr
  | _ => .add   -- unreachable: comparisons/logical never appear in compound assignment

/-- Compound assignment `a op= b` (§6.5.16.2p3): compute in the common type, convert back. -/
private def checkCompoundAssign (h : SemaHooks) (op : AST.BinaryOp) (lhs : TExpr)
    (value : AST.Expr) (loc : SrcLoc) : SemaM TExpr := do
  let tags := (← get).tags
  let rhs ← h.rvalue value
  match lhs.ty.ty with
  | .pointer elem =>
    unless op == .add || op == .sub do semaFail loc "invalid compound assignment to pointer"
    match CType.sizeOf? tags elem.ty with
    | some n =>
      let rhs' := convertInt rhs CType.ptrdiffT.q
      let b : BinOp := if op == .add then .add else .sub
      pure (mkExpr (.compoundAssign b lhs rhs' CType.ptrdiffT.q (some n)) lhs.ty.unqual loc)
    | none => semaFail loc "arithmetic on pointer to incomplete type"
  | _ =>
    if lhs.ty.ty.isComplex then
      unless op == .add || op == .sub || op == .mul || op == .div do
        semaFail loc "invalid operands to compound assignment"
      let sum ← complexBinop op lhs rhs loc
      let sum' ← h.convertAssign sum lhs.ty.unqual loc
      pure (mkExpr (.assign lhs sum') lhs.ty.unqual loc)
    else if lhs.ty.ty.isDecimal then
      unless op == .add || op == .sub || op == .mul || op == .div do
        semaFail loc "invalid operands to compound assignment"
      match usualArithDec? lhs.ty.ty rhs.ty.ty with
      | some comp =>
        let compTy := comp.q
        pure (mkExpr (.compoundAssign (assignBinOp op) (convertArith lhs compTy)
          (convertArith rhs compTy) compTy none) lhs.ty.unqual loc)
      | none => semaFail loc "decimal floating operand with standard floating or complex operand"
    else
      match arithOf? tags lhs.ty.ty, arithOf? tags rhs.ty.ty with
      | some la, some rb =>
        let comp : ArithType ←
          match op with
          | .shl | .shr =>
            match la with
            | .int k => pure (.int (integerPromote k))
            | _ => semaFail loc "shift operands must have integer type"
          | _ =>
            let c := usualArith la rb
            match op with
            | .mod | .bitAnd | .bitXor | .bitOr =>
              match c with
              | .int _ => pure c
              | _ => semaFail loc "invalid operands to compound assignment"
            | _ => pure c
        let compTy := comp.toCType.q
        pure (mkExpr (.compoundAssign (assignBinOp op) (convertArith lhs compTy) (convertArith rhs compTy) compTy none)
          lhs.ty.unqual loc)
      | _, _ => semaFail loc "invalid operands to compound assignment"

/-- Result type of `t : e` (§6.5.15): identical types, usual arithmetic conversions,
    compatible pointers (composite), `void *` against any pointer, null pointer constants. -/
private def condResultType (tags : TagTable) (tv ev : TExpr) (loc : SrcLoc) : SemaM QType := do
  if tv.ty == ev.ty then
    -- §6.5.15: identical arithmetic types still undergo the usual arithmetic
    -- conversions, i.e. the integer promotions apply first (§6.3.1.8)
    match arithOf? tags tv.ty.ty with
    | some (.int k) => return (CType.int (integerPromote k)).q
    | _ => return tv.ty
  if tv.ty.ty.isComplex || ev.ty.ty.isComplex then
    let k : FloatKind :=
      match complexOf tv.ty, complexOf ev.ty with
      | some x, some y => complexCommonKind x y
      | some x, none => match realFloatOf ev.ty with | some kr => complexCommonKind x kr | none => x
      | none, some y => match realFloatOf tv.ty with | some kr => complexCommonKind y kr | none => y
      | none, none => .double
    return complexTyOf k
  if tv.ty.ty.isDecimal || ev.ty.ty.isDecimal then
    match usualArithDec? tv.ty.ty ev.ty.ty with
    | some t => return t.q
    | none => semaFail loc "decimal floating operand with standard floating or complex operand"
  match arithOf? tags tv.ty.ty, arithOf? tags ev.ty.ty with
  | some a, some b => return (usualArith a b).toCType.q
  | _, _ =>
    if isNullPtrValue tv then return ev.ty
    else if isNullPtrValue ev then return tv.ty
    else
      match tv.ty.ty, ev.ty.ty with
      | .pointer pa, .pointer pb =>
        if compatible tags pa.unqual pb.unqual then return composite tags tv.ty ev.ty
        else if pa.ty == .void then return tv.ty
        else if pb.ty == .void then return ev.ty
        else semaFail loc "incompatible conditional operand types"
      | _, _ => semaFail loc "incompatible conditional operand types"

/-- Conditional operator `c ? t : e` (§6.5.15). -/
private def checkCond3 (h : SemaHooks) (c t e : AST.Expr) (loc : SrcLoc) : SemaM TExpr := do
  let cv ← h.rvalue c
  unless cv.ty.ty.isScalar do semaFail loc "conditional expression requires a scalar condition"
  let c' := scalarToBool cv
  let tv ← h.rvalue t
  let ev ← h.rvalue e
  let ty ← condResultType (← get).tags tv ev loc
  let conv (dst : QType) (x : TExpr) : SemaM TExpr :=
    if x.ty == dst then pure x
    -- FIX-P2-MAN103: a null pointer constant only becomes a pointer when the result type is not
    -- arithmetic; in `c ? 1.5 : 0` the literal 0 is an ordinary arithmetic operand (§6.5.15p5).
    else if isNullPtrValue x && !dst.ty.isArithmetic then pure (convertToPtr x dst)
    else if (complexOf dst).isSome || x.ty.ty.isComplex then convertComplexCast x dst loc
    else pure (convertArith x dst)
  pure (mkExpr (.cond c' (← conv ty tv) (← conv ty ev)) ty loc)

/-- The `va_list` argument of a varargs builtin: either a pointer (the decayed
    `struct __va_list_tag[1]` array form) or the `__builtin_va_list` object itself
    (a struct), whose address is taken. -/
private def vaPtr (h : SemaHooks) (a : AST.Expr) (loc : SrcLoc) : SemaM TExpr := do
  let te ← h.expr a
  match te.ty.ty with
  | .struct _ =>
    unless te.isLvalue do semaFail loc "va_list argument must be an lvalue"
    return mkExpr (.addrOf te) (CType.pointer te.ty).q loc
  | _ =>
    let te := rvalueOf te
    match te.ty.ty with
    | .pointer _ => return te
    | _ => semaFail loc "va_list argument must be a pointer or a va_list object"

/-- The `__builtin_`-prefixed library functions the front end recognizes: a call is
    rewritten to a call of the same-name library function (GCC-compatible). -/
def libBuiltinNames : List String :=
  ["memcpy", "memmove", "memset", "memcmp", "memchr", "strlen", "strcpy", "strncpy",
   "strcat", "strncat", "strcmp", "strncmp", "strchr", "strrchr", "strspn", "strcspn",
   "abs", "labs", "llabs",
   "fabs", "fabsf", "fabsl", "sqrt", "sqrtf", "sqrtl",
   "sin", "sinf", "sinl", "cos", "cosf", "cosl",
   "exp", "expf", "expl", "log", "logf", "logl",
   "pow", "powf", "powl", "fmod", "fmodf", "fmodl",
   "floor", "floorf", "floorl", "ceil", "ceilf", "ceill",
   "copysign", "copysignf", "copysignl"]

/-- The library function behind a `__builtin_<libfunc>` call, when recognized. -/
def libBuiltinPlain? (name : String) : Option String :=
  if name.startsWith "__builtin_" then
    let s := name.drop 10
    if libBuiltinNames.contains s then some s else none
  else none

/-- The prototype assumed for a `__builtin_<libfunc>` used without a visible declaration
    (freestanding programs that do not include the header). -/
def libBuiltinProto (name : String) : Option (QType × List QType) :=
  let vp : QType := (CType.pointer CType.void.q).q
  let cvp : QType := (CType.pointer (QType.mk CType.void { const := true })).q
  let cp : QType := (CType.pointer (CType.int .char).q).q
  let ccp : QType := (CType.pointer (QType.mk (CType.int .char) { const := true })).q
  let i : QType := CType.intT.q
  let l : QType := CType.longT.q
  let ll : QType := (CType.int .llong).q
  let z : QType := CType.sizeT.q
  let d : QType := (CType.float .double).q
  let f : QType := (CType.float .float).q
  let ld : QType := (CType.float .longDouble).q
  match name with
  | "memcpy" => some (vp, [vp, cvp, z])
  | "memmove" => some (vp, [vp, cvp, z])
  | "memset" => some (vp, [vp, i, z])
  | "memcmp" => some (i, [cvp, cvp, z])
  | "memchr" => some (vp, [cvp, i, z])
  | "strlen" => some (z, [ccp])
  | "strcpy" => some (cp, [cp, ccp])
  | "strncpy" => some (cp, [cp, ccp, z])
  | "strcat" => some (cp, [cp, ccp])
  | "strncat" => some (cp, [cp, ccp, z])
  | "strcmp" => some (i, [ccp, ccp])
  | "strncmp" => some (i, [ccp, ccp, z])
  | "strchr" => some (cp, [ccp, i])
  | "strrchr" => some (cp, [ccp, i])
  | "abs" => some (i, [i])
  | "labs" => some (l, [l])
  | "llabs" => some (ll, [ll])
  | "fabs" => some (d, [d])
  | "fabsf" => some (f, [f])
  | "fabsl" => some (ld, [ld])
  | "sqrt" => some (d, [d])
  | "sqrtf" => some (f, [f])
  | "sqrtl" => some (ld, [ld])
  | "sin" => some (d, [d]) | "sinf" => some (f, [f]) | "sinl" => some (ld, [ld])
  | "cos" => some (d, [d]) | "cosf" => some (f, [f]) | "cosl" => some (ld, [ld])
  | "exp" => some (d, [d]) | "expf" => some (f, [f]) | "expl" => some (ld, [ld])
  | "log" => some (d, [d]) | "logf" => some (f, [f]) | "logl" => some (ld, [ld])
  | "pow" => some (d, [d, d]) | "powf" => some (f, [f, f]) | "powl" => some (ld, [ld, ld])
  | "fmod" => some (d, [d, d]) | "fmodf" => some (f, [f, f]) | "fmodl" => some (ld, [ld, ld])
  | "copysign" => some (d, [d, d])
  | "copysignf" => some (f, [f, f])
  | "copysignl" => some (ld, [ld, ld])
  | _ => none

/-- `__builtin_*` calls (docs/DESIGN.md §Builtins); the callee identifier is not declared. -/
private def checkBuiltinCall (h : SemaHooks) (name : String) (args : List AST.Expr)
    (loc : SrcLoc) : SemaM TExpr := do
  let rvs : List TExpr ← args.mapM (fun a => h.rvalue a)
  let voidT : QType := CType.void.q
  let need (n : Nat) : SemaM Unit :=
    if rvs.length != n then semaFail loc s!"'{name}' expects {n} argument(s)" else pure ()
  let needPtr (e : TExpr) : SemaM Unit :=
    match e.ty.ty with
    | .pointer _ => pure ()
    | _ => semaFail loc s!"'{name}' expects a pointer argument"
  let needInt (e : TExpr) : SemaM Unit :=
    if e.ty.ty.isInteger then pure () else semaFail loc s!"'{name}' expects an integer argument"
  match name with
  | "__builtin_va_start" =>
    if rvs.length < 1 || rvs.length > 2 then
      semaFail loc "'__builtin_va_start' expects 1 or 2 arguments"
    let ap ← vaPtr h args[0]! loc
    pure (TExpr.mk (.builtin .vaStart [ap]) voidT loc)
  | "__builtin_va_end" =>
    need 1
    let ap ← vaPtr h args[0]! loc
    pure (TExpr.mk (.builtin .vaEnd [ap]) voidT loc)
  | "__builtin_va_copy" =>
    need 2
    let d ← vaPtr h args[0]! loc
    let s ← vaPtr h args[1]! loc
    pure (TExpr.mk (.builtin .vaCopy [d, s]) voidT loc)
  | "__builtin_alloca" =>
    need 1; needInt rvs[0]!
    let sz := convertInt rvs[0]! CType.sizeT.q
    pure (TExpr.mk (.builtin .alloca [sz]) (CType.pointer CType.void.q).q loc)
  | "__builtin_expect" =>
    need 2
    pure (convertInt rvs[0]! CType.longT.q)
  | "__builtin_unreachable" =>
    need 0
    pure (TExpr.mk (.builtin .unreachable []) voidT loc)
  | "__builtin_trap" =>
    need 0
    pure (TExpr.mk (.builtin .trap []) voidT loc)
  | "__builtin_add_overflow" | "__builtin_sub_overflow" | "__builtin_mul_overflow" =>
    need 3; needInt rvs[0]!; needInt rvs[1]!
    match rvs[2]!.ty.ty with
    | .pointer (.mk (.int _) _) => pure ()
    | _ => semaFail loc s!"'{name}' expects a pointer to an integer type"
    let b : Builtin := match name with
      | "__builtin_add_overflow" => .addOverflow
      | "__builtin_sub_overflow" => .subOverflow
      | _ => .mulOverflow
    pure (TExpr.mk (.builtin b rvs) CType.boolT.q loc)
  | "__builtin_bswap16" =>
    need 1; needInt rvs[0]!
    let t := (CType.int .ushort).q
    pure (TExpr.mk (.builtin .bswap16 [convertInt rvs[0]! t]) t loc)
  | "__builtin_bswap32" =>
    need 1; needInt rvs[0]!
    let t := (CType.int .uint).q
    pure (TExpr.mk (.builtin .bswap32 [convertInt rvs[0]! t]) t loc)
  | "__builtin_bswap64" =>
    need 1; needInt rvs[0]!
    let t := (CType.int .ulong).q
    pure (TExpr.mk (.builtin .bswap64 [convertInt rvs[0]! t]) t loc)
  | "__builtin_clz" | "__builtin_clzl" | "__builtin_clzll"
  | "__builtin_ctz" | "__builtin_ctzl" | "__builtin_ctzll"
  | "__builtin_popcount" | "__builtin_popcountl" | "__builtin_popcountll"
  | "__builtin_parity" | "__builtin_parityl" | "__builtin_parityll" =>
    -- GCC converts any integer argument to the parameter type (unsigned int / unsigned long /
    -- unsigned long long, by the name suffix) and returns `int`. The unsuffixed names always
    -- take an `unsigned int` parameter, so a 64-bit argument is truncated to 32 bits.
    need 1
    needInt rvs[0]!
    let ty : QType :=
      if name.endsWith "ll" then (CType.int .ullong).q
      else if name.endsWith "l" then CType.ulongT.q
      else (CType.int .uint).q
    let b : Builtin :=
      if name.startsWith "__builtin_clz" then .clz
      else if name.startsWith "__builtin_ctz" then .ctz
      else if name.startsWith "__builtin_popcount" then .popcount
      else .parity
    pure (TExpr.mk (.builtin b [convertInt rvs[0]! ty]) CType.intT.q loc)
  | "__builtin_ffs" | "__builtin_ffsl" | "__builtin_ffsll" =>
    -- `int ffs(int)` / `ffsl(long)` / `ffsll(long long)`: 0 when x = 0, else 1 + ctz(x)
    need 1
    let ty : QType :=
      if name.endsWith "ll" then (CType.int .llong).q
      else if name.endsWith "l" then CType.longT.q
      else CType.intT.q
    needInt rvs[0]!
    pure (TExpr.mk (.builtin .ffs [convertInt rvs[0]! ty]) CType.intT.q loc)
  | "__builtin_frame_address" | "__builtin_return_address" =>
    need 1
    match rvs[0]!.ty.ty with
    | .int _ => pure ()
    | _ => semaFail loc s!"'{name}' expects an integer constant argument"
    match evalInt? rvs[0]! with
    | some v =>
      if v < 0 then
        semaFail loc s!"'{name}' expects a non-negative integer constant argument"
      else
        pure ()
    | none => semaFail loc s!"the argument of '{name}' must be an integer constant"
    pure (TExpr.mk (.builtin (if name == "__builtin_frame_address" then .frameAddress else .returnAddress)
      [rvs[0]!]) (CType.pointer CType.void.q).q loc)
  | "__builtin_prefetch" =>
    -- `__builtin_prefetch(addr [, rw [, locality]])`: addr is a pointer (converted to
    -- `const void *`), rw an integer constant 0/1, locality an integer constant 0..3; void
    if rvs.length < 1 || rvs.length > 3 then
      semaFail loc "'__builtin_prefetch' expects 1 to 3 arguments"
    if !(rvs[0]!.ty.ty matches .pointer _) && !isNullPtrValue rvs[0]! then
      semaFail loc "'__builtin_prefetch' expects a pointer argument"
    let cvp : QType := (CType.pointer (QType.mk CType.void { const := true })).q
    let addr := if rvs[0]!.ty.ty matches .pointer _ then mkCast .ptrToPtr rvs[0]! cvp
      else convertToPtr rvs[0]! cvp
    if rvs.length >= 2 then
      match evalInt? rvs[1]! with
      | some v => if v == 0 || v == 1 then pure () else semaFail loc "'__builtin_prefetch' argument 2 must be an integer constant 0 or 1"
      | none => semaFail loc "'__builtin_prefetch' argument 2 must be an integer constant"
    if rvs.length >= 3 then
      match evalInt? rvs[2]! with
      | some v => if v >= 0 && v <= 3 then pure () else semaFail loc "'__builtin_prefetch' argument 3 must be an integer constant 0..3"
      | none => semaFail loc "'__builtin_prefetch' argument 3 must be an integer constant"
    pure (TExpr.mk (.builtin .prefetch [addr]) voidT loc)
  | "__builtin_inf" | "__builtin_huge_val" =>
    need 0
    pure (TExpr.mk (.floatConst { kind := .double, bits := 0x7FF0000000000000 })
      (QType.mk (.float .double) {}) loc)
  | "__builtin_inff" | "__builtin_huge_valf" =>
    need 0
    pure (TExpr.mk (.floatConst { kind := .float, bits := 0x7F800000 })
      (QType.mk (.float .float) {}) loc)
  | "__builtin_infl" | "__builtin_huge_vall" =>
    need 0
    pure (TExpr.mk (.floatConst { kind := .longDouble, bits := 0x7FFF8000000000000000 })
      (QType.mk (.float .longDouble) {}) loc)
  | "__builtin_nan" | "__builtin_nanf" | "__builtin_nanl"
  | "__builtin_nans" | "__builtin_nansf" | "__builtin_nansl" =>
    -- quiet / signaling NaN constant; the string argument selects a payload (ignored here)
    need 1
    let ld := name.endsWith "l"
    let fl := name.endsWith "f" && !ld
    let sgn := name.startsWith "__builtin_nans"
    let (k, bits) : FloatKind × Nat :=
      if ld then (.longDouble, if sgn then 0x7FFF8000000000000001 else 0x7FFFC000000000000000)
      else if fl then (.float, if sgn then 0x7F800001 else 0x7FC00000)
      else (.double, if sgn then 0x7FF0000000000001 else 0x7FF8000000000000)
    pure (TExpr.mk (.floatConst { kind := k, bits := bits }) (QType.mk (.float k) {}) loc)
  | "__builtin_infd32" | "__builtin_infd64" | "__builtin_infd128"
  | "__builtin_nand32" | "__builtin_nand64" | "__builtin_nand128"
  | "__builtin_nansd32" | "__builtin_nansd64" | "__builtin_nansd128" =>
    -- decimal infinity / quiet NaN / signaling NaN constants in BID encoding (FIX-P2-MAN102:
    -- `DEC_INFINITY`, `DEC_NAN`, `DECn_SNAN`); the NaN payload string is ignored
    let isInf := name.startsWith "__builtin_infd"
    need (if isInf then 0 else 1)
    let k : DecKind :=
      if name.endsWith "d32" then .d32 else if name.endsWith "d64" then .d64 else .d128
    let top : Nat :=
      if isInf then 0x78 else if name.startsWith "__builtin_nansd" then 0x7E else 0x7C
    for n in dfpHelpers do
      noteReferenced n
    pure (TExpr.mk (.decConst k (top * 2 ^ (8 * k.size - 8))) (CType.decimal k).q loc)
  | "__builtin_constant_p" =>
    -- GCC extension: 1 when the argument is a compile-time constant expression
    need 1
    let a := rvs[0]!
    let isStrLit (e : TExpr) : Bool := e.kind matches .strLit _
    let isConst : Bool :=
      (evalInt? a).isSome ||
      match a.kind with
      | .floatConst _ | .strLit _ => true
      | .cast .arrayDecay inner => isStrLit inner
      | .addrOf inner => isStrLit inner
      | _ => false
    pure (mkExpr (.intConst (if isConst then 1 else 0)) CType.intT.q loc)
  | "__builtin_complex" =>
    -- C23 7.28 (CMPLX's underlying builtin): both arguments must have the same real
    -- floating type; the result is the complex type of that kind.
    need 2
    match realFloatOf rvs[0]!.ty, realFloatOf rvs[1]!.ty with
    | some ka, some kb =>
      if ka != kb then
        semaFail loc "arguments of '__builtin_complex' have different types"
      else
        let ft := floatTyOf ka
        pure (mkComplexP ka (convertArith rvs[0]! ft) (convertArith rvs[1]! ft) loc)
    | _, _ => semaFail loc "'__builtin_complex' expects two arguments of a real floating type"
  | "__builtin_isgreater" | "__builtin_isgreaterequal" | "__builtin_isless"
  | "__builtin_islessequal" | "__builtin_islessgreater" | "__builtin_isunordered" =>
    -- Quiet-comparison builtins (the `__builtin_isless` family): both arguments must be
    -- of real floating type; the comparison is performed in the common real type and must
    -- not raise FE_INVALID for a NaN argument.  The `x == x` / `y == y` guards are quiet
    -- equality tests, so the result is 0 when either argument is a NaN.  Each argument is
    -- evaluated exactly once (the statement expression binds it to a synthetic local).
    need 2
    match realFloatOf rvs[0]!.ty, realFloatOf rvs[1]!.ty with
    | some ka, some kb =>
      let ft := floatTyOf (complexCommonKind ka kb)
      let tags := (← get).tags
      let x := convertArith rvs[0]! ft
      let y := convertArith rvs[1]! ft
      let id0 ← newLocal { name := ".Lcl", ty := ft, align := (ft.alignOf? tags).getD 1, loc := loc }
      let id1 ← newLocal { name := ".Lcl", ty := ft, align := (ft.alignOf? tags).getD 1, loc := loc }
      let v0 := mkExpr (.var (.local id0)) ft loc
      let v1 := mkExpr (.var (.local id1)) ft loc
      let q0 := mkExpr (.cmp .eq v0 v0) CType.intT.q loc
      let q1 := mkExpr (.cmp .eq v1 v1) CType.intT.q loc
      let guard := mkExpr (.logAnd q0 q1) CType.intT.q loc
      let res ←
        match name with
        | "__builtin_isgreater" =>
          pure (mkExpr (.logAnd guard (mkExpr (.cmp .gt v0 v1) CType.intT.q loc)) CType.intT.q loc)
        | "__builtin_isgreaterequal" =>
          pure (mkExpr (.logAnd guard (mkExpr (.cmp .ge v0 v1) CType.intT.q loc)) CType.intT.q loc)
        | "__builtin_isless" =>
          pure (mkExpr (.logAnd guard (mkExpr (.cmp .lt v0 v1) CType.intT.q loc)) CType.intT.q loc)
        | "__builtin_islessequal" =>
          pure (mkExpr (.logAnd guard (mkExpr (.cmp .le v0 v1) CType.intT.q loc)) CType.intT.q loc)
        | "__builtin_islessgreater" =>
          pure (mkExpr (.logAnd guard (mkExpr (.cmp .ne v0 v1) CType.intT.q loc)) CType.intT.q loc)
        | "__builtin_isunordered" =>
          pure (mkExpr (.logOr (mkExpr (.cmp .ne v0 v0) CType.intT.q loc)
              (mkExpr (.cmp .ne v1 v1) CType.intT.q loc)) CType.intT.q loc)
        | _ => semaFail loc "unreachable quiet-comparison builtin"
      let node := mkExpr (.stmtExpr
        [.declLocal id0 (some (TInit.mk false [InitItem.store 0 x none])),
         .declLocal id1 (some (TInit.mk false [InitItem.store 0 y none]))]
        (some res)) CType.intT.q loc
      pure node
    | _, _ => semaFail loc s!"'{name}' expects two arguments of a real floating type"

  | _ => semaFail loc s!"unknown builtin '{name}'"

/-- Function calls (§6.5.2.2): prototype conversions for fixed parameters, default argument
    promotions for variadic arguments; `__builtin_*` interception. -/
private partial def checkCall (h : SemaHooks) (f : AST.Expr) (args : List AST.Expr) (loc : SrcLoc) :
    SemaM TExpr := do
  match f with
  | .ident n _ =>
    if n.startsWith "__builtin_" then
      let ent ← lookupOrd n
      if ent.isNone then
        match libBuiltinPlain? n with
        | some plain =>
          -- `__builtin_<libfunc>`: call the same-name library function, declaring it
          -- implicitly when its header was not included (freestanding programs)
          if (← lookupOrd plain).isNone then
            if let some (ret, params) := libBuiltinProto plain then
              declareOrd plain (.global plain (CType.func ret params false true).q .external)
              noteReferenced plain
          return ← checkCall h (.ident plain loc) args loc
        | none =>
          return ← checkBuiltinCall h n args loc
    -- phase 2: atomic builtins are routed to Sema/Atomic.lean (task PH2-ATOMIC-FE)
    if isAtomicBuiltinName n then
      let ent ← lookupOrd n
      if ent.isNone then
        return ← checkAtomicBuiltin h n args loc
    -- C11/C17: an undeclared identifier used as a callee is an *implicit function
    -- declaration* `int f()` (removed in C23). GCC 14 reports it as a permerror in strict
    -- ISO modes and a plain warning in GNU modes.
    let opts ← getOpts
    if opts.preC23 && (← lookupOrd n).isNone then
      let msg := s!"implicit declaration of function '{n}'"
      if opts.strict then
        warnFlag "implicit-function-declaration" loc msg
      else
        warn loc msg
      declareOrd n (.global n (CType.func CType.intT.q [] false false).q .external)
      noteReferenced n
  | _ => pure ()
  let fname : Option String := match f with | .ident n _ => some n | _ => none
  let f' ← h.rvalue f
  match f'.ty.ty with
  | .pointer (.mk (.func ret params variadic proto) _) =>
    if proto then
      unless args.length == params.length || (variadic && args.length ≥ params.length) do
        semaFail loc s!"wrong number of arguments to function ({args.length} provided, {params.length} expected)"
      let mut targs : List TExpr := []
      for i in [0:args.length] do
        if i < params.length then
          targs := targs ++ [← convertAssignCtx (.arg fname (i+1)) h (← h.rvalue args[i]!) params[i]!.unqual loc]
        else
          let a ← h.rvalue args[i]!
          targs := targs ++ [defaultPromote (← get).tags a]
      pure (mkExpr (.call f' targs) ret.unqual loc)
    else
      -- unprototyped (pre-C23 `T f()`) or K&R-defined function: no argument-count or
      -- type checking; each argument undergoes the default argument promotions (§6.5.2.2)
      let mut args' : List TExpr := []
      for a in args do
        let ra ← h.rvalue a
        args' := args' ++ [defaultPromote (← get).tags ra]
      pure (mkExpr (.call f' args') ret.unqual loc)
  | _ => semaFail loc "called object is not a function or function pointer"

/-- The run-time size of a VLA (§6.7.6.3): for an object, the size recorded at its
    declaration; for a VLA row obtained by subscripting, the row size of the pointer
    arithmetic; for `*p` with `p` a pointer to a VLA row, the pointee size recorded at
    the pointer's declaration. -/
private def vlaSizeOfExpr (te : TExpr) : SemaM (Option TExpr) := do
  match te.kind with
  | .var (.local id) =>
    let st ← get
    match st.fn with
    | some f => return f.locals[id]?.bind (·.vlaSize)
    | none => return none
  | .deref inner =>
    match inner.kind with
    | .ptrAdd _ _ _ _ (some sz) => return some sz
    -- `*a` where `a` is a VLA object: the pointee is the row type whose size is
    -- the decayed object's element step
    | .cast .arrayDecay _ => vlaElemBytesOf inner
    | .cast .lvalueToRvalue base =>
      -- `*p` where `p : T(*)[n]`: the pointee is a VLA row whose size was recorded
      -- (as the pointer local's `vlaSize`) when the declarator was checked
      match base.kind with
      | .var (.local id) =>
        let st ← get
        match st.fn with
        | some f => return f.locals[id]?.bind (·.vlaSize)
        | none => return none
      | _ => return none
    | _ => return none
  | _ => return none

private def checkPtrIndex (p i : TExpr) (loc : SrcLoc) : SemaM TExpr := do
  match p.ty.ty with
  | .pointer elem =>
    match pointerElemSize (← get).tags p.ty with
    | some n =>
      let i' := convertInt i CType.ptrdiffT.q
      let p' := TExpr.mk (.ptrAdd p i' false (some n) none) p.ty loc
      pure (TExpr.mk (.deref p') elem loc)
    | none =>
      -- VLA element (§6.5.2.1): the row size is only known at run time
      match ← vlaElemBytesOf p with
      | some sz =>
        let i' := convertInt i CType.ptrdiffT.q
        let p' := TExpr.mk (.ptrAdd p i' false none (some sz)) p.ty loc
        pure (TExpr.mk (.deref p') elem loc)
      | none => semaFail loc "subscript of pointer to incomplete type"
  | _ => semaFail loc "internal: expected pointer type"

/-- Subscript `a[i]` (§6.5.2.1): pointer ± integer, then dereference. -/
private def checkIndex (h : SemaHooks) (a i : AST.Expr) (loc : SrcLoc) : SemaM TExpr := do
  let ae ← h.rvalue a
  let iv ← h.rvalue i
  let tags := (← get).tags
  let isInt (e : TExpr) : Bool :=
    match arithOf? tags e.ty.ty with | some (.int _) => true | _ => false
  if ae.ty.ty.isPointer && isInt iv then
    checkPtrIndex ae iv loc
  else if iv.ty.ty.isPointer && isInt ae then
    checkPtrIndex iv ae loc
  else
    semaFail loc "subscripted value is neither an array nor a pointer"

/-- GNU `__real__` / `__imag__` on a complex or real operand (complex extension, task
    PH3-GNUCPLX). The parser represents the operators as a member access with the reserved
    spelling. On a complex operand they select the real/imaginary part — an lvalue when
    the operand is one, so the parts are assignable, addressable and compound-assignable
    like record members (GCC). On a real operand `__real__ x` is `x` itself and
    `__imag__ x` is the constant zero of x's type. -/
private def gnuPartOp? (name : String) : Bool :=
  name == "__real__" || name == "__real" || name == "__imag__" || name == "__imag"

private def checkGnuPart (h : SemaHooks) (e : AST.Expr) (name : String) (loc : SrcLoc) :
    SemaM TExpr := do
  let base ← h.expr e
  match complexOf base.ty with
  | some k =>
    let part := complexPart k base (name == "__imag__" || name == "__imag")
    if base.ty.quals.const then
      pure (TExpr.mk part.kind (part.ty.withQuals { part.ty.quals with const := true }) part.loc)
    else
      pure part
  | none =>
    if name == "__imag__" || name == "__imag" then
      match base.ty.ty with
      | .int k => pure (intConstOf 0 k loc)
      | .enum _ => pure (mkExpr (.intConst 0) base.ty loc)
      | .float k => pure (floatConst k 0 loc)
      | _ => semaFail loc "wrong type argument to __imag"
    else
      unless base.ty.ty.isInteger || base.ty.ty.isFloating do
        semaFail loc "wrong type argument to __real"
      pure base

private def checkMemberStd (h : SemaHooks) (e : AST.Expr) (name : String) (arrow : Bool)
    (loc : SrcLoc) : SemaM TExpr := do
  let base ← h.expr e
  -- §6.5.2.3/§6.3.2.1: for `->` the operand undergoes array-to-pointer decay first
  -- (e.g. `a->m` where `a` is an array of structs).
  let base : TExpr :=
    match base.ty.ty with
    | .array _ _ => rvalueOf base
    | _ => base
  -- `->` requires a pointer operand (§6.5.2.3); a record operand must use `.`
  if arrow && !base.ty.ty.isPointer then
    semaFail loc "member access with '->' requires a pointer to a record"
  let recTy := if arrow then pointeeOf base.ty else base.ty
  match recTy.ty with
  | .struct id | .union id =>
    match (← get).tags[id]? with
    | some ti =>
      unless ti.complete do semaFail loc "member access into incomplete type"
      match findMember (← get).tags ti name with
      | some (off, m) =>
        let mty :=
          if recTy.quals.const then m.ty.withQuals { m.ty.quals with const := true } else m.ty
        let base' := if arrow then TExpr.mk (.deref base) recTy loc else base
        -- §6.6: a member of a `constexpr` object is itself a named constant — fold it to
        -- its compile-time value when the base is one (e.g. `p.x` in a constant expression)
        match constMemberOf? (← get).tags base' off mty m.bitField with
        | some v => pure v
        | none => pure (mkExpr (.member base' off m.bitField) mty loc)
      | none => semaFail loc s!"no member named '{name}'"
    | none => semaFail loc "internal: bad tag id"
  | _ => semaFail loc "member access on non-record type"

/-- Member access `e.name` / `e->name` (§6.5.2.3), incl. anonymous members and bit-fields;
    `e->name` is `(*e).name`: the `deref` base makes the member an lvalue whatever the
    pointer operand's value category is (§6.5.3.2p4). GNU `__real__` / `__imag__` are
    represented as a member access with the reserved spelling. -/
private def checkMember (h : SemaHooks) (e : AST.Expr) (name : String) (arrow : Bool)
    (loc : SrcLoc) : SemaM TExpr := do
  if gnuPartOp? name then
    checkGnuPart h e name loc
  else
    checkMemberStd h e name arrow loc

/-- Compound literal `(T){ ... }` (§6.5.2.5): static storage at file scope, automatic otherwise. -/
private def checkCompoundLit (h : SemaHooks) (storage : List AST.StorageClass) (tn : AST.TypeName)
    (init : AST.Initializer) (loc : SrcLoc) : SemaM TExpr := do
  let _ := storage   -- C23 storage classes on compound literals: file scope is static anyway
  let ty ← h.typeName tn
  -- C23 6.5.2.5p7: a `static` compound literal has static storage duration (one object
  -- per occurrence, shared across evaluations); at file scope it is static anyway.
  let fileScope ← atFileScope
  if fileScope || storage.contains .static then
    let (ty2, items) ← h.staticInit ty init
    let (_, ti) ← h.localInit ty init
    let name ← freshName ".Lcl"
    addGlobal { name := name, ty := ty2, align := (ty2.alignOf? (← get).tags).getD 1,
                init := some items, isStatic := true, readOnly := ty2.quals.const, loc := loc }
    pure (TExpr.mk (.compoundLit (.global name) ti) ty2 loc)
  else
    let (ty2, ti) ← h.localInit ty init
    let id ← newLocal { name := ".Lcl", ty := ty2,
                        align := (ty2.alignOf? (← get).tags).getD 1, loc := loc }
    pure (TExpr.mk (.compoundLit (.local id) ti) ty2 loc)

/-- `__builtin_offsetof(T, designators)` (§7.2.1): byte offset of the designated member. -/
private partial def offsetofPath (h : SemaHooks) (ty : QType) (path : List AST.Designator) :
    SemaM (Option Nat) := do
  let tags := (← get).tags
  match path with
  | [] => return some 0
  | .field name :: rest =>
    match ty.ty with
    | .struct id | .union id =>
      match tags[id]? with
      | some ti =>
        match findMember tags ti name with
        | some (off, m) =>
          match ← offsetofPath h m.ty rest with
          | some o => return some (off + o)
          | none => return none
        | none => return none
      | none => return none
    | _ => return none
  | .index e :: rest =>
    match ty.ty with
    | .array elem _ =>
      match e with
      | .intLit v _ _ _ _ =>
        match CType.sizeOf? tags elem.ty with
        | some sz =>
          match ← offsetofPath h elem rest with
          | some o => return some (o + v * sz)
          | none => return none
        | none => return none
      | _ => return none
    | _ => return none

/-! ## Main checker -/

/-- Check an expression; the result is NOT lvalue-converted (§6.5.1). -/
partial def checkExpr (h : SemaHooks) (e : AST.Expr) : SemaM TExpr := do
  let loc := e.loc
  match e with
  | .ident name _ =>
    match ← lookupOrd name with
    | some (.local id ty) => return mkExpr (.var (.local id)) ty loc
    | some (.global sym ty _) => noteReferenced sym; return mkExpr (.var (.global sym)) ty loc
    | some (.enumConst v ty) => return mkExpr (.intConst v) ty loc
    | some (.constexprObj _ _ v) => return v
    | some (.typedef _) => semaFail loc "unexpected type name"
    | none => semaFail loc s!"use of undeclared identifier '{name}'"
  | .intLit v dec uns sz _ => intConstType v dec uns sz loc
  | .floatLit f suffix _ =>
    -- Decimal floating constants (C23 6.4.4.2): round the exact decimal value to the
    -- BID encoding of the corresponding width (FIX-P2-MAN99 contract).
    if suffix matches .df | .dd | .dl then
      let k : DecKind := match suffix with
        | .df => .d32
        | .dd => .d64
        | .dl => .d128
        | _ => .d64 -- unreachable
      let fmt : C23.Lex.Literal.Decimal.Fmt := match suffix with
        | .df => .df
        | .dd => .dd
        | _ => .dl
      let enc := C23.Lex.Literal.Decimal.roundCoeff fmt false f.mant f.exp
      -- a decimal constant can reach the runtime helpers without any `_Decimal*`
      -- declaration in the TU (e.g. `(int)(1.5df + 2.5df)`), so mark them referenced
      -- here too (same contract as `specsToType`)
      for n in dfpHelpers do
        noteReferenced n
      pure (TExpr.mk (.decConst k enc.bits) (CType.decimal k).q loc)
    else
    let (k, bits) : FloatKind × Nat :=
      match suffix with
      | .none | .df | .dd | .dl => (.double, C23.Lex.roundToDouble f)
      | .f => (.float, C23.Lex.roundToFloat f)
      | .l => (.longDouble, C23.Lex.roundToX87 f)
    pure (TExpr.mk (.floatConst { kind := k, bits := bits }) (QType.mk (.float k) {}) loc)
  | .charLit enc v _ =>
    let k : IntKind := match enc with
      | .plain | .wide => .int
      | .utf8 => .uchar
      | .utf16 => .ushort
      | .utf32 => .uint
    pure (TExpr.mk (.intConst v) (CType.int k).q loc)
  | .strLit enc units _ => strLitObj enc units loc
  | .boolLit b _ => pure (intConstOf (if b then 1 else 0) .bool loc)
  | .nullptr _ => pure (TExpr.mk (.intConst 0) (CType.nullptrT).q loc)
  | .generic ctrl assocs _ => checkGeneric h ctrl assocs loc
  | .unary op a _ => checkUnary h op a loc
  | .binary op a b _ =>
    let a' ← h.rvalue a
    let b' ← h.rvalue b
    h.binary op a' b' loc
  | .assign none a b _ => checkAssign h a b loc
  | .assign (some op) a b _ =>
    let lhs ← h.expr a
    unless lhs.isLvalue do semaFail loc "expression is not assignable"
    checkModifiable (← get).tags lhs loc
    checkCompoundAssign h op lhs b loc
  | .cond c t e _ => checkCond3 h c t e loc
  | .comma a b _ =>
    let a' ← h.rvalue a
    let b' ← h.rvalue b
    pure (mkExpr (.comma a' b') b'.ty loc)
  | .cast tn e _ =>
    if tn.decl.name == some "__imaginary__" then
      -- GNU imaginary constant (`2.0i`, task PH3-GNUCPLX): the parser synthesizes a cast
      -- to the complex type marked with the reserved declarator name `__imaginary__`
      -- (user-written casts are abstract and never carry a name). Build the *purely
      -- imaginary* constant: real part +0.0, imaginary part the constant itself (GCC).
      let ty := ← h.typeName tn
      let rv ← h.rvalue e
      match complexOf ty with
      | some k => mkComplex k (floatConst k 0 loc) (convertArith rv (floatTyOf k)) loc
      | none => h.convertCast rv ty loc
    else do
      let ty ← h.typeName tn
      let e' ← h.rvalue e
      return foldFloatToIntCast (← h.convertCast e' ty loc) loc
  | .sizeofExpr e _ =>
    let te ← h.expr e
    match te.ty.ty.sizeOf? (← get).tags with
    | some n => pure (intConstOf (n : Int) .ulong loc)
    | none =>
      -- VLA (§6.7.6.3): the size is a run-time value
      match ← vlaSizeOfExpr te with
      | some sz =>
        -- §6.5.3.4p2: when the operand's type is variably modified it is evaluated
        -- (for its side effects); the rvalue of an array-typed operand only computes
        -- the address, so no load happens
        pure (TExpr.mk (.comma (rvalueOf te) (TExpr.mk (.vlaSizeof sz) (CType.sizeT).q loc)) (CType.sizeT).q loc)
      | none => semaFail loc "not implemented: sizeof of variable-length type"
  | .sizeofType tn _ =>
    let (base, _) ← specsToType h tn.specs tn.decl.loc
    let (ty, vlaSz) ← applyDerivedFull h base tn.decl.derived tn.decl.loc
    match vlaSz with
    | some sz => pure (TExpr.mk (.vlaSizeof sz) (CType.sizeT).q loc)
    | none =>
      match ty.ty.sizeOf? (← get).tags with
      | some n => pure (intConstOf (n : Int) .ulong loc)
      | none => semaFail loc "not implemented: sizeof of variable-length type"
  | .alignofType tn _ =>
    let ty ← h.typeName tn
    match ty.alignOf? (← get).tags with
    | some n => pure (intConstOf (n : Int) .ulong loc)
    | none => semaFail loc "not implemented: alignofType"
  | .call f args _ => checkCall h f args loc
  | .index a i _ => checkIndex h a i loc
  | .member e name arrow _ => checkMember h e name arrow loc
  | .compoundLit storage tn init _ => checkCompoundLit h storage tn init loc
  | .vaArg ap tn _ =>
    let apv ← vaPtr h ap loc
    let ty ← h.typeName tn
    match ty.ty with
    | .int k => if k.isWideBitInt then semaFail loc "__builtin_va_arg of wide _BitInt is not supported"
    | _ => pure ()
    pure (TExpr.mk (.vaArg apv) ty loc)
  | .offsetOf tn path _ =>
    let ty ← h.typeName tn
    match ← offsetofPath h ty path with
    | some off => pure (intConstOf (off : Int) .ulong loc)
    | none => semaFail loc "invalid __builtin_offsetof"
  -- phase 2 (GNU): routed to Sema/GnuExpr.lean (task PH2-GNU-EXPR)
  | .stmtExpr items _ => checkStmtExpr h items loc
  | .alignofExpr a _ => checkAlignofExpr h a loc
  | .typesCompatible t1 t2 _ => checkTypesCompatible h t1 t2 loc
  | .chooseExpr c a b _ => checkChooseExpr h c a b loc

def checkRvalue (h : SemaHooks) (e : AST.Expr) : SemaM TExpr :=
  return promoteBitfield (rvalueOf (← h.expr e))

/-- Integer constant expression (§6.6): literals and anything the constant folder
    (`Sema.evalInt?`, task W2-SCONST) can reduce — operators, casts, comparisons,
    conditional expressions. -/
def checkConstInt (h : SemaHooks) (e : AST.Expr) : SemaM Int := do
  let te ← h.rvalue e
  match te.kind with
  | .intConst v => return v
  | _ =>
    match evalInt? te with
    | some v => return v
    | none => semaFail e.loc "expression is not an integer constant expression"

end C23.Sema
