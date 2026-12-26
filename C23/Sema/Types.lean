/-
  C23.Sema.Types — type relations and conversions (§6.2.5, §6.2.7, §6.3.1):
  integer promotions (incl. bit-fields, `_BitInt` not promoted), usual arithmetic conversions,
  default argument promotions, type compatibility and composite types, qualifier rules,
  null pointer constants, enum underlying types.

  OWNER: task W2-STYPES.
  Proof obligations: `Obl.promote_*`, `Obl.uac_*` in C23/Spec/Obligations.lean.
-/
import C23.Core.Types

namespace C23.Sema

/-- Integer promotions (§6.3.1.1p2) on an integer kind (not a bit-field).
    All standard integer types of rank below `int` promote to `int`; `_BitInt` (any width)
    and the types of rank ≥ `int` are unchanged. -/
def integerPromote (k : IntKind) : IntKind :=
  match k with
  | .bool | .char | .schar | .uchar | .short | .ushort => .int
  | _ => k

/-- Common type of two promoted integer kinds of the *same* signedness (§6.3.1.8):
    the operand of greater rank; equal ranks mean the same kind here. -/
def uacSameSign (a b : IntKind) : IntKind :=
  if b.rank ≤ a.rank then a else b

/-- Common type of a *signed* kind `s` and an *unsigned* kind `u` (§6.3.1.8):
    * if the unsigned rank is ≥ the signed rank, the unsigned type;
    * else if the signed type can represent every value of the unsigned type
      (i.e. it is strictly wider), the signed type;
    * else the unsigned type corresponding to the signed type. -/
def uacMixed (s u : IntKind) : IntKind :=
  if u.rank ≥ s.rank then u
  else if u.width < s.width then s
  else s.toUnsigned

/-- Common real type of two promoted integer kinds (§6.3.1.8). Symmetric; both arguments
    are expected to be promoted (i.e. `integerPromote` is the identity on them). -/
def uacInt (a b : IntKind) : IntKind :=
  if a = b then a
  else if a.isSigned == b.isSigned then uacSameSign a b
  else if a.isSigned then uacMixed a b
  else uacMixed b a

/-- Usual arithmetic conversions (§6.3.1.8): the common real type of two arithmetic operands. -/
def usualArith (a b : ArithType) : ArithType :=
  match a, b with
  | .int ka, .int kb => .int (uacInt (integerPromote ka) (integerPromote kb))
  | .float x, .float y => .float (if x.rank ≥ y.rank then x else y)
  | .float x, .int _ => .float x
  | .int _, .float y => .float y

/-- Default argument promotions (§6.5.3.3p7): integer promotions, `float` → `double`. -/
def defaultArgPromote (a : ArithType) : ArithType :=
  match a with
  | .int k => .int (integerPromote k)
  | .float .float => .float .double
  | x => x

/-- View a type as an arithmetic type (enums map to their underlying type). Decimal
    floating types are arithmetic but not `ArithType`s: the usual arithmetic conversions
    involving them are handled separately by `usualArithDec?`. -/
def arithOf? (tags : TagTable) : CType → Option ArithType
  | .int k => some (.int k)
  | .float x => some (.float x)
  | .enum id => (tags[id]?.bind (·.enumUnderlying)).map .int
  | _ => none

def _root_.C23.ArithType.toCType : ArithType → CType
  | .int k => .int k
  | .float k => .float k

/-- Usual arithmetic conversions when either operand has decimal floating type
    (C23 6.3.1.8p3-4): two decimal types take the greater rank; a decimal type and an
    integer type take the decimal type. A decimal type and a standard (binary) floating
    or complex type is a constraint violation — `none` here, the caller reports it. -/
def usualArithDec? (a b : CType) : Option CType :=
  match a, b with
  | .decimal ka, .decimal kb => some (.decimal (if ka.rank ≥ kb.rank then ka else kb))
  | .decimal k, t => if t.isInteger then some (.decimal k) else none
  | t, .decimal k => if t.isInteger then some (.decimal k) else none
  | _, _ => none

/-- Default argument promotions applied to a whole type (§6.9.1p10): the type a K&R
    parameter contributes to the (unprototyped) function type. -/
def defaultArgPromoteTy (tags : TagTable) (t : QType) : QType :=
  match arithOf? tags t.ty with
  | some a => .mk (defaultArgPromote a).toCType t.quals
  | none => t

