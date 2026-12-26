/-
  C23.Sema.Decl — declarations (§6.7, §6.2.2, §6.9.2): declaration specifiers → type (all
  combinations of the basic type specifiers, `_BitInt` excluded, `typeof`/`typeof_unqual`,
  `_Atomic(T)` treated as `T`, struct/union definitions and references, enum definitions with
  C23 fixed underlying types), declarators (pointers, arrays incl. VLAs and `[static n]`,
  functions), typedefs, storage classes and linkage (§6.2.2), tentative definitions (§6.9.2),
  redeclaration compatibility, `alignas`, `auto` type inference, `constexpr`, `static_assert`,
  `thread_local`, block-scope `static`/`extern`, attributes.

  OWNER: task W2-SDECL.
-/
import C23.Sema.Env
import C23.Sema.ExprOps
import C23.Sema.Types
import C23.Sema.Layout
import C23.Sema.ConstEval
import C23.Sema.Init

namespace C23.Sema
open C23.TAST

/-- Storage/function-specifier information gathered from declaration specifiers. -/
structure DeclInfo where
  storage : Option AST.StorageClass := none
  threadLocal : Bool := false
  constexpr : Bool := false
  atomicSpec : Bool := false   -- `_Atomic` was written (accepted and ignored elsewhere)
  isInline : Bool := false
  noreturn : Bool := false
  alignAs : Option Nat := none
  deriving Repr, Inhabited

/-! ### Helpers -/

/-- A fresh unique number (VLA size ids, internal names). -/
def nextUniq : SemaM Nat := do
  let s ← get
  set { s with uniq := s.uniq + 1 }
  return s.uniq

/-- Qualifiers from the declaration specifiers (`_Atomic` is accepted and ignored:
    `__STDC_NO_ATOMICS__` is defined). -/
def specQuals (specs : List AST.DeclSpec) : Quals :=
  specs.foldl (fun q s =>
    match s with
    | .qual q' => { q with const := q.const || q' == .const,
                           volatile := q.volatile || q' == .volatile,
                           restrict := q.restrict || q' == .restrict,
                           atomic := q.atomic || q' == .atomic }
    | _ => q) {}

/-- Qualifiers written after a `*` in a declarator. -/
def starQuals (qs : List AST.TypeQual) : Quals :=
  { const := qs.contains .const, volatile := qs.contains .volatile,
    restrict := qs.contains .restrict, atomic := qs.contains .atomic }

/-- Try an integer constant expression; `none` when it is not constant. -/
private def tryConstInt (h : SemaHooks) (e : AST.Expr) : SemaM (Option Int) := do
  try
    let v ← h.constInt e
    return some v
  catch _ =>
    return none

/-- Precedence of the binary operators decoded from attribute-argument tokens
    (C levels for `* / %`, `+ -`, `<< >>`, `& ^ |`). -/
private def attrBinPrec (p : Punct) : Option Nat :=
  match p with
  | .star | .slash | .percent => some 10
  | .plus | .minus => some 9
  | .shl | .shr => some 8
  | .amp => some 7
  | .caret => some 6
  | .pipe => some 5
  | _ => none

private def attrBinOp (p : Punct) : Option AST.BinaryOp :=
  match p with
  | .star => some .mul | .slash => some .div | .percent => some .mod
  | .plus => some .add | .minus => some .sub
  | .shl => some .shl | .shr => some .shr
  | .amp => some .bitAnd | .caret => some .bitXor | .pipe => some .bitOr
  | _ => none

/-- A basic type specifier keyword usable in an attribute-argument type-name
    (`sizeof(long)`, `(int)8`). -/
private def attrTypeSpecOf (k : Keyword) : Option AST.TypeSpec :=
  match k with
  | .kwVoid => some .void
  | .kwChar => some .char
  | .kwShort => some .short
  | .kwInt => some .int
  | .kwLong => some .long
  | .kwFloat => some .float
  | .kwDouble => some .double
  | .kwSigned => some .signed
  | .kwUnsigned => some .unsigned
  | .kwBool => some .bool
  | _ => none

/-- A basic type qualifier keyword usable in an attribute-argument type-name. -/
private def attrTypeQualOf (k : Keyword) : Option AST.TypeQual :=
  match k with
  | .kwConst => some .const
  | .kwVolatile => some .volatile
  | .kwRestrict => some .restrict
  | _ => none

/-- An abstract type-name in an attribute argument (`sizeof(long)`, `(int)`): type
    qualifiers and basic type specifiers only, at least one specifier. -/
private partial def attrTypeNameAux (toks : List Token) (acc : List AST.DeclSpec)
    (sawSpec : Bool) : Option (List AST.DeclSpec × List Token) :=
  match toks with
  | t :: rest =>
    match t.kind with
    | .kw k =>
      if let some q := attrTypeQualOf k then
        attrTypeNameAux rest (acc ++ [AST.DeclSpec.qual q]) sawSpec
      else if let some s := attrTypeSpecOf k then
        attrTypeNameAux rest (acc ++ [AST.DeclSpec.typeSpec s]) true
      else if sawSpec then some (acc, toks) else none
    | _ => if sawSpec then some (acc, toks) else none
  | [] => none

private def attrTypeName (toks : List Token) : Option (AST.TypeName × List Token) :=
  match toks with
  | t :: _ =>
    match attrTypeNameAux toks [] false with
    | some (specs, rest) =>
      some ({ specs := specs,
              decl := { name := none, loc := t.loc, derived := [], attrs := [] } }, rest)
    | none => none
  | [] => none

mutual
/-- One operand of an attribute-argument constant expression: an integer constant, an
    identifier, a parenthesized expression, a cast `(type-name) expr`, a prefixed unary
    expression, or `sizeof(type-name)` / `_Alignof(type-name)`. -/
private partial def attrPrimary (toks : List Token) : Option (AST.Expr × List Token) :=
  match toks with
  | [] => none
  | t :: rest =>
    match t.kind with
    | .intLit v dec uns sz => some (AST.Expr.intLit v dec uns sz t.loc, rest)
    | .ident n => some (AST.Expr.ident n t.loc, rest)
    | .punct .lparen =>
      -- a cast `(type-name) expr` when the parenthesized tokens are a type-name
      match attrTypeName rest with
      | some (tn, u :: r2) =>
        match u.kind with
        | .punct .rparen =>
          match attrPrimary r2 with
          | some (e, r3) => some (AST.Expr.cast tn e t.loc, r3)
          | none => none
        | _ => none
      | _ =>
        match attrExprPrec rest 0 with
        | some (e, u :: r2) =>
          match u.kind with
          | .punct .rparen => some (e, r2)
          | _ => none
        | _ => none
    | .punct .minus =>
      match attrPrimary rest with
      | some (e, r) => some (AST.Expr.unary .neg e t.loc, r)
      | none => none
    | .punct .plus => attrPrimary rest
    | .punct .tilde =>
      match attrPrimary rest with
      | some (e, r) => some (AST.Expr.unary .bitNot e t.loc, r)
      | none => none
    | .kw .kwSizeof =>
      match rest with
      | u :: r2 => match u.kind with
        | .punct .lparen =>
          match attrTypeName r2 with
          | some (tn, v :: r3) =>
            match v.kind with
            | .punct .rparen => some (AST.Expr.sizeofType tn t.loc, r3)
            | _ => none
          | _ => none  -- `sizeof expr` / `sizeof (expr)` are not attribute arguments
        | _ => none
      | _ => none
    | .kw .kwAlignof =>
      match rest with
      | u :: r2 => match u.kind with
        | .punct .lparen =>
          match attrTypeName r2 with
          | some (tn, tnRest) =>
            match tnRest with
            | v :: r3 => match v.kind with
              | .punct .rparen => some (AST.Expr.alignofType tn t.loc, r3)
              | _ => none
            | _ => none
          | _ => none
        | _ => none
      | _ => none
    | _ => none

