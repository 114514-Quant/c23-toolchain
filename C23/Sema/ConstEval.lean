/-
  C23.Sema.ConstEval — constant expressions (§6.6): integer constant expressions, arithmetic
  constant expressions (incl. floating, exact rounding via Lex.Literal), address constants for static
  initializers (`&obj + k`, string literals, function designators), `constexpr` objects (§6.7.2),
  and conversion of a typed constant to bytes for `.data`.

  OWNER: task W2-SCONST. STATUS: integer constant expressions complete (all integer operators,
  comparisons, logical operators, conditional, casts) with the LOCKED reference semantics
  `C23.Spec.IRSem.evalIntBin` (two's complement on `BitVec w`, `w = IntKind.width`; undefined
  cases — division by zero, INT_MIN sdiv/srem -1, shift count ≥ width or negative — are `none`);
  address constants (`&global`, `&global.member`, `&global[i]`, string literal decay, function
  designator decay, `p ± k`, null pointer constants) and static data bytes (integers, enums,
  floating constants) complete. Floating *arithmetic* folding is not implemented: it needs the
  exact rounding primitives of `C23.Lex.Literal` (task W2-LIT); `floatConst` nodes (already
  rounded to the target format by the frontend) are folded to their byte pattern.
  Proof obligations: `Obl.wrap_inRange` / `Obl.wrap_id` (see C23/Proofs/SConst.lean).
-/
import C23.Core.TAST
import C23.Lex.Literal.Decimal

namespace C23.Sema
open C23.TAST

/-! ### Integer constant expressions -/