/-! ## Compatibility (§6.2.7) -/

/-- Is an array length known at compile time (a constant, not a VLA size)? -/
def lenKnown : ArrayLen → Bool
  | .known _ => true
  | _ => false

/-- Are two array lengths compatible (§6.2.7p1)?  Equal known sizes, or at least one of
    unknown size / VLA.  Two VLA sizes are treated as compatible: the size expressions
    are not carried by the types (only a unique id each), so equivalence cannot be
    decided here — the same permissive treatment as an unknown size. -/
def lensCompatible : ArrayLen → ArrayLen → Bool
  | .known n, .known m => n = m
  | .known _, .unknown | .unknown, .known _ => true
  | .known _, .vla _ | .vla _, .known _ => true
  | .unknown, .unknown => true
  | .unknown, .vla _ | .vla _, .unknown => true
  | .vla _, .vla _ => true

/-- Pick the array length of the composite type (§6.2.7p3): the known size wins over the
    unknown one, a VLA size wins over a known one. -/
def lensComposite : ArrayLen → ArrayLen → ArrayLen
  | .known n, _ => .known n
  | .unknown, l => l
  | .vla i, _ => .vla i

/-- Compatible types (§6.2.7).  Two types are compatible when they are the same, or when
    §6.2.7p1 allows them to differ:
    * qualified versions with the same qualifier set of compatible unqualified types (§6.7.3p10);
    * array types with compatible element types whose sizes agree or where one is unknown / VLA;
    * pointer types with compatible referenced types;
    * function types per §6.7.6.3p15: two prototyped types must have the same variadicity and
      pairwise-compatible parameter types; two unprototyped types (a `T f()` declarator, or the
      type of a K&R definition) are compatible when their return types are; a prototyped type is
      compatible with an unprototyped one when the unprototyped side has no parameters (`T f()`)
      or its (already promoted) parameter types are pairwise compatible with the prototype's and
      the prototype is not variadic.
    Struct/union/enum types are compatible only when they are the same declaration
    (same tag id in this translation unit).  A GNU typedef `aligned(N)` override is not
    part of the qualifiers for compatibility: it does not make types incompatible. -/
def compatible (tags : TagTable) : QType → QType → Bool
  | .mk (.pointer pa) qa, .mk (.pointer pb) qb => qa.cvrEq qb && compatible tags pa pb
  | .mk (.array ea la) qa, .mk (.array eb lb) qb =>
    qa.cvrEq qb && compatible tags ea eb && lensCompatible la lb
  | .mk (.func ra ps va pa) qa, .mk (.func rb qs vb pb) qb =>
    qa.cvrEq qb && compatible tags ra rb &&
    (match pa, pb with
    | true, true => va == vb && sameParams ps qs
    | false, false => true
    | true, false => qs.isEmpty || (!va && sameParams ps qs)
    | false, true => ps.isEmpty || (!vb && sameParams ps qs))
  | a, b => a.ty == b.ty && a.quals.cvrEq b.quals
where
  sameParams : List QType → List QType → Bool
    | [], [] => true
    | p :: ps, q :: qs => compatible tags p q && sameParams ps qs
    | _, _ => false

/-- The composite function type (§6.2.7p3): the prototyped side wins when there is one. -/
private def funcsComposite : CType → CType → CType
  | f1, f2 => if f1 matches .func _ _ _ true then f1 else if f2 matches .func _ _ _ true then f2 else f1

/-- Composite type (§6.2.7p3) of two compatible types: a type compatible with both.
    Array types combine their sizes (the known size wins), pointer types merge their
    referenced types' composites, and the qualifiers are merged (a typedef `aligned(N)`
    requirement composes to the strictest of the two).  For identical types the composite
    is the type itself. -/
def composite (tags : TagTable) : QType → QType → QType
  | .mk f@(.func ..) qa, .mk g@(.func ..) qb => QType.mk (funcsComposite f g) (qa.union qb)
  | .mk (.pointer pa) qa, .mk (.pointer pb) qb =>
    QType.mk (.pointer (composite tags pa pb)) (qa.union qb)
  | .mk (.array ea la) qa, .mk (.array eb lb) qb =>
    QType.mk (.array (composite tags ea eb) (lensComposite la lb)) (qa.union qb)
  | .mk t qa, .mk _ qb => QType.mk t (qa.union qb)

end C23.Sema