/-- Precedence climb over attribute-argument tokens; stops before any token that is not a
    supported operator (the caller checks that everything was consumed). -/
private partial def attrExprPrec (toks : List Token) (minPrec : Nat) : Option (AST.Expr × List Token) :=
  match attrPrimary toks with
  | none => none
  | some (lhs, rest) => attrLoop lhs rest minPrec

private partial def attrLoop (lhs : AST.Expr) (toks : List Token) (minPrec : Nat) :
    Option (AST.Expr × List Token) :=
  match toks with
  | [] => some (lhs, [])
  | t :: rest =>
    match t.kind with
    | .punct p =>
      match attrBinPrec p with
      | some prec =>
        if prec < minPrec then some (lhs, toks)
        else
          match attrBinOp p, attrExprPrec rest (prec + 1) with
          | some op, some (rhs, rest2) => attrLoop (AST.Expr.binary op lhs rhs t.loc) rest2 minPrec
          | _, _ => none
      | _ =>
        -- the conditional operator (`aligned(1 ? 16 : 8)`): lowest precedence, right-assoc
        match p with
        | .question =>
          if 1 < minPrec then some (lhs, toks)
          else
            match attrExprPrec rest 0 with
            | some (tBranch, u :: r2) =>
              match u.kind with
              | .punct .colon =>
                match attrExprPrec r2 1 with
                | some (fBranch, r3) =>
                  attrLoop (AST.Expr.cond lhs tBranch fBranch t.loc) r3 minPrec
                | none => none
              | _ => none
            | _ => none
        | _ => some (lhs, toks)
    | _ => some (lhs, toks)
end

/-- Decode an attribute argument clause as an integer constant expression (`aligned(1 << 3)`,
    `aligned(2 * sizeof ...)` is out of scope): returns the expression only when every token
    was consumed. -/
private def attrExprOf (toks : List Token) : Option AST.Expr :=
  match attrExprPrec toks 0 with
  | some (e, []) => some e
  | _ => none

/-- The alignment of a complete object type (1 for incomplete ones), respecting a typedef
    `aligned(N)` requirement recorded in the qualifiers. -/
private def alignOfType (tags : TagTable) (t : QType) : Nat :=
  (t.alignOf? tags).getD 1

/-- A `size_t` product node of two size expressions. -/
private def mkSizeMul (a b : TExpr) (loc : SrcLoc) : TExpr :=
  TExpr.mk (.binary .mul a b) (CType.sizeT).q loc

/-- The byte size of the type `t` when it is already a VLA type (the recorded product) or,
    otherwise, its constant size; fails for an incomplete element type. -/
private def vlaBytes (t : QType) (recorded : Option TExpr) (loc : SrcLoc) : SemaM TExpr := do
  match recorded with
  | some b => return b
  | none =>
    let tags := (← get).tags
    match t.ty.sizeOf? tags with
    | some n => return intConstOf (n : Int) .ulong loc
    | none => semaFail loc "VLA of incomplete element type"

/-- An incomplete object type: `void` or an incomplete struct/union (§6.2.5p19, §6.7p7). -/
private def incompleteObjType (tags : TagTable) : CType → Bool
  | .void => true
  | .struct i | .union i => match tags[i]? with | some ti => !ti.complete | none => true
  | _ => false

/-- Does the type contain a VLA array dimension (i.e. is it variably modified)? -/
partial def hasVLADim : CType → Bool
  | .array _ (.vla _) => true
  | .array e _ => hasVLADim e.ty
  | .pointer t => hasVLADim t.ty
  | .func r ps _ _ => hasVLADim r.ty || ps.any (fun p => hasVLADim p.ty)
  | _ => false

/-! ## GNU type attributes: `packed` and `aligned`

The parser keeps GNU attributes (`ns := some "gnu"`, names stripped of `__` decoration,
arguments as raw tokens) on record specifiers, declaration specifiers, member declarations and
declarators. `packed`/`aligned` on a struct/union definition or on its members change the
layout (`Sema.Layout.layoutRecord`); the helpers below decode them.

-/

/-- Is `packed` present in an attribute list? -/
def attrsPacked (attrs : List AST.Attr) : Bool :=
  attrs.any fun a => a.ns == some "gnu" && a.name == "packed"