/-- Integer binary operation on `Int` mirroring the LOCKED reference semantics
    `C23.Spec.IRSem.evalIntBin` exactly: operands are truncated to `w = k.width` bits
    (two's complement), the operation is performed on `BitVec w`, and undefined cases
    (division by zero, signed INT_MIN / -1, shift count negative or ≥ w) yield `none`.
    `>>` is an arithmetic shift for signed `k` and a logical shift for unsigned `k`. -/
def evalIntBinT (op : BinOp) (k : IntKind) (x y : Int) : Option Int :=
  let w := k.width
  -- two's-complement pattern → value: signed interpretation for signed `k`, unsigned otherwise
  let val (b : BitVec w) : Int := if k.isSigned then b.toInt else Int.ofNat b.toNat
  let vx := BitVec.ofInt w x
  let vy := BitVec.ofInt w y
  match op with
  | .add => some (val (vx + vy))
  | .sub => some (val (vx - vy))
  | .mul => some (val (vx * vy))
  | .bitAnd => some (val (vx &&& vy))
  | .bitOr => some (val (vx ||| vy))
  | .bitXor => some (val (vx ^^^ vy))
  | .shl => if 0 ≤ y ∧ y < w then some (val (vx <<< y.toNat)) else none
  | .shr =>
    if 0 ≤ y ∧ y < w then
      some (val (if k.isSigned then vx.sshiftRight y.toNat else vx >>> y.toNat))
    else none
  | .div =>
    if y == 0 then none
    else if k.isSigned ∧ x == k.minVal ∧ y == -1 then none
    else some (val (if k.isSigned then vx.sdiv vy else vx / vy))
  | .mod =>
    if y == 0 then none
    else if k.isSigned ∧ x == k.minVal ∧ y == -1 then none
    else some (val (if k.isSigned then vx.srem vy else vx % vy))

/-- The `IntKind` of an integer/enum-typed expression, if any. -/
def tintKind? (t : CType) : Option IntKind :=
  match t with
  | .int k => some k
  | _ => none

/-- Evaluate an integer constant expression; `none` if not constant. Result is in range of the type. -/
partial def evalInt? (e : TExpr) : Option Int :=
  match e.kind with
  | .intConst v => some v
  | .cast .intToInt x => do
    let v ← evalInt? x
    match tintKind? e.ty.ty with
    | some k => some (k.wrap v)
    | none => none
  | .cast .toBool x => do
    let v ← evalInt? x
    some (if v == 0 then 0 else 1)
  | .cast .noop x => evalInt? x
  | .unary op x => do
    let v ← evalInt? x
    let k ← tintKind? e.ty.ty
    match op with
    | .neg => some (k.wrap (-v))
    | .bitNot => some (k.wrap (~~~v))
    | .logNot => some (if v == 0 then 1 else 0)
  | .binary op a b => do
    let x ← evalInt? a
    let y ← evalInt? b
    let k ← tintKind? e.ty.ty
    evalIntBinT op k x y
  | .cmp op a b => do
    let x ← evalInt? a
    let y ← evalInt? b
    some (match op with
      | .lt => if x < y then 1 else 0
      | .gt => if x > y then 1 else 0
      | .le => if x ≤ y then 1 else 0
      | .ge => if x ≥ y then 1 else 0
      | .eq => if x == y then 1 else 0
      | .ne => if x != y then 1 else 0)
  | .logAnd a b =>
    match evalInt? a with
    | none => none
    | some 0 => some 0
    | some _ =>
      match evalInt? b with
      | none => none
      | some 0 => some 0
      | some _ => some 1
  | .logOr a b =>
    match evalInt? a with
    | none => none
    | some 0 =>
      match evalInt? b with
      | none => none
      | some 0 => some 0
      | some _ => some 1
    | some _ => some 1
  | .cond c t e =>
    match evalInt? c with
    | none => none
    | some cv => do
      let r ← evalInt? (if cv != 0 then t else e)
      match tintKind? e.ty.ty with
      | some k => some (k.wrap r)
      | none => none
  | _ => none

/-! ### Address constants -/

mutual
/-- Address of an lvalue expression as a symbol + byte addend, if it is a static address
    (a global object, a string literal object, a TU-level compound literal, a member of one,
    or a dereference of an address constant). -/
partial def addrOfLval? (e : TExpr) : Option (String × Int) :=
  match e.kind with
  | .var (.global s) => some (s, 0)
  | .strLit sym => some (sym, 0)
  | .compoundLit (.global s) _ => some (s, 0)
  | .member base off _ => do
    let (s, a) ← addrOfLval? base
    some (s, a + off)
  | .deref p => evalAddr? p
  | _ => none

/-- Evaluate an address constant: symbol + byte addend, or `none`. Covers `&global`,
    `&global.member`, string literals (as arrays / decayed pointers), function designators,
    pointer casts that preserve the address, and `p ± k` with `k` an integer constant. -/
partial def evalAddr? (e : TExpr) : Option (String × Int) :=
  match e.kind with
  | .cast k x =>
    match k with
    | .noop | .ptrToPtr => evalAddr? x
    | .arrayDecay => addrOfLval? x
    | .funcDecay =>
      match x.kind with
      | .var (.global f) => some (f, 0)
      | _ => none
    | _ => none
  | .ptrAdd p i neg es _ => do
    let (s, a) ← evalAddr? p
    let sz ← es
    let v ← evalInt? i
    some (s, a + (if neg then -v * sz else v * sz))
  | .addrOf x => addrOfLval? x
  | .cond c t e =>
      -- a conditional expression is an address constant when the selected branch is one
      match evalInt? c with
      | some 0 => evalAddr? e
      | some _ => evalAddr? t
      | none => none
  | _ => none
end

/-- Is `e` a null pointer constant (of pointer/`nullptr_t` type)? -/
partial def isNullPtr? (e : TExpr) : Bool :=
  match e.kind with
  | .cast k x =>
    match k with
    | .noop | .ptrToPtr => isNullPtr? x
    | .nullToPtr | .intToPtr => match evalInt? x with | some 0 => true | _ => false
    | _ => false
  | .intConst 0 => true
  | .cond c t e =>
      match evalInt? c with
      | some 0 => isNullPtr? e
      | some _ => isNullPtr? t
      | none => false
  | _ => false

/-! ### Static data bytes -/

/-- Little-endian `n`-byte representation of `v` modulo `2^(8n)`. -/
def intToBytes (n : Nat) (v : Int) : Array UInt8 :=
  let u := Int.toNat (v % ((2 : Int) ^ (8 * n)))
  ((List.range n).map (fun i => UInt8.ofNat ((u / 256 ^ i) % 256))).toArray

/-- Bit pattern of a floating constant expression of type `fk`, if it is constant.
    `floatConst` carries the already-rounded target-format bits; casts that preserve the
    value are folded. Arithmetic on floating constants requires the exact rounding
    primitives of `C23.Lex.Literal` (task W2-LIT) and is not folded yet. -/
partial def evalFloatBits? (e : TExpr) : Option Nat :=
  match e.kind with
  | .floatConst f => some f.bits
  | .cast .noop x => evalFloatBits? x
  | _ => none

/-- Bit pattern of a decimal floating constant expression (PH3-DFP-FRONT): literals,
    integer→decimal and decimal↔decimal width conversions, negation, and the four
    arithmetic operations, folded with the exact rounding primitives of
    `C23.Lex.Literal.Decimal` — the same round-to-nearest-even the runtime helpers
    perform, so a folded initializer and the same expression at run time produce the
    same bits. -/
partial def evalDecBits? (e : TExpr) : Option Nat :=
  match e.ty.ty with
  | .decimal k =>
    let f := C23.Lex.Literal.Decimal.fmtOfKind k
    match e.kind with
    | .decConst _ bits => some bits
    | .cast .noop x => evalDecBits? x
    | .cast .intToFloat x =>
        match evalInt? x with
        | some v => some (C23.Lex.Literal.Decimal.encVal f (v < 0) v.natAbs 0).bits
        | none => none
    | .cast .floatToFloat x =>
        match x.ty.ty with
        | .decimal k' =>
          match evalDecBits? x with
          | some b =>
            let (s, m, ex) := C23.Lex.Literal.Decimal.decode (C23.Lex.Literal.Decimal.fmtOfKind k') b
            some (C23.Lex.Literal.Decimal.encVal f (s == 1) m ex).bits
          | none => none
        | _ => none
    | .unary .neg x =>
        match evalDecBits? x with
        | some b =>
          let (s, m, ex) := C23.Lex.Literal.Decimal.decode f b
          some (C23.Lex.Literal.Decimal.encVal f (!(s == 1)) m ex).bits
        | none => none
    | .binary op a b =>
        match op with
        | .add | .sub | .mul | .div =>
          match evalDecBits? a, evalDecBits? b with
          | some ba, some bb =>
            let (s1, m1, e1) := C23.Lex.Literal.Decimal.decode f ba
            let (s2, m2, e2) := C23.Lex.Literal.Decimal.decode f bb
            let s1 := s1 == 1
            let s2 := s2 == 1
            some (match op with
              | .add => (C23.Lex.Literal.Decimal.addVal f s1 m1 e1 s2 m2 e2).bits
              | .sub => (C23.Lex.Literal.Decimal.addVal f s1 m1 e1 (!s2) m2 e2).bits
              | .mul => (C23.Lex.Literal.Decimal.mulVal f s1 m1 e1 s2 m2 e2).bits
              | _ => (C23.Lex.Literal.Decimal.divVal f s1 m1 e1 s2 m2 e2).bits)
          | _, _ => none
        | _ => none
    | _ => none
  | _ => none

/-- Bytes (little-endian) of a constant scalar initializer of type `ty`, or address constant
    relocation. `none` if `e` is not a constant suitable for static initialisation. -/
def evalStatic? (tags : TagTable) (e : TExpr) : Option (List DataItem) :=
  match e.ty.ty with
  | .int k =>
    match evalInt? e with
    | some v => some [.bytes (intToBytes k.size v)]
    | none => none
  | .enum tag =>
    match tags[tag]? >>= (·.enumUnderlying) with
    | some k =>
      match evalInt? e with
      | some v => some [.bytes (intToBytes k.size v)]
      | none => none
    | none => none
  | .float fk =>
    match evalFloatBits? e with
    | some b => some [.bytes (intToBytes fk.size (Int.ofNat b))]
    | none => none
  | .decimal k =>
    match evalDecBits? e with
    | some b => some [.bytes (intToBytes k.size (Int.ofNat b))]
    | none => none
  | .pointer _ | .nullptrT =>
    match evalAddr? e with
    | some (s, a) => some [.addr s a 8]
    | none => if isNullPtr? e then some [.zero 8] else none
  | _ => none

/-! ### Members of `constexpr` aggregates (§6.6) -/

/-- A zero constant of scalar type `t` (for zero-filled members of `constexpr` aggregates). -/
def zeroConstOf (t : QType) (loc : SrcLoc) : TExpr :=
  match t.ty with
  | .float fk => TExpr.mk (.floatConst { kind := fk, bits := 0 }) t loc
  | .decimal k => TExpr.mk (.decConst k 0) t loc
  | _ => TExpr.mk (.intConst 0) t loc

/-- The constant value of the member at byte offset `off` (bit-field placement `bf`) of the
    named constant `base`: a member of a `constexpr` object is itself usable in a constant
    expression (§6.6p3).  `base` is the aggregate value tree of the object (a compound
    literal referring to the object's storage); the member's constant is its own store in
    the tree, a zero constant for a zero-filled scalar member, or the sub-tree of an
    aggregate member.  `none` when the member is not a compile-time constant (e.g. a union
    member that is not the initialized one, or a non-constant base). -/
partial def constMemberOf? (tags : TagTable) (base : TExpr) (off : Nat)
    (mty : QType) (bf : Option BitField) : Option TExpr :=
  let base := match base.kind with
    | .cast .lvalueToRvalue b => b
    | .cast .noop b => b
    | _ => base
  match base.kind with
  | .compoundLit (.global sym) (TInit.mk zf items) =>
    match mty.ty with
    | .array .. | .struct _ | .union _ =>
      -- an aggregate member: the sub-stores inside [off, off + size)
      match mty.ty.sizeOf? tags with
      | none => none
      | some sz =>
        let sub : List InitItem := items.filterMap (fun it =>
          match it with
          | .store o e b =>
            if o ≥ off && o < off + sz then some (InitItem.store (o - off) e b) else none
          | .string o u usz cnt =>
            if o ≥ off && o < off + sz then some (InitItem.string (o - off) u usz cnt) else none)
        if sub.isEmpty && !zf then none
        else some (TExpr.mk (.compoundLit (.global sym) (TInit.mk zf sub)) mty base.loc)
    | _ =>
      -- a scalar member (or a bit-field unit): its own store
      let own : List TExpr := items.filterMap (fun it =>
        match it with
        | .store o e b =>
          if o == off && (match bf, b with
            | some _, some _ => bf == b
            | none, none => true
            | _, _ => false) then some e else none
        | .string _ _ _ _ => none)
      match own with
      | [e] => if e.ty.ty == mty.ty then some e else none
      | _ =>
        -- a scalar member covered by the zero fill
        if zf then some (zeroConstOf mty base.loc) else none
  | _ => none

end C23.Sema