/-- The largest basic alignment (GCC's `BIGGEST_ALIGNMENT` on x86-64): the meaning of a bare
    `__attribute__((aligned))`. -/
def biggestAlignment : Nat := 16

/-- The alignment requirement of an `aligned` attribute list (0 = none). Bare `aligned` means
    `biggestAlignment`; only a plain integer constant argument is decoded (matching the
    attribute post-pass). -/
def alignedReqOf (attrs : List AST.Attr) : Nat :=
  attrs.foldl (fun acc a =>
    if a.ns == some "gnu" && a.name == "aligned" then
      match a.args with
      | some args => match args.toList with
        | [t] => match t.kind with | .intLit v _ _ _ => max acc v | _ => acc
        | _ => acc
      | none => max acc biggestAlignment
    else acc) 0

/-- The alignment requirement of an `aligned` attribute list (0 = none). Bare `aligned` means
    `biggestAlignment`; each argument is decoded as a general constant expression
    (`aligned(1 << 3)`, `aligned(sizeof(long))`, `aligned(_Alignof(long))`, `aligned((int)8)`,
    `aligned(1 ? 16 : 8)`, an integer literal, an enumerator, a `constexpr` object, ...) and
    validated individually (GCC semantics): a non-constant argument, a negative value or a
    value that is not a power of 2 is an error — an invalid requirement is never silently
    dropped or masked by a later, larger one. `aligned(0)` is accepted (GCC warns) and
    ignored. -/
private partial def alignedReqEval (h : SemaHooks) (attrs : List AST.Attr) : SemaM Nat := do
  let mut acc := 0
  for a in attrs do
    if a.ns == some "gnu" && a.name == "aligned" then
      match a.args with
      | none => acc := max acc biggestAlignment
      | some args =>
        match attrExprOf args.toList with
        | some e =>
          match ← tryConstInt h e with
          | some v =>
            if v < 0 then
              semaFail a.loc "requested alignment is negative"
            else if v != 0 && v.toNat &&& (v.toNat - 1) != 0 then
              -- GCC: `aligned(3)` is rejected, not rounded up
              semaFail a.loc "requested alignment is not a power of 2"
            else if v == 0 then
              pure ()  -- `aligned(0)`: accepted (GCC warns), no effect
            else
              acc := max acc v.toNat
          | none =>
            semaFail a.loc "requested alignment is not an integer constant"
        | none =>
          semaFail a.loc "requested alignment is not an integer constant"
    else pure ()
  return acc

/-- The GNU attributes carried by declaration specifiers (`.attrs` entries). -/
def specAttrsOf (specs : List AST.DeclSpec) : List AST.Attr :=
  specs.flatMap fun s => match s with | .attrs as => as | _ => []

/-- The helper entry points of the libc bit-int runtime (`libc/src/bitint`); a TU that
    declares a wide `_BitInt` may reference any of them through the lowering. -/
def bitintHelpers : List String :=
  ["add", "and", "cast", "cmp", "div", "eq0", "from_f32", "from_f64", "from_f80", "from_u64",
   "mul", "neg", "not", "or", "rem", "shl", "shr", "sub", "to_f32", "to_f64", "to_f80", "xor"]

/-- The helper entry points of the libc decimal-float runtime (`libc/src/dfp`); a TU that
    declares a decimal floating type may reference any of them through the lowering. -/
def dfpHelpers : List String :=
  (["add", "sub", "mul", "div", "cmp", "cmp_sig", "cmp_quiet", "neg"].flatMap (fun op =>
    ["__c23_bid32_" ++ op, "__c23_bid64_" ++ op, "__c23_bid128_" ++ op]) ++
  ["__c23_bid32_to_bid64", "__c23_bid64_to_bid32", "__c23_bid32_to_bid128",
   "__c23_bid64_to_bid128", "__c23_bid128_to_bid32", "__c23_bid128_to_bid64",
   "__c23_bid32_from_i64", "__c23_bid32_from_u64", "__c23_bid64_from_i64", "__c23_bid64_from_u64",
   "__c23_bid128_from_i64", "__c23_bid128_from_u64",
   "__c23_bid32_to_i64", "__c23_bid32_to_u64", "__c23_bid64_to_i64", "__c23_bid64_to_u64",
   "__c23_bid128_to_i64", "__c23_bid128_to_u64",
   "__c23_bid32_from_f32", "__c23_bid32_from_f64", "__c23_bid32_from_f80",
   "__c23_bid64_from_f32", "__c23_bid64_from_f64", "__c23_bid64_from_f80",
   "__c23_bid128_from_f32", "__c23_bid128_from_f64", "__c23_bid128_from_f80",
   "__c23_bid32_to_f32", "__c23_bid32_to_f64", "__c23_bid32_to_f80",
   "__c23_bid64_to_f32", "__c23_bid64_to_f64", "__c23_bid64_to_f80",
   "__c23_bid128_to_f32", "__c23_bid128_to_f64", "__c23_bid128_to_f80"])

/-! ## Declaration specifiers, declarators, records and enums

`specsToType`, the record/enum declarations, struct/union member collection and the declarator
application are mutually recursive (a struct member's declarator can carry function parameters
with their own specifiers; a `typeof` can name a record; …), so they live in one `mutual` block.
-/

/-- The typedef name the declaration specifiers are written with, when the declared type is
    exactly a typedef name (up to qualifiers): the specifiers name exactly one typedef and no
    other type specifier. A derived declarator (`my_size *p`, `my_size a[4]`) or any other
    type specifier (`typeof`, `_Atomic`, a record/enum specifier, `_Complex`) disqualifies the
    declaration. Debug information only (ELEC-500 MAN120); never affects types or layout. -/
def specTyName (specs : List AST.DeclSpec) : Option String :=
  if specs.any (fun s => s matches .typeSpec .complex) then none
  else
    -- outer `some`: a type specifier is present; inner: it names a typedef or not
    let named := specs.filterMap (fun s =>
      match s with
      | .typeSpec (.typedefName n _) => some (some n)
      | .typeSpec (.typeofExpr ..) | .typeSpec (.typeofType ..) | .typeSpec (.atomic _)
      | .typeSpec (.record ..) | .typeSpec (.enum ..) | .typeSpec .vaList => some none
      | _ => none)
    match named with
    | [some n] => some n
    | _ => none


/-- Record the per-member typedef names of a record definition (debug information only,
    ELEC-500 MAN120): replaces any entry for the same tag, keeps entries whose members are
    all unnamed out of the table. -/
private def recordMemberTyNames (id : TagId) (tyNames : List (Option String)) : SemaM Unit :=
  if tyNames.any (·.isSome) then
    modify fun s => { s with memberTyNames :=
      (match s.memberTyNames.findIdx? (fun p => p.1 == id) with
      | some i => s.memberTyNames.setIfInBounds i (id, tyNames)
      | none => s.memberTyNames.push (id, tyNames)) }
  else
    pure ()

mutual

/-- Resolve declaration specifiers to a base type and storage info (§6.7.2). -/
partial def specsToType (h : SemaHooks) (specs : List AST.DeclSpec) (loc : SrcLoc) :
    SemaM (QType × DeclInfo) := do
  let mut info : DeclInfo := {}
  let mut q : Quals := {}
  let mut ts : List AST.TypeSpec := []
  for s in specs do
    match s with
    | .storage .threadLocal => info := { info with threadLocal := true }
    | .storage sc =>
      if info.storage.isSome then
        semaFail loc "multiple storage classes in declaration specifiers"
      info := { info with storage := some sc, constexpr := sc == .constexpr }
    | .typeSpec t =>
      ts := ts ++ [t]
      -- remember `_Atomic (T)` for the `constexpr` check (the qualifier itself is ignored)
      if let .atomic _ := t then info := { info with atomicSpec := true }
    | .qual .const => q := { q with const := true }
    | .qual .volatile => q := { q with volatile := true }
    | .qual .restrict => q := { q with restrict := true }
    | .qual .atomic => info := { info with atomicSpec := true }   -- accepted, ignored (§6.7.2 still rejects it on `constexpr`)
    | .funcSpec .inline => info := { info with isInline := true }
    | .funcSpec .noreturn => info := { info with noreturn := true }
    | .attrs _ => pure ()
    | .align (.expr e) =>
      let v ← h.constInt e
      if v < 0 then semaFail loc "alignas has a negative value"
      info := { info with alignAs := some (max (info.alignAs.getD 0) v.toNat) }
    | .align (.type tn) =>
      let t ← h.typeName tn
      info := { info with alignAs := some (max (info.alignAs.getD 0) (alignOfType (← get).tags t)) }
  let count (x : AST.TypeSpec) := ts.filter (· == x) |>.length
  let has (x : AST.TypeSpec) := count x > 0
  let uns := has .unsigned
  -- Decimal floating types (C23 6.7.2p4: `_Decimal32`, `_Decimal64`, `_Decimal128`).
  -- Exactly one specifier, combined only with qualifiers — not with `long`, `short`,
  -- `signed`/`unsigned`, `_Complex`, `_BitInt` or any other type specifier (§6.7.2p3).
  let decCount := count .decimal32 + count .decimal64 + count .decimal128
  if 0 < decCount then
    if decCount != 1 then
      semaFail loc "invalid combination of decimal floating type specifiers"
    if has .void || has .bool || has .char || has .short || has .int || has .long ||
        has .float || has .double || has .signed || uns || has .complex ||
        ts.any (· matches .bitInt _) then
      semaFail loc "invalid combination of type specifiers"
    let k : DecKind := if has .decimal32 then .d32 else if has .decimal64 then .d64 else .d128
    for n in dfpHelpers do
      noteReferenced n
    return (.mk (CType.decimal k) q, info)
  -- `_Complex` (§6.7.3p4): `float _Complex`, `double _Complex`, `long double _Complex`
  -- in any specifier order. Plain `_Complex` is a GNU extension meaning
  -- `double _Complex` (GCC pedwarns); complex integer types are a GNU extension
  -- we do not implement.
  let complexSpec := has .complex
  -- `_BitInt(N)` (§6.7.2.2) — a C23 feature; GCC rejects it outright in C11/C17 mode
  match ts.find? (· matches .bitInt _) with
  | some (.bitInt e) =>
    unless (← getOpts).isC23 do
      pedWarn loc "_BitInt is a C23 feature"
    let w ← h.constInt e
    if w < 1 then
      semaFail loc "_BitInt width must be a positive constant"
    else if w > 65535 then
      semaFail loc "_BitInt width exceeds BITINT_MAXWIDTH (65535)"
    else if w == 1 && uns == false then
      semaFail loc "signed _BitInt of width 1 is invalid (minimum width is 2)"
    if (q.atomic || info.atomicSpec) && w > 64 then
      semaFail loc "'_Atomic' is not supported for wide _BitInt"
    -- wide `_BitInt` operations lower to calls into the libc bit-int runtime
    -- (`libc/src/bitint`); mark the helpers referenced so the IR verifier knows the
    -- symbols the lowering may emit (they are never defined in this TU).
    if 64 < w then
      for n in bitintHelpers do
        noteReferenced ("__c23_bitint_" ++ n)
    return (.mk (CType.int (.bitInt (¬ uns) w.toNat)) q, info)
  | _ => pure ()
  -- a typedef name, `typeof`, `_Atomic(T)`, a record, an enum or `__builtin_va_list`
  let isComplex (t : AST.TypeSpec) : Bool :=
    match t with
    | .typedefName .. | .typeofExpr .. | .typeofType .. | .atomic .. | .record .. | .enum .. | .vaList => true
    | _ => false
  let complex := ts.filter isComplex
  if 1 < complex.length then semaFail loc "too many type specifiers"
  match complex.head? with
  | some t =>
    let ty ←
      match t with
      | .typedefName n nloc =>
        match ← lookupOrd n with
        | some (.typedef ty) => pure ty
        | _ => semaFail nloc s!"unknown type name '{n}'"
      | .typeofExpr e unq =>
        let te ← h.expr e
        pure (if unq then te.ty.unqual else te.ty)
      | .typeofType tn unq =>
        let t ← h.typeName tn
        pure (if unq then t.unqual else t)
      | .atomic tn =>
        let t ← h.typeName tn
        match t.ty with
        | .int k => if k.isWideBitInt then semaFail loc "'_Atomic' is not supported for wide _BitInt"
        | _ => pure ()
        pure t.unqual
      | .record isUnion rattributes tag ms _ =>
          -- the record's own attributes plus any `__attribute__` among the specifiers
          -- (`struct B { char c; } __attribute__((aligned(16)));`) appertain to the type
          declareRecord h loc isUnion tag ms (rattributes ++ specAttrsOf specs)
      | .enum _ tag fixed ens _ => declareEnum h loc tag fixed ens
      | .vaList => pure CType.vaList.q
      | _ => semaFail loc "invalid combination of type specifiers"
    -- `_Complex` applied to a typedef / typeof / ... : only real floating types (§6.7.3p1)
    if complexSpec then
      match ty.ty with
      | .float k => return (.mk (.complex k) (ty.quals.union q), info)
      | _ => semaFail loc "not supported: _Complex with a non-floating type"
    return (.mk ty.ty (ty.quals.union q), info)
  | none =>
    let ty : CType ←
      if complexSpec then
        -- `_Complex` with an integer type: complex integers are a GNU extension
        -- (GCC: "complex integer types are not supported")
        if has .void || has .bool || has .char || has .short || has .int ||
            has .signed || uns || 2 ≤ count .long then
          semaFail loc "not supported: complex integer types (a GNU extension)"
        if has .long && has .double then pure (.complex .longDouble)
        else if has .double then pure (.complex .double)
        else if has .float then pure (.complex .float)
        else if has .long then semaFail loc "invalid combination of type specifiers"
        else do
          pedWarn loc "ISO C does not support plain 'complex' meaning 'double complex'"
          pure (.complex .double)
      else if has .void then pure .void
      else if has .bool then pure (.int .bool)
      else if has .char then pure (.int (if uns then .uchar else if has .signed then .schar else .char))
      else if has .short then pure (.int (if uns then .ushort else .short))
      else if 2 ≤ count .long then pure (.int (if uns then .ullong else .llong))
      else if has .long then
        if has .double then pure (.float .longDouble)
        else if has .float then semaFail loc "invalid combination of type specifiers"
        else pure (.int (if uns then .ulong else .long))
      else if has .double then
        if has .float then semaFail loc "invalid combination of type specifiers"
        else pure (.float .double)
      else if has .float then pure (.float .float)
      else if has .int || has .signed || uns then pure (.int (if uns then .uint else .int))
      else semaFail loc "missing type specifier"
    return (.mk ty q, info)

/-- Apply declarator derivations (§6.7.6). `ds` lists the derivations from the identifier
    outward, so they are applied to the base type from the last to the first. Returns the type
    and, for a VLA type, the runtime size in bytes: a right-nested product
    `count · (bytes of the element type)` whose tail is the element-type size. -/
partial def applyDerivedFull (h : SemaHooks) (base : QType) (ds : List AST.Derived)
    (loc : SrcLoc) : SemaM (QType × Option TExpr) := do
  let mut t := base
  let mut vla : Option TExpr := none
  for d in ds.reverse do
    match d with
    | .pointer qs _ =>
      t := .mk (CType.pointer t) (starQuals qs)
    | .array _ _ size _ =>
      -- §6.7.6.2p1: the element type shall be complete and shall not be a function type
      if t.ty.isFunction then
        semaFail loc "array of functions"
      if incompleteObjType (← get).tags t.ty then
        semaFail loc "array element has incomplete type"
      -- GCC: an array whose element alignment exceeds the element size cannot
      -- keep elements 1..n-1 on the required boundary; reject at the array
      -- construction (the diagnostic fires even for an unknown bound).
      match t.ty.sizeOf? (← get).tags with
      | some sz =>
        if (t.alignOf? (← get).tags).getD 1 > sz then
          semaFail loc "alignment of array elements is greater than element size"
      | none => pure ()
      match size with
      | .none => t := (CType.array t .unknown).q
      | .star => t := (CType.array t .unknown).q
      | .expr e =>
        match ← tryConstInt h e with
        | some n =>
          if n < 0 then semaFail loc "array size must be positive"
          -- §6.7.6.2p1 requires a positive size; GCC's GNU dialect accepts
          -- zero-length arrays as an extension, strict ISO mode rejects them.
          if n == 0 then
            -- GCC accepts zero-length arrays in every dialect; the diagnostic is a
            -- pedwarn (warning under -pedantic, error under -pedantic-errors only)
            pedWarn loc "ISO C forbids zero-size array"
          t := (CType.array t (.known n.toNat)).q
          -- a constant dimension outside a VLA multiplies the size
          vla := vla.map (fun b => mkSizeMul (intConstOf n) b loc)
        | none =>
          let sz ← h.rvalue e
          -- §6.7.6.2p1: the array size shall have integer type
          unless sz.ty.ty.isInteger do
            semaFail loc "array size is not an integer"
          -- §6.7.6.2p7: a variably modified type shall not appear at file scope
          if (← atFileScope) then
            semaFail loc "variably modified type at file scope"
          let id ← nextUniq
          let elemBytes ← vlaBytes t vla loc
          t := (CType.array t (.vla id)).q
          vla := some (mkSizeMul (mkCast .intToInt sz (CType.sizeT).q) elemBytes loc)
    | .func params variadic _ =>
      -- §6.7.6.3p1: a function shall not return an array or a function type
      if t.ty.isArray then
        semaFail loc "function cannot return an array type"
      if t.ty.isFunction then
        semaFail loc "function cannot return a function type"
      -- The parameter scope begins with the declarator: a later parameter declarator
      -- can refer to an earlier parameter (e.g. `int a[n]` after `int n`).
      pushScope
      let mut ps : List QType := []
      let mut seen : List String := []
      for p in params do
        let (pt, _) ← specsToType h p.specs p.decl.loc
        let (pty0, _) ← applyDerivedFull h pt p.decl.derived p.decl.loc
        -- array and function parameters decay to pointers (§6.7.6.3)
        let pty := match pty0.ty with
          | .array e _ => (CType.pointer e).q
          | .func .. => (CType.pointer pty0).q
          | _ => pty0
        if pty0.ty.isVoid || incompleteObjType (← get).tags pty0.ty then
          semaFail p.decl.loc "parameter has incomplete type"
        match p.decl.name with
        | some n =>
          if seen.contains n then
            semaFail p.decl.loc s!"duplicate parameter name '{n}'"
          seen := n :: seen
          declareOrd n (.local 0 pty)
        | none => pure ()
        ps := ps ++ [pty]
      t := (CType.func t ps variadic true).q
      popScope
    | .funcOld names _ =>
      -- phase 2 (C11/C17): non-prototype function declarator. Contract stub: `f()` becomes a
      -- function type without prototype; identifier lists are handled by PH2-STD-SEMA.
      if t.ty.isArray then
        semaFail loc "function cannot return an array type"
      if t.ty.isFunction then
        semaFail loc "function cannot return a function type"
      unless names.isEmpty do
        semaFail loc "identifier list in a function declarator that is not part of a definition"
      t := (CType.func t [] false false).q
  return (t, vla)

/-- `alignas` requirement from declaration specifiers (0 = none). -/
partial def alignSpecValue (h : SemaHooks) (specs : List AST.DeclSpec) : SemaM Nat := do
  let mut a := 0
  for s in specs do
    match s with
    | .align (.expr e) =>
      let v ← h.constInt e
      if v < 0 then semaFail {} "alignas has a negative value"
      a := max a v.toNat
    | .align (.type tn) =>
      let t ← h.typeName tn
      a := max a (alignOfType (← get).tags t)
    | _ => pure ()
  return a

/-- Check one member item (declarator + optional bit-field width). -/
partial def memberItem (h : SemaHooks) (base : QType) (loc : SrcLoc)
    (item : Option AST.Declarator × Option AST.Expr) : SemaM (Option Member) := do
  let (d, w) := item
  let width : Option Nat ←
    match w with
    | none => pure none
    | some e =>
      let v ← h.constInt e
      if v < 0 then semaFail loc "bit-field width is negative"
      pure (some v.toNat)
  match d with
  | none => return some { name := none, ty := base, bitWidth := width }
  | some d =>
    let (ty, _) ← applyDerivedFull h base d.derived d.loc
    if ty.ty.isFunction then semaFail d.loc "member cannot have function type"
    if width == some 0 && d.name.isSome then semaFail d.loc "zero-width bit-field must be unnamed"
    if let some bw := width then
      unless ty.ty.isInteger do semaFail loc "bit-field has non-integer type"
      match ty.ty with
      | .int k => if k.isWideBitInt then semaFail loc "bit-field of wide _BitInt is not supported"
      | _ => pure ()
      match ty.ty.sizeOf? (← get).tags with
      | some sz => if sz * 8 < bw then semaFail loc "bit-field width exceeds its type"
      | none => pure ()
    return some { name := d.name, ty := ty, bitWidth := width }

/-- Members (and per-member `alignas` requirements, and the typedef name each member is
    declared with, when its declared type is exactly a typedef name) of a struct/union
    definition. Anonymous struct/union members (C11 6.7.2.1p13: inline definition, no
    declarator) are kept as unnamed members of record type; member lookup resolves through
    them. -/
partial def collectMembers (h : SemaHooks) (ms : List AST.MemberDecl) :
    SemaM (List Member × List Nat × List Bool × List (Option String)) := do
  let mut out : List Member := []
  let mut aligns : List Nat := []
  let mut packed : List Bool := []
  let mut tyNames : List (Option String) := []
  for m in ms do
    match m with
    | .field mas specs items loc =>
      let (base, _) ← specsToType h specs loc
      -- attributes appertaining to the whole member declaration (leading + among specifiers)
      let mattrs := mas ++ specAttrsOf specs
      let defAlign := max (← alignSpecValue h specs) (alignedReqOf mattrs)
      let defPacked := attrsPacked mattrs
      if items.isEmpty then
        -- anonymous struct/union member: an inline untagged record definition with no declarator
        let isAnon := specs.any (fun s =>
          s matches .typeSpec (.record _ _ none (some _) _))
        if isAnon && base.ty.isRecord then
          out := out ++ [{ name := none, ty := base }]
          aligns := aligns ++ [defAlign]
          packed := packed ++ [defPacked]
          tyNames := tyNames ++ [specTyName specs]
      else
        for i in items do
          if let some mem ← memberItem h base loc i then
            -- §6.7.2.1p8: member names shall be unique
            if let some n := mem.name then
              if out.any (fun m => m.name == some n) then
                semaFail loc s!"duplicate member '{n}'"
            -- per-declarator attributes refine this member's alignment/packing
            let iattrs := match i with
              | (some d, _) => d.attrs
              | _ => []
            out := out ++ [mem]
            aligns := aligns ++ [max defAlign (alignedReqOf iattrs)]
            packed := packed ++ [defPacked || attrsPacked iattrs]
            tyNames := tyNames ++ [match i with
              | (some d, _) => if d.derived.isEmpty then specTyName specs else none
              | (none, _) => specTyName specs]
    | .staticAssert _ _ _ => pure ()
  return (out, aligns, packed, tyNames)

/-- Declare a struct/union (§6.7.2.3): definition or reference; returns its type. `attrs` are
    the type attributes (`packed`, `aligned`) appertaining to the specifier. -/
partial def declareRecord (h : SemaHooks) (loc : SrcLoc) (isUnion : Bool)
    (tag : Option String) (members : Option (List AST.MemberDecl))
    (attrs : List AST.Attr := []) : SemaM QType := do
  let kind : TagKind := if isUnion then .union else .struct
  let mkTy (id : TagId) : QType := (if isUnion then CType.union id else CType.struct id).q
  match tag, members with
  | none, none => semaFail loc "anonymous struct/union must have a definition"
  | some n, none =>
    -- reference or forward declaration
    match ← lookupTag n with
    | some id => return mkTy id
    | none =>
      let id ← addTag { kind := kind, name := some n, loc := loc }
      declareTag n id
      return mkTy id
  | tag, some ms =>
    let packed := attrsPacked attrs
    let recAlign := alignedReqOf attrs
    let (raw, aligns, mpacked, mtyNames) ← collectMembers h ms
    -- §6.7.2.1p18: a flexible array member is only allowed as the last member of a
    -- struct with at least one other member; never in a union
    let isFam (m : Member) : Bool := m.ty.ty matches .array _ .unknown
    if isUnion && raw.any isFam then
      semaFail loc "flexible array member in a union"
    if raw.all isFam && raw.length > 0 then
      semaFail loc "flexible array member must be the last member"
    let ti0 : TagInfo := { kind := kind, name := tag, members := raw, loc := loc }
    let ti ← match layoutRecord (← get).tags ti0 aligns packed mpacked recAlign with
      | .ok ti => pure ti
      | .error e => semaFail e.loc e.msg
    match tag with
    | none =>
      let id ← addTag ti
      recordMemberTyNames id mtyNames
      return mkTy id
    | some n =>
      match ← lookupTagCurrent n with
      | some id =>
        let t ← getTag id
        if t.kind != kind then semaFail loc s!"'{n}' defined as wrong kind of tag"
        if t.complete then
          -- C23 §6.7.2.3p1: a struct/union may be redefined in the same scope when the
          -- content is the same (same members, same layout).
          if t.members == ti.members && t.size == ti.size && t.align == ti.align
              && t.hasFlexArray == ti.hasFlexArray then
            recordMemberTyNames id mtyNames
            return mkTy id
          semaFail loc s!"redefinition of '{n}'"
        setTag id ti
        recordMemberTyNames id mtyNames
        return mkTy id
      | none =>
        -- not declared in the current scope: the definition shadows any outer tag
        let id ← addTag ti
        declareTag n id
        recordMemberTyNames id mtyNames
        return mkTy id

/-- Declare an enum (§6.7.2.4): definition with enumerators or reference. -/
partial def declareEnum (h : SemaHooks) (loc : SrcLoc) (tag : Option String)
    (underlying : Option AST.TypeName) (ens : Option (List AST.Enumerator)) : SemaM QType := do
  let existing ← match tag with
    | some n => lookupTag n
    | none => pure none
  match ens with
  | none =>
    match tag with
    | none => semaFail loc "anonymous enum must have enumerators"
    | some n =>
      match existing with
      | some id => return (CType.enum id).q
      | none =>
        let id ← addTag { kind := .enum, name := some n, loc := loc }
        declareTag n id
        return (CType.enum id).q
  | some es =>
    -- fixed underlying type (C23 `enum E : T`) or chosen from the value range
    let fixedK ← match underlying with
      | none => pure none
      | some tn =>
        let t ← h.typeName tn
        match t.ty with
        | .int k => pure (some k)
        | _ => semaFail loc "enum underlying type must be an integer type"
    -- enumerator values (§6.7.2.3): explicit or previous + 1; each enumerator is
    -- declared before the next is evaluated, so `B = A + 1` can see `A`
    let mut vals : List (String × Int) := []
    let mut prev : Option Int := none
    for e in es do
      if vals.any (fun (n, _) => n == e.name) then
        semaFail loc s!"duplicate enumerator '{e.name}'"
      let v ← match e.value with
        | some x => h.constInt x
        | none => match prev with
          | some pv => pure (pv + 1)
          | none => pure 0
      declareOrd e.name (.enumConst v (CType.int .int).q)
      vals := vals ++ [(e.name, v)]
      prev := some v
    let k ← match fixedK with
      | some k => pure k
      | none =>
        let fits (k : IntKind) := vals.all (fun (_, v) => k.inRange v)
        let nonNeg := vals.all (fun (_, v) => 0 ≤ v)
        -- GCC-compatible choice: when every enumerator is non-negative the underlying
        -- type is `unsigned int` (so e.g. a 2-bit bit-field of value 2 reads back as 2).
        if nonNeg && fits .uint then pure .uint
        else if fits .int then pure .int
        else if fits .long then pure .long
        else if nonNeg && fits .ulong then pure .ulong
        else if fits .llong then pure .llong
        else if nonNeg && fits .ullong then pure .ullong
        else semaFail loc "enumerator value out of range"
    for (n, v) in vals do
      declareOrd n (.enumConst v (CType.int k).q)
    let ti : TagInfo := { kind := .enum, name := tag, complete := true, size := k.size,
                          align := k.size, enumUnderlying := some k, enumFixed := underlying.isSome,
                          enumerators := vals, loc := loc }
    -- §6.7.2.3p6: a definition completes a forward-declared enum with the same tag
    -- (the fixed underlying type, if both are given, must agree)
    let id ← match tag with
      | some n => do
        match ← lookupTagCurrent n with
        | some tid => do
          let prevTag ← getTag tid
          if prevTag.kind != .enum then
            semaFail loc s!"'{n}' defined as wrong kind of tag"
          if prevTag.complete && !(prevTag.enumerators == vals && prevTag.enumUnderlying == some k) then
            semaFail loc s!"redefinition of '{n}'"
          setTag tid { ti with loc := prevTag.loc }
          pure tid
        | none => addTag ti
      | none => addTag ti
    match tag with
    | some n => declareTag n id
    | none => pure ()
    return (CType.enum id).q

end

/-- Apply declarator derivations (§6.7.6) to a base type. -/
def applyDerived (h : SemaHooks) (base : QType) (ds : List AST.Derived)
    (loc : SrcLoc) : SemaM QType := do
  let (t, _) ← applyDerivedFull h base ds loc
  return t

/-- Resolve a type name (§6.7.7): specifiers + abstract declarator. -/
def resolveTypeName (h : SemaHooks) (tn : AST.TypeName) : SemaM QType := do
  let (base, _) ← specsToType h tn.specs tn.decl.loc
  applyDerived h base tn.decl.derived tn.decl.loc

/-- Does `specs` declare a typedef? -/
def isTypedefSpec (specs : List AST.DeclSpec) : Bool :=
  specs.any (fun s => s matches .storage .typedef)

/-- Is `specs` a C23 `auto` type-inference declaration (no type specifier, `auto` storage)? -/
def isAutoInference (specs : List AST.DeclSpec) : Bool :=
  !specs.any (fun s => s matches .typeSpec _) &&
  specs.any (fun s => s matches .storage .auto)

/-- Create a static-storage object (§6.9). `tyName` is debug information only (ELEC-500 MAN120). -/
private def addStaticObject (name : String) (ty : QType) (align : Nat)
    (init : Option (List DataItem)) (isStatic : Bool) (readOnly : Bool)
    (threadLocal : Bool) (loc : SrcLoc) (tyName : Option String := none) : SemaM Unit :=
  addGlobal { name := name, ty := ty, align := align, init := init, isStatic := isStatic,
              isThreadLocal := threadLocal, readOnly := readOnly, loc := loc, tyName := tyName }

/-- Check a file-scope (re)declaration of `name` against the existing entry (§6.7p3):
    the same kind of entity (object vs function) and compatible types are required. -/
def checkFileRedecl (name : String) (ty : QType) (loc : SrcLoc) : SemaM Unit := do
  let st ← get
  match st.fileSyms.get? name with
  | none => pure ()
  | some (prev, _, _, _) =>
    if prev.ty.isFunction != ty.ty.isFunction then
      semaFail loc s!"'{name}' redeclared as a different kind of entity"
    else if match prev.ty, ty.ty with
      | .func r1 _ _ p1, .func r2 _ _ p2 =>
        -- §6.7.6.3: with a non-prototyped declaration only the return type is checked
        -- here (the parameter lists are completed by the definition)
        !(compatible st.tags r1 r2) || (p1 && p2 && prev != ty)
      | _, _ => !(compatible st.tags prev ty) then
      semaFail loc s!"conflicting types for '{name}'"

/-- File-scope object (§6.9.2): a definition, a tentative definition or an `extern` declaration.
    `tyName` is debug information only (ELEC-500 MAN120). -/
private def fileObject (h : SemaHooks) (name : String) (ty : QType) (info : DeclInfo)
    (init : Option AST.Initializer) (loc : SrcLoc) (tyName : Option String := none) : SemaM Unit := do
  -- §6.7.2: a `constexpr` object has internal linkage (gcc: it is `static` + `const`)
  let link : Linkage := if info.storage == some .static || info.constexpr then .internal else .external
  let internal := link == .internal
  let align : Nat := max ((ty.alignOf? (← get).tags).getD 1) (info.alignAs.getD 0)
  -- §6.7.2: a `constexpr` object is const, requires an initializer, and its type shall not
  -- be volatile, `_Atomic` or variably modified (§6.7.2p5)
  let ty := if info.constexpr then ty.withQuals { ty.quals with const := true } else ty
  if info.constexpr then
    if ty.quals.volatile then
      semaFail loc "'constexpr' object cannot be volatile"
    if ty.quals.atomic || info.atomicSpec then
      semaFail loc "'constexpr' object cannot be '_Atomic'"
    if hasVLADim ty.ty then
      semaFail loc "'constexpr' object cannot have a variably modified type"
    unless init.isSome do
      semaFail loc "constexpr declaration requires an initializer"
  -- §6.7p7: an object with static storage duration shall have a complete type
  unless info.storage == some .extern do
    if incompleteObjType (← get).tags ty.ty then
      semaFail loc s!"variable '{name}' has an incomplete type"
  -- §6.7p3: redeclaration compatibility
  checkFileRedecl name ty loc
  let st0 ← get
  let wasDefined := match st0.fileSyms.get? name with
    | some (_, _, d, _) => d
    | none => false
  if init.isSome && wasDefined then
    semaFail loc s!"redefinition of '{name}'"
  match init with
  | some i =>
    -- §6.2.1p7: the identifier's scope begins at the end of its declarator, so the
    -- initializer may refer to the object itself (e.g. `.next = &obj[1]`).
    declareOrd name (.global name ty link)
    -- a definition replaces a tentative definition's `_Alignas` placeholder (§6.9.2);
    -- the object keeps the maximum alignment declared for it
    let prevAlign := ((st0.globals.find? (fun g0 => g0.name == name && g0.init.isNone)).map (·.align)).getD 0
    modify (fun s => { s with globals := s.globals.filter (fun g0 => !(g0.name == name && g0.init.isNone)) })
    -- `constexpr`: validate the initializer and build the compile-time value first (§6.7.2p5),
    -- so its diagnostics win over the static-initializer walk
    let cvM ←
      if info.constexpr then
        (fun p => pure (some p)) (← constexprObjValue h ty name name i)
      else
        pure none
    let cv := cvM
    let (ty2, items) ← h.staticInit ty i
    addStaticObject name ty2 (max align prevAlign) (some items) internal (ty2.quals.const) info.threadLocal loc (tyName := tyName)
    declareOrd name (.global name ty2 link)
    -- `constexpr` object: also register the compile-time value (§6.7.2.1), so later
    -- constant expressions (array sizes, enum values, case labels) can use it.
    if let some (tyC, v) := cv then
      declareOrd name (.constexprObj (.global name) tyC v)
    modify (fun s => { s with fileSyms := s.fileSyms.insert name (ty2, link, true, false) })
  | none =>
    if info.storage == some .extern then
      unless (← get).fileSyms.contains name do
        declareOrd name (.global name ty link)
        modify (fun s => { s with fileSyms := s.fileSyms.insert name (ty, link, false, false) })
    else
      -- Tentative definition (§6.9.2): storage is provided at the end of the TU unless a
      -- definition appears first; a redeclaration may complete an incomplete type.
      let st ← get
      let complete := (ty.ty.sizeOf? st.tags).isSome
      let (t, l, d) := match st.fileSyms.get? name with
        | none => (ty, link, false)
        | some (t0, l0, d0, _) =>
          let c0 := (t0.ty.sizeOf? st.tags).isSome
          ((if c0 || !complete then t0 else ty), l0, d0)
      declareOrd name (.global name t l)
      -- `_Alignas` / `_Thread_local` on a tentative definition: the storage is emitted by
      -- `finishTU`, which only knows the type alignment, so record the requested alignment
      -- and the thread-local flag on a placeholder global now (§6.7.5, §6.7.2.4); repeated
      -- declarations keep the maximum alignment, and a definition with an initializer
      -- replaces the placeholder.
      if info.alignAs.isSome || info.threadLocal then
        let prev := ((st.globals.find? (fun g0 => g0.name == name && g0.init.isNone)).map (·.align)).getD 0
        let a := max (max ((t.alignOf? st.tags).getD 1) (info.alignAs.getD 0)) prev
        let g : TGlobal := { name := name, ty := t, align := a, init := none,
                             isStatic := l == .internal, isThreadLocal := info.threadLocal, loc := loc,
                             tyName := tyName }
        modify (fun s =>
          match s.globals.findIdx? (fun g0 => g0.name == name && g0.init.isNone) with
          | some i => { s with globals := s.globals.setIfInBounds i g }
          | none => { s with globals := s.globals.push g })
      modify (fun s => { s with fileSyms := s.fileSyms.insert name (t, l, d, !d) })

/-- Run an initializer check; on failure record the error and return `none` so the caller can
    still declare the object (REV-DIAG F4: a failed initializer must not undeclare the name). -/
private def initCheck {α : Type} (x : SemaM α) : SemaM (Option α) := fun s =>
  match x s with
  | .ok (r, s') => .ok (some r, s')
  | .error e => .ok (none, { s with warnings := s.warnings.push e, errors := s.errors.push e })

/-- Block-scope object (§6.7): automatic, `static`, `extern` or `constexpr`. Returns the
    statements to execute at the declaration point (local declarations with initializers).
    `tyName` is debug information only (ELEC-500 MAN120). -/
private def blockObject (h : SemaHooks) (name : String) (ty : QType) (info : DeclInfo)
    (init : Option AST.Initializer) (vlaSz : Option TExpr) (loc : SrcLoc)
    (tyName : Option String := none) : SemaM (List TStmt) := do
  -- §6.7.1p5: a block-scope `thread_local` declaration shall include `static` or `extern`
  if info.threadLocal && !(info.storage == some .static || info.storage == some .extern) then
    semaFail loc "_Thread_local at block scope requires static or extern storage"
  match info.storage with
  | some .static =>
    -- block-scope static: static storage with a unique internal name
    if vlaSz.isSome || hasVLADim ty.ty then
      semaFail loc "static object cannot have a variably modified type"
    let uname ← freshName name
    let align := max ((ty.alignOf? (← get).tags).getD 1) (info.alignAs.getD 0)
    let mut tyF := ty
    match init with
    | some i =>
      match ← initCheck (h.staticInit ty i) with
      | some (ty2, items) =>
        -- the initializer may complete an incomplete type (`static int a[] = {…}`)
        tyF := ty2
        addStaticObject uname ty2 align (some items) true (ty2.quals.const) info.threadLocal loc (tyName := tyName)
      | none =>
        addStaticObject uname ty align none true (ty.quals.const) info.threadLocal loc (tyName := tyName)
    | none => addStaticObject uname ty align none true (ty.quals.const) info.threadLocal loc (tyName := tyName)
    declareOrd name (.global uname tyF .internal)
    return []
  | some .extern =>
    -- block-scope extern: refers to a file-scope symbol (§6.2.2p4)
    if vlaSz.isSome || hasVLADim ty.ty then
      semaFail loc "extern object cannot have a variably modified type"
    if init.isSome then semaFail loc "block-scope extern declaration cannot have an initializer"
    declareOrd name (.global name ty .external)
    return []
  | some .constexpr =>
    -- constexpr object (§6.7.2): const, no linkage, value known at compile time, and
    -- static storage (a unique internal symbol) for the runtime reads
    if ty.quals.volatile then
      semaFail loc "'constexpr' object cannot be volatile"
    if ty.quals.atomic || info.atomicSpec then
      semaFail loc "'constexpr' object cannot be '_Atomic'"
    if hasVLADim ty.ty then
      semaFail loc "'constexpr' object cannot have a variably modified type"
    let some i := init
      | semaFail loc "constexpr declaration requires an initializer"
    if (← lookupOrdCurrent name).isSome then
      semaFail loc s!"redefinition of '{name}'"
    let tyC := ty.withQuals { ty.quals with const := true }
    let uname ← freshName name
    let align := max ((ty.alignOf? (← get).tags).getD 1) (info.alignAs.getD 0)
    let (tyV, val) ← constexprObjValue h tyC name uname i
    let (ty2, items) ← h.staticInit tyC i
    addStaticObject uname ty2 align (some items) true true false loc (tyName := tyName)
    declareOrd name (.constexprObj (.global uname) tyV val)
    return []
  | _ =>
    -- automatic object (incl. C23 `auto` with inferred type)
    if (← lookupOrdCurrent name).isSome then
      semaFail loc s!"redefinition of '{name}'"
    -- §6.7p7: an automatic object must have a complete type
    if incompleteObjType (← get).tags ty.ty then
      semaFail loc s!"variable '{name}' has an incomplete type"
    let id ← newLocal { name := name, ty := ty,
                         align := max ((ty.alignOf? (← get).tags).getD 1) (info.alignAs.getD 0),
                         isRegister := info.storage == some .register,
                         vlaSize := vlaSz, loc := loc, tyName := tyName }
    declareOrd name (.local id ty)
    match init with
    | none => return [.declLocal id none]
    | some i =>
      -- A pointer-to-VLA object (`int (*p)[n]`) lowers through the VLA path (dynamic
      -- alloca), which cannot take an initializer tree: emit the initialization as a
      -- separate assignment statement instead.
      if ty.ty.isPointer && vlaSz.isSome then
        match i with
        | .expr e =>
          let rhs ← convertAssignCtx .init h (← h.rvalue e) ty.unqual loc
          let lhs : TExpr := .mk (.var (.local id)) ty loc
          return [.declLocal id none, .expr (TExpr.mk (.assign lhs rhs) ty.unqual loc)]
        | _ => semaFail loc "unsupported initializer for pointer to variably modified type"
      -- the initializer may complete an incomplete type (`int b[] = {…}`): declare the
      -- object with the completed type (§6.7.10). A failed initializer still declares the
      -- object with its declared type, so later uses do not produce bogus
      -- undeclared-identifier cascades (REV-DIAG F4).
      match ← initCheck (h.localInit ty i) with
      | some (ty2, ti) =>
        modifyFn fun f => { f with locals := f.locals.set! id { f.locals[id]! with ty := ty2 } }
        declareOrd name (.local id ty2)
        return [.declLocal id (some ti)]
      | none => return [.declLocal id none]

/-- Analyze a declaration (§6.7) at block or file scope. -/
def analyzeDeclaration (h : SemaHooks) (d : AST.Decl) : SemaM (List TStmt) := do
  match d with
  | .staticAssert c m loc =>
    let v ← h.constInt c
    if v == 0 then
      match m with
      | some m => semaFail loc s!"static assertion failed: {m}"
      | none => semaFail loc "static assertion failed"
    return []
  | .attrDecl _ _ => return []
  | .normal attrs specs inits loc =>
    -- typedef declarations (§6.7.8)
    if isTypedefSpec specs then
      let (base, _) ← specsToType h specs loc
      for i in inits do
        let some name := i.decl.name | semaFail i.decl.loc "typedef requires a name"
        if i.init.isSome then semaFail loc "typedef cannot have an initializer"
        let ty ← applyDerived h base i.decl.derived i.decl.loc
        -- GNU `__attribute__((aligned(N)))` on a typedef: record the strictest requirement
        -- in the type's qualifiers so that it propagates to objects, members and
        -- `__alignof__` (GCC semantics); alias chains inherit it through the qualifiers.
        let req ← alignedReqEval h (attrs ++ specAttrsOf specs ++ i.decl.attrs)
        let ty :=
          if req == 0 then ty
          else ty.withQuals { ty.quals with align := max (ty.quals.align.getD 0) req }
        -- §6.7p3: a typedef may only be redeclared with the same type
        match ← lookupOrdCurrent name with
        | some (.typedef prev) =>
          unless prev == ty do
            semaFail i.decl.loc s!"typedef redefinition with different types ('{name}')"
        | some _ => semaFail i.decl.loc s!"'{name}' redeclared as different kind of entity"
        | none =>
          -- record the typedef for debug information (ELEC-500 MAN120)
          modify fun s => { s with typedefs := s.typedefs.push (name, ty) }
        declareOrd name (.typedef ty)
      return []
    -- C23 `auto` type inference: `auto x = e;` — the type comes from the initializer.
    -- In C11/C17 `auto` is only a storage class, so `auto x = e;` (no type specifier)
    -- is invalid.
    if isAutoInference specs then
      unless (← getOpts).isC23 do
        semaFail loc "C23 'auto' type inference is not available in C11/C17"
      let mut out : List TStmt := []
      for i in inits do
        let some name := i.decl.name | semaFail i.decl.loc "declaration requires a name"
        let some ini := i.init | semaFail i.decl.loc "auto declaration requires an initializer"
        let .expr e := ini | semaFail i.decl.loc "auto declaration requires an expression initializer"
        let v ← h.rvalue e
        let ty := v.ty.unqual
        out := out ++ (← blockObject h name ty { storage := some .auto } i.init none i.decl.loc)
      return out
    let (base, info) ← specsToType h specs loc
    let fileScope ← atFileScope
    -- C23 6.9p2: `register` / `auto` shall not appear in an external declaration
    if fileScope && (info.storage == some .register || info.storage == some .auto) then
      semaFail loc "storage class not allowed at file scope"
    -- C23 6.7.9p2: a declaration with no declarator only declares a tag type
    -- (`struct S;`, `union U;`, `enum E;`); otherwise nothing is declared (`int bool;`).
    if inits.isEmpty && !(base.ty.isRecord || base.ty matches .enum _) then
      semaFail loc "declaration does not declare anything"
    let mut out : List TStmt := []
    for i in inits do
      let some name := i.decl.name | semaFail i.decl.loc "declaration requires a name"
      let (ty, vlaSz) ← applyDerivedFull h base i.decl.derived i.decl.loc
      -- the typedef name when the declared type is exactly a typedef name (debug info, MAN120)
      let tyName : Option String := if i.decl.derived.isEmpty then specTyName specs else none
      -- C23 6.7.3p4: `restrict` shall be used only for objects of pointer type
      if ty.quals.restrict && !(ty.ty.isPointer || ty.ty.isArray) then
        semaFail i.decl.loc "restrict qualifier on a non-pointer type"
      if ty.ty.isFunction then
        -- function declaration (definitions are handled by `checkFunctionDef`)
        -- §6.7p3: redeclaration compatibility with an existing file-scope entity
        if fileScope then checkFileRedecl name ty i.decl.loc
        -- §6.7.1p6: a block-scope function declaration shall have no storage
        -- class other than `extern`
        unless fileScope do
          if info.storage.isSome && info.storage != some .extern then
            semaFail i.decl.loc "storage class not allowed in a block-scope function declaration"
        let link : Linkage := if info.storage == some .static then .internal else .external
        declareOrd name (.global name ty link)
        if fileScope then
          modify (fun s => { s with fileSyms := s.fileSyms.insert name (ty, link, false, false) })
      else if fileScope then
        fileObject h name ty info i.init i.decl.loc (tyName := tyName)
      else
        out := out ++ (← blockObject h name ty info i.init vlaSz i.decl.loc (tyName := tyName))
    return out
