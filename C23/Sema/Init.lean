/-
  C23.Sema.Init — initialization (§6.7.10): scalar initializers, brace-enclosed lists with
  designators (`.member`, `[index]`), brace elision, nested aggregates, unions (first named
  member), anonymous struct/union members, character arrays from string literals, arrays of
  unknown size completed from the initializer, empty initializer `{}` (C23), zero-init of the
  rest, static-storage initializers as exact bytes + relocations (address constants).

  OWNER: task W2-SINIT. STATUS: implemented.

  Model:
  * `initObj` initializes one object from one initializer; the walk over a braced list
    (`walkList`) handles arrays (index designators) and records (`.field` designators;
    anonymous struct/union members are transparent for designators and the sequential walk).
  * Brace elision: an aggregate subobject initialized from an expression (that is not a
    string literal for a character array) consumes the following items of the enclosing list.
  * After a designated initializer the "current object" continues inside the designated
    subaggregate (§6.7.9p17 / C23 §6.7.10); unions accept at most one initializer (their
    first member); excess initializers are an error.
-/
import C23.Sema.Env
import C23.Sema.ExprOps
import C23.Sema.Types
import C23.Sema.ConstEval
import C23.Lex.Literal

namespace C23.Sema
open C23.TAST

/-! ### Helpers -/

/-- One item of a braced initializer list: designators + initializer. -/
private abbrev IPair := List AST.Designator × AST.Initializer

/-- The source location of an initializer. -/
private def initLoc : AST.Initializer → SrcLoc
  | .expr e => e.loc
  | .list _ l => l

/-- Is `t` an aggregate type (array or record)? -/
private def isAggTy : CType → Bool
  | .array _ _ | .struct _ | .union _ => true
  | _ => false

/-- Is `t` an array type? -/
private def isArrayTy : CType → Bool
  | .array _ _ => true
  | _ => false

/-- Is `t` a record type (struct or union)? -/
private def isRecTy : CType → Bool
  | .struct _ | .union _ => true
  | _ => false

private def natMax (a b : Nat) : Nat := if a ≥ b then a else b

/-- May an array of element type `t` be initialized by a string literal of encoding `enc`? -/
private def strElemOk (c23 : Bool) (enc : Encoding) (t : CType) : Bool :=
  match enc, t with
  | .plain, .int k => k == .char || k == .schar || k == .uchar
  | .utf8, .int k => k == .uchar || (!c23 && k == .char)
  | .utf16, .int .ushort => true
  | .utf32, .int .uint => true
  | .wide, .int .int => true
  | _, _ => false

/-- Size in bytes of one code unit of a string literal of encoding `enc`. -/
private def strUnit (enc : Encoding) : Nat :=
  match enc with | .utf16 => 2 | .utf32 | .wide => 4 | _ => 1

/-- The encoding and code units of a string literal, or `none`. -/
private def strLitOf? : AST.Expr → Option (Encoding × Array Nat)
  | .strLit enc units _ => some (enc, units)
  | _ => none

/-- Initialize an array of character type from a string literal (§6.7.10p17–19).
    Returns the string item and the completed element count. -/
private def strArrayInit (ty : QType) (enc : Encoding) (units : Array Nat) (loc : SrcLoc) :
    SemaM (InitItem × Nat) := do
  let tags := (← get).tags
  match ty with
  | .mk (.array elem len) _ =>
    unless strElemOk (← getOpts).isC23 enc elem.ty do
      semaFail loc "cannot initialize this array from a string literal of this encoding"
    let usz := strUnit enc
    if elem.ty.sizeOf? tags != some usz then
      semaFail loc "string literal element size does not match the array element type"
    let n ←
      match len with
      | .known n => pure n
      | .unknown => pure (units.size + 1)
      | _ => semaFail loc "cannot initialize a variable-length array from a string literal"
    if n < units.size then
      semaFail loc "excess elements in string initializer"
    -- C23: the array may be exactly as long as the string (no terminating null)
    let cnt := min (units.size + 1) n
    pure (.string 0 units usz cnt, n)
  | _ => semaFail loc "string literal initializer for a non-array object"

/-- `{ "..." }` — a character array initialized from a single braced string literal. -/
private def bracedStr? (c23 : Bool) (ty : QType) (l : List IPair) : Option (Encoding × Array Nat × SrcLoc) :=
  match l with
  | [([], .expr e)] =>
    match strLitOf? e with
    | some (enc, units) =>
      match ty with
      | .mk (.array elem _) _ => if strElemOk c23 enc elem.ty then some (enc, units, e.loc) else none
      | _ => none
    | none => none
  | _ => none

/-- Shift the offsets of `its` (relative to a subobject) by `base` bytes. -/
private def shiftItems (base : Nat) (its : List InitItem) : List InitItem :=
  its.map (fun it =>
    match it with
    | .store off e bf => .store (off + base) e bf
    | .string off u usz cnt => .string (off + base) u usz cnt)

/-- Split a list tail into its undesignated prefix and the rest: a sub-walk entered for a
    chained designator may only consume items without designators of its own — the
    designated ones belong to the enclosing walk (§6.7.10p7). -/
private def undesignatedSplit (l : List IPair) : List IPair × List IPair :=
  (l.takeWhile (fun p => p.1.isEmpty), l.dropWhile (fun p => p.1.isEmpty))

/-! ### Flattened record members -/

/-- View of a record member for the initializer walk: a subobject at byte offset `off`. -/
private structure Leaf where
  off : Nat
  ty : QType
  name : Option String
  pos : Nat
  deriving BEq

private inductive LeafMode where
  | seq
  | all
  deriving BEq

/-- The sequential cursor after having initialized `leaf`: the next leaf in `seq` after
    it, or (if `leaf` is not sequentially initializable, e.g. a non-first union member)
    the first leaf of a later top-level member. -/
private def nextLeaf (seq : List Leaf) (leaf : Leaf) : Nat :=
  let rec go (k : Nat) (ls : List Leaf) : Nat :=
    match ls with
    | [] => seq.length
    | l :: rest =>
      if l == leaf then k + 1
      else if l.pos > leaf.pos then k
      else go (k + 1) rest
  go 0 seq

/-! ### The initializer walk -/

mutual

/-- Initialize the subobject of type `ty` from `ini`, where `rest` is the tail of the
    enclosing braced list after `ini` (the subobject may consume items from it by brace
    elision). `top` is true only for the whole object being initialized (§6.7.10p13:
    there an aggregate may only be initialized from a braced list or, for a character
    array, a string literal). Returns the items (offsets relative to the subobject), the
    number of items of `rest` consumed after `ini` itself, the possibly completed type,
    and whether the initializer covers the whole object (no implicit zeroing needed). -/
private partial def initObj (top : Bool) (h : SemaHooks) (ty : QType) (ini : AST.Initializer)
    (rest : List IPair) : SemaM (List InitItem × Nat × QType × Bool) := do
  -- C23 §6.7.10p2: the entity to be initialized shall not be a variable length array
  if top then
    match ty.ty with
    | .array _ (.vla _) => semaFail (initLoc ini) "variable length array cannot be initialized"
    | _ => pure ()
  match ini with
  | .list l loc =>
    let (its, tail, ty1, full) ← walkList h ty l loc
    unless tail.isEmpty do
      semaFail loc "excess elements in initializer"
    return (its, 0, ty1, full)
  | .expr e =>
    match ty.ty with
    | .array elem _ =>
      match strLitOf? e with
      | some (enc, units) =>
        if strElemOk (← getOpts).isC23 enc elem.ty then
          let (it, n) ← strArrayInit ty enc units e.loc
          let full := match it with | .string _ _ _ cnt => cnt == n | _ => false
          return ([it], 0, .mk (.array elem (.known n)) ty.quals, full)
        else
          if top then
            semaFail e.loc "invalid initializer for an aggregate object"
          -- brace elision: the first element is initialized from `e` and the following items
          let (its, tail, ty1, full) ← walkList h ty (([], .expr e) :: rest) e.loc
          return (its, rest.length - tail.length, ty1, full)
      | _ =>
        if top then
          semaFail e.loc "invalid initializer for an aggregate object"
        -- brace elision: the first element is initialized from `e` and the following items
        let (its, tail, ty1, full) ← walkList h ty (([], .expr e) :: rest) e.loc
        return (its, rest.length - tail.length, ty1, full)
    | _ =>
      if isRecTy ty.ty then
        let tags := (← get).tags
        let v ← h.rvalue e
        if compatible tags v.ty ty.unqual then
          -- §6.7.10p13: whole-object copy from a compatible expression
          let v' ← convertAssignCtx .init h v ty.unqual e.loc
          return ([.store 0 v' none], 0, ty, true)
        else if top then
          semaFail e.loc "invalid initializer for an aggregate object"
        else
          -- brace elision: the first member is initialized from `e` and the following items
          let (its, tail, ty1, full) ← walkList h ty (([], .expr e) :: rest) e.loc
          return (its, rest.length - tail.length, ty1, full)
      else
        let v ← h.rvalue e
        let v' ← convertAssignCtx .init h v ty.unqual e.loc
        return ([.store 0 v' none], 0, ty, true)

/-- Walk a braced initializer list for an object of type `ty`. Returns the items (offsets
    relative to `ty`), the unconsumed tail of the list, the possibly completed type, and
    whether the whole object is covered. -/
private partial def walkList (h : SemaHooks) (ty : QType) (l : List IPair) (loc : SrcLoc) :
    SemaM (List InitItem × List IPair × QType × Bool) := do
  match l with
  | [] => return ([], [], ty, false)          -- `{}`: zero-initialise (C23 §6.7.10)
  | _ =>
    match ty.ty with
    | .array elem len => walkArray h elem len ty.quals l loc
    | .struct id => do
      let ti ← getTag id
      walkRecord h ti ty l loc
    | .union id => do
      let ti ← getTag id
      walkRecord h ti ty l loc
    | _ =>
      -- a scalar may be initialized from a single braced expression (§6.7.9p11)
      match l with
      | [([], .expr e)] =>
        let v ← h.rvalue e
        let v' ← convertAssignCtx .init h v ty.unqual e.loc
        return ([.store 0 v' none], [], ty, true)
      | _ => semaFail loc "invalid initializer for scalar object"

/-- Walk a braced initializer list for an array of `elem` with length `len`. -/
private partial def walkArray (h : SemaHooks) (elem : QType) (len : ArrayLen) (q : Quals)
    (l : List IPair) (loc : SrcLoc) :
    SemaM (List InitItem × List IPair × QType × Bool) := do
  let tags := (← get).tags
  let esz ←
    match elem.ty.sizeOf? tags with
    | some s => pure s
    | none => semaFail loc "cannot initialize an array of incomplete element type"
  let top : Option Nat := match len with | .known n => some n | _ => none
  match bracedStr? (← getOpts).isC23 (.mk (.array elem len) q) l with
  | some (enc, units, sloc) =>
    let (it, n) ← strArrayInit (.mk (.array elem len) q) enc units sloc
    let full := match it with | .string _ _ _ cnt => cnt == n | _ => false
    return ([it], [], .mk (.array elem (.known n)) q, full)
  | none =>
    let (its, hi, full, tail) ← walkArrayGo h elem esz top loc 0 0 [] true l
    let n := top.getD hi
    let full := match top with | some m => full && hi ≥ m | none => full
    return (its, tail, .mk (.array elem (.known n)) q, full)

/-- The array walk: `i` is the next sequential element index, `hi` one past the highest
    touched index (completes arrays of unknown size). -/
private partial def walkArrayGo (h : SemaHooks) (elem : QType) (esz : Nat) (top : Option Nat)
    (loc : SrcLoc) (i hi : Nat) (its : List InitItem) (full : Bool) (rest : List IPair) :
    SemaM (List InitItem × Nat × Bool × List IPair) := do
  match rest with
  | [] => return (its, hi, full, [])
  | (ds, ini) :: rt =>
    match ds with
    | [] =>
      let lim := top.getD (i + 1)
      -- the array is full: hand the remaining items back to the enclosing walk (brace
      -- elision); a top-level excess is rejected by `initObj`
      if i ≥ lim then return (its, hi, full, (ds, ini) :: rt)
      let (its1, used, _, f1) ← initObj false h elem ini rt
      walkArrayGo h elem esz top loc (i + 1) (natMax hi (i + 1))
        (its ++ shiftItems (i * esz) its1) (full && f1) (rt.drop used)
    | .index de :: ds1 =>
      let n ← h.constInt de
      if n < 0 then semaFail loc "negative array index in initializer"
      let idx := n.toNat
      let lim := top.getD (idx + 1)
      if idx ≥ lim then semaFail loc s!"array designator index {idx} is out of bounds"
      let full := false        -- a designator was used
      let (its1, tail, f1) ←
        if ds1.isEmpty then
          let (its1, used, _, f1) ← initObj false h elem ini rt
          pure (its1, rt.drop used, f1)
        else
          -- the sub-walk only sees the undesignated prefix; the designated items belong
          -- to this walk (§6.7.10p7)
          let (pre, outside) := undesignatedSplit rt
          let (its1, tail, _, f1) ← walkList h elem ((ds1, ini) :: pre) loc
          pure (its1, tail ++ outside, f1)
      walkArrayGo h elem esz top loc (idx + 1) (natMax hi (idx + 1))
        (its ++ shiftItems (idx * esz) its1) (full && f1) tail
    | .field _ :: _ => semaFail loc "field designator in array initializer"

/-- Walk a braced initializer list for a record. -/
private partial def walkRecord (h : SemaHooks) (ti : TagInfo) (ty : QType) (l : List IPair)
    (loc : SrcLoc) : SemaM (List InitItem × List IPair × QType × Bool) := do
  let seq ← leavesOf ti .seq 0 0
  let all ← leavesOf ti .all 0 0
  let (its, tail, full) ← walkRecordGo h seq all (ti.kind == .union) loc 0 [] true l
  return (its, tail, ty, full)

/-- The record walk: `k` is the cursor into `seq` (the sequential members). A field
    designator selects its target regardless of the cursor (§6.7.9p17: the current object
    is restored); other items continue at the cursor. -/
private partial def walkRecordGo (h : SemaHooks) (seq all : List Leaf) (isUnion : Bool)
    (loc : SrcLoc) (k : Nat) (its : List InitItem) (full : Bool) (rest : List IPair) :
    SemaM (List InitItem × List IPair × Bool) := do
  match rest with
  | [] => return (its, [], full && k ≥ seq.length)
  | (ds, ini) :: rt =>
    match ds with
    | .field name :: _ =>
      match all.find? (fun lf => lf.name == some name) with
      | none => semaFail loc s!"unknown field '{name}' in initializer"
      | some leaf =>
        let k1 := nextLeaf seq leaf
        let full := false        -- a designator was used
        match ds.tail with
        | [] =>
          let (its1, used, _, f1) ← initObj false h leaf.ty ini rt
          walkRecordGo h seq all isUnion loc k1 (its ++ shiftItems leaf.off its1)
            (full && f1) (rt.drop used)
        | ds1 =>
          let (inside, outside) := undesignatedSplit rt
          let (its1, tail, _, f1) ← walkList h leaf.ty ((ds1, ini) :: inside) loc
          walkRecordGo h seq all isUnion loc k1 (its ++ shiftItems leaf.off its1)
            (full && f1) (tail ++ outside)
    | _ =>
      match seq.get? k with
      | none =>
        -- the sequential members are exhausted; hand the rest back to the enclosing
        -- walk (brace elision); a top-level excess is rejected by `initObj`
        return (its, (ds, ini) :: rt, full && k ≥ seq.length)
      | some leaf =>
        let (its1, used, _, f1) ← initObj false h leaf.ty ini rt
        walkRecordGo h seq all isUnion loc (k + 1) (its ++ shiftItems leaf.off its1)
          (full && f1) (rt.drop used)

/-- Flatten the initializable members of a record into leaves. Anonymous struct/union
    members are transparent; unnamed bit-fields are padding. `mode = .seq` is the
    sequential-initialization view (an anonymous union contributes its first member
    only); `mode = .all` lists every named member (for designator lookup). -/
private partial def leavesOf (ti : TagInfo) (mode : LeafMode) (base : Nat) (pos : Nat) :
    SemaM (List Leaf) := do
  let ls ← leavesGo ti.members mode base pos 0
  if ti.kind == .union && mode == .seq then
    match ls with
    | l :: _ => return ls.takeWhile (fun x => x.pos == l.pos)
    | [] => return []
  else return ls

/-- Recursive step of `leavesOf` over the member list (`j` = member index). -/
private partial def leavesGo (ms : List Member) (mode : LeafMode) (base : Nat) (pos : Nat)
    (j : Nat) : SemaM (List Leaf) := do
  match ms with
  | [] => return []
  | m :: rest =>
    let l ← leafOne m mode base pos j
    let rs ← leavesGo rest mode base pos (j + 1)
    return l ++ rs

/-- Leaves of one member: named members are leaves themselves, unnamed bit-fields are
    padding. Anonymous struct/union members are transparent for designators (`.all` mode
    expands them) but are themselves sequentially initializable as a whole (`.seq` mode
    keeps the member as a single leaf, §6.7.2.1p12). -/
private partial def leafOne (m : Member) (mode : LeafMode) (base : Nat) (pos : Nat)
    (j : Nat) : SemaM (List Leaf) := do
  match m.name, m.bitWidth with
  | some _, _ => return [{ off := base + m.offset, ty := m.ty, name := m.name, pos := pos + j }]
  | none, some _ => return []
  | none, none =>
    match m.ty.ty with
    | .struct id | .union id => do
      let sub ← getTag id
      match mode with
      | .seq => return [{ off := base + m.offset, ty := m.ty, name := m.name, pos := pos + j }]
      | .all =>
        let subs ← leavesOf sub .all (base + m.offset) 0
        return subs.map (fun l => { l with pos := pos + j })
    | _ => return []

end

/-! ### Constant folding for static data (integers, enums, floats) -/

/-- The `IntKind` of an integer- or enum-typed type (the shared `tintKind?` misses enums). -/
private def tintKindE? (tags : TagTable) : CType -> Option IntKind :=
  fun t => match t with
  | .int k => some k
  | .enum id => (tags[id]?).bind (fun ti => ti.enumUnderlying)
  | _ => none

/-- The exact value of a float bit pattern as a rational `(num, den)` (den > 0);
    `none` for inf/nan patterns. -/
private def bitsRat? : FloatKind -> Nat -> Option (Bool × Nat × Int)
  | .float, bits =>
    let exp : Int := Int.ofNat ((bits >>> 23) &&& 0xFF)
    let frac : Nat := bits &&& 0x7FFFFF
    if exp == 255 then none
    else if exp == 0 then some (bits >>> 31 == 1, frac, -149)
    else some (bits >>> 31 == 1, frac + 0x800000, exp - 150)
  | .double, bits =>
    let exp : Int := Int.ofNat ((bits >>> 52) &&& 0x7FF)
    let frac : Nat := bits &&& 0xFFFFFFFFFFFFF
    if exp == 2047 then none
    else if exp == 0 then some (bits >>> 63 == 1, frac, -1074)
    else some (bits >>> 63 == 1, frac + 0x10000000000000, exp - 1075)
  | .longDouble, bits =>
    let exp : Int := Int.ofNat ((bits >>> 64) &&& 0x7FFF)
    let mant : Nat := bits &&& 0xFFFFFFFFFFFFFFFF
    if exp == 32767 then none
    else if exp == 0 then some (bits >>> 79 == 1, mant, -16445)
    else some (bits >>> 79 == 1, mant, exp - 16446)

/-- The exact rational `(num, den)` (den > 0) of -mant * 2^e2 when `neg`, else mant * 2^e2. -/
private def ratOf (neg : Bool) (mant : Nat) (e2 : Int) : Int × Nat :=
  let s : Int := if neg then -(mant : Int) else (mant : Int)
  if e2 >= 0 then (s * 2 ^ e2.toNat, 1) else (s, 2 ^ (-e2).toNat)

/-- Round the positive rational `num / den` to `p` bits of precision with normal exponent
    range `[emin, emax]` (round-half-even). Returns `(q, e)` with value = q * 2^e and
    q < 2^p; `none` on overflow. -/
private def roundRat (p : Nat) (emin emax : Int) (num den : Nat) : Option (Nat × Int) :=
  if num == 0 then some (0, 0)
  else
    let n := C23.Lex.Literal.Round.floorLog2 num den
    let ue := if n - (p - 1 : Int) >= emin - (p - 1 : Int) then n - (p - 1 : Int) else emin - (p - 1 : Int)
    let (a, b) := if ue >= 0 then (num, den * 2 ^ ue.toNat) else (num * 2 ^ (-ue).toNat, den)
    let q := C23.Lex.Literal.Round.roundHalfEven a b
    if q >= 2 ^ p then
      if ue + 1 + (p - 1 : Int) > emax then none else some (q / 2, ue + 1)
    else
      if ue + (q.log2 : Int) > emax then none else some (q, ue)

/-- Precision and normal exponent range of each format (true, unbiased exponents). -/
private def fkFmt : FloatKind -> Nat × Int × Int
  | .float => (24, -126, 127)
  | .double => (53, -1022, 1023)
  | .longDouble => (64, -16382, 16383)

/-- IEEE bit pattern (sign bit included) of -q * 2^e when `neg`, else q * 2^e, in the
    format of `fk`. -/
private def encFloat : FloatKind -> Bool -> Nat -> Int -> Nat
  | .float, neg, q, e =>
    let s : Nat := if neg then 0x80000000 else 0
    if q == 0 then s
    else if e >= -126 then s + (e + 150).toNat * 0x800000 + (q - 0x800000)
    else s + q
  | .double, neg, q, e =>
    let s : Nat := if neg then 0x8000000000000000 else 0
    if q == 0 then s
    else if e >= -1022 then s + (e + 1075).toNat * 0x10000000000000 + (q - 0x10000000000000)
    else s + q
  | .longDouble, neg, q, e =>
    let s : Nat := if neg then 0x80000000000000000000 else 0
    if q == 0 then s
    else if e >= -16382 then s + (e + 16446).toNat * 0x10000000000000000 + q
    else s + q

/-- Precision and normal exponent range of the float type `t`, if any. -/
private def fkFmtOf (t : CType) : Option (Nat × Int × Int) :=
  match t with
  | .float fk => some (fkFmt fk)
  | _ => none

/-- Mantissa and exponent-field widths of each format. -/
private def fkPE : FloatKind -> Nat × Nat
  | .float => (23, 8)
  | .double => (52, 11)
  | .longDouble => (64, 15)

/-- Canonical bit pattern (sign included) of an infinity / quiet NaN in the format of
    `fk`: all-ones exponent, zero fraction for inf; integer + quiet bit for NaN (the
    x87 80-bit format carries an explicit integer bit at `p-1`). -/
private def encSpecial (fk : FloatKind) (neg : Bool) (isInf : Bool) : Nat :=
  let pe := fkPE fk
  let p := pe.1
  let e := pe.2
  let sign := if neg then 1 <<< (p + e) else 0
  let exp := ((1 <<< e) - 1) <<< p
  let intBit := if p == 64 then 1 <<< 63 else 0
  let quiet := if p == 64 then 1 <<< 62 else 1 <<< (p - 1)
  sign ||| exp ||| (if isInf then intBit else intBit ||| quiet)

/-- The literal's bit pattern re-encoded into the format `fk`: a literal of the target
    format keeps its exact bits (NaN payload included); a non-finite special (inf / NaN,
    which has no rational form to round through) is re-encoded, NaN becoming quiet.
    `none` when a finite cross-format value needs the arithmetic path. -/
private def floatSpecialBits? (fk : FloatKind) (f : FloatBits) : Option Nat :=
  if f.kind == fk then some f.bits
  else
    let pe := fkPE f.kind
    let p1 := pe.1
    let e1 := pe.2
    let sign := f.bits >>> (p1 + e1) == 1
    let exp := (f.bits >>> p1) &&& ((1 <<< e1) - 1)
    -- the fraction without the x87 explicit integer bit
    let frac := if p1 == 64 then f.bits &&& ((1 <<< 63) - 1) else f.bits &&& ((1 <<< p1) - 1)
    if exp == (1 <<< e1) - 1 then some (encSpecial fk sign (frac == 0)) else none


mutual
/-- Evaluate an integer constant expression; `none` if not constant. Result is in range of the type. -/
private partial def evalIntE? (tags : TagTable) (e : TExpr) : Option Int :=
  match e.kind with
  | .intConst v => some v
  | .cast .intToInt x => do
    let v ← evalIntE? tags x
    match tintKindE? tags e.ty.ty with
    | some k => some (k.wrap v)
    | none => none
  | .cast .floatToInt x => do
    let (n, d) ← foldFloat? tags x
    let k ← tintKindE? tags e.ty.ty
    some (k.wrap (if n >= 0 then Int.ofNat (n.natAbs / d) else -(Int.ofNat (n.natAbs / d))))
  | .cast .toBool x => do
    let v ← evalIntE? tags x
    some (if v == 0 then 0 else 1)
  | .cast .noop x => evalIntE? tags x
  | .unary op x => do
    let v ← evalIntE? tags x
    let k ← tintKindE? tags e.ty.ty
    match op with
    | .neg => some (k.wrap (-v))
    | .bitNot => some (k.wrap (~~~v))
    | .logNot => some (if v == 0 then 1 else 0)
  | .binary op a b => do
    let x ← evalIntE? tags a
    let y ← evalIntE? tags b
    let k ← tintKindE? tags e.ty.ty
    evalIntBinT op k x y
  | .cmp op a b => do
    let x ← evalIntE? tags a
    let y ← evalIntE? tags b
    some (match op with
      | .lt => if x < y then 1 else 0
      | .gt => if x > y then 1 else 0
      | .le => if x ≤ y then 1 else 0
      | .ge => if x ≥ y then 1 else 0
      | .eq => if x == y then 1 else 0
      | .ne => if x != y then 1 else 0)
  | .logAnd a b =>
    match evalIntE? tags a with
    | none => none
    | some 0 => some 0
    | some _ =>
      match evalIntE? tags b with
      | none => none
      | some 0 => some 0
      | some _ => some 1
  | .logOr a b =>
    match evalIntE? tags a with
    | none => none
    | some 0 =>
      match evalIntE? tags b with
      | none => none
      | some 0 => some 0
      | some _ => some 1
    | some _ => some 1
  | .cond c t e =>
    match evalIntE? tags c with
    | none => none
    | some cv => do
      let r ← evalIntE? tags (if cv != 0 then t else e)
      match tintKindE? tags e.ty.ty with
      | some k => some (k.wrap r)
      | none => none
  | _ => none


/-- Fold a float-typed expression to the exact rational `(num, den)` (den > 0) of its value,
    every float-typed node rounded through its own IEEE encoding (round-half-even).
    `none` if not constant or not representable. -/
private partial def foldFloat? (tags : TagTable) (e : TExpr) : Option (Int × Nat) :=
  let r : Option (Int × Nat) :=
    match e.kind with
    | .floatConst f =>
      match bitsRat? f.kind f.bits with
      | some (neg, mant, e2) => some (ratOf neg mant e2)
      | none => none
    | .unary .neg x => do
      let (n, d) ← foldFloat? tags x
      some (-n, d)
    | .binary .add a b => do
      let (n1, d1) ← foldFloat? tags a
      let (n2, d2) ← foldFloat? tags b
      some (n1 * d2 + n2 * d1, d1 * d2)
    | .binary .sub a b => do
      let (n1, d1) ← foldFloat? tags a
      let (n2, d2) ← foldFloat? tags b
      some (n1 * d2 - n2 * d1, d1 * d2)
    | .binary .mul a b => do
      let (n1, d1) ← foldFloat? tags a
      let (n2, d2) ← foldFloat? tags b
      some (n1 * n2, d1 * d2)
    | .binary .div a b => do
      let (n1, d1) ← foldFloat? tags a
      let (n2, d2) ← foldFloat? tags b
      if n2 == 0 then none
      else if n2 < 0 then some (-(n1 * d2), d1 * n2.natAbs)
      else some (n1 * d2, d1 * n2.natAbs)
    | .cast .intToFloat x => do
      let v ← evalIntE? tags x
      some (v, 1)
    | .cast .floatToFloat x => foldFloat? tags x
    | .cast .noop x => foldFloat? tags x
    | _ => none
  match r with
  | none => none
  | some (num, den) =>
    match fkFmtOf e.ty.ty with
    | some (fk, emin, emax) =>
      match roundRat fk emin emax num.natAbs den with
      | some (q, ex) => some (ratOf (num < 0) q ex)
      | none => none
    | none => none
end

/-! ### IEEE-aware folding for static float initializers (Annex F.8.2 / F.8.5) -/

/-- An exact floating-point value: NaN, ±inf, ±0, or a nonzero exact rational
    (`fin num den`, `den > 0`, `num ≠ 0`). Each node of an initializer expression is
    rounded through its own format after combining. -/
private inductive FVal where
  | nan (neg : Bool)
  | inf (neg : Bool)
  | zero (neg : Bool)
  | fin (num : Int) (den : Nat)

/-- The sign bit of a value (the sign of the nonzero rational for `fin`). -/
private def fvalSign : FVal → Bool
  | .nan n => n
  | .inf n => n
  | .zero n => n
  | .fin n _ => n < 0

/-- IEEE negation: a sign-bit flip, NaN included. -/
private def fNeg : FVal → FVal
  | .nan n => .nan (!n)
  | .inf n => .inf (!n)
  | .zero n => .zero (!n)
  | .fin n d => .fin (-n) d

/-- IEEE addition (on exact values; the exact zero sum of two opposites is +0,
    zero signs AND). -/
private def fAdd (a b : FVal) : FVal :=
  match a, b with
  | .nan _, _ => a
  | _, .nan _ => b
  | .inf na, .inf nb => if na == nb then a else .nan na
  | .inf _, _ => a
  | _, .inf _ => b
  | .zero na, .zero nb => .zero (na && nb)
  | .zero _, .fin _ _ => b
  | .fin _ _, .zero _ => a
  | .fin n1 d1, .fin n2 d2 =>
    let n := n1 * d2 + n2 * d1
    if n == 0 then .zero false else .fin n (d1 * d2)

/-- IEEE multiplication (result sign = XOR of operand signs). -/
private def fMul (a b : FVal) : FVal :=
  let s := fvalSign a != fvalSign b
  match a, b with
  | .nan _, _ => a
  | _, .nan _ => b
  | .inf _, .inf _ => .inf s
  | .inf _, .zero _ => .nan s
  | .zero _, .inf _ => .nan s
  | .inf _, .fin _ _ => .inf s
  | .fin _ _, .inf _ => .inf s
  | .zero _, _ => .zero s
  | _, .zero _ => .zero s
  | .fin n1 d1, .fin n2 d2 => .fin (n1 * n2) (d1 * d2)

/-- IEEE division (result sign = XOR of operand signs). -/
private def fDiv (a b : FVal) : FVal :=
  match a, b with
  | .nan _, _ => a
  | _, .nan _ => b
  | .inf na, .inf _ => .nan na
  | .inf na, .zero nb => .inf (na != nb)
  | .inf na, .fin nb _ => .inf (na != decide (nb < 0))
  | .zero na, .inf nb => .zero (na != nb)
  | .zero na, .zero _ => .nan na
  | .zero na, .fin nb _ => .zero (na != decide (nb < 0))
  | .fin n1 _, .inf nb => .zero (decide (n1 < 0) != nb)
  | .fin n1 _, .zero _ => .inf (decide (n1 < 0))
  | .fin n1 d1, .fin n2 d2 =>
    let num : Int := n1 * d2
    .fin (if n2 < 0 then -num else num) (d1 * n2.natAbs)

/-- Float arithmetic on exact values; `none` for operators that are not float
    arithmetic (such a node would not be float-typed anyway). -/
private def fBin? (op : BinOp) (a b : FVal) : Option FVal :=
  match op with
  | .add => some (fAdd a b)
  | .sub => some (fAdd a (fNeg b))
  | .mul => some (fMul a b)
  | .div => some (fDiv a b)
  | _ => none

/-- The exact value of a float literal: a format value (±0, ±inf, NaN, or a rational
    exact in its own format). -/
private def fvalOfBits (f : FloatBits) : FVal :=
  let pe := fkPE f.kind
  let p := pe.1
  let e := pe.2
  let sign := f.bits >>> (p + e) == 1
  let exp := (f.bits >>> p) &&& ((1 <<< e) - 1)
  let frac := if p == 64 then f.bits &&& ((1 <<< 63) - 1) else f.bits &&& ((1 <<< p) - 1)
  if exp == (1 <<< e) - 1 then
    if frac == 0 then .inf sign else .nan sign
  else
    match bitsRat? f.kind f.bits with
    | some (neg, m, e2) =>
      let nd := ratOf neg m e2
      if nd.1 == 0 then .zero neg else .fin nd.1 nd.2
    | none => .nan sign

/-- Round an exact value to the format `(p, emin, emax)` (round-half-even); overflow
    becomes ±inf, underflow to zero keeps the sign. -/
private def fvalRound (p : Nat) (emin emax : Int) (v : FVal) : FVal :=
  match v with
  | .nan n => .nan n
  | .inf n => .inf n
  | .zero n => .zero n
  | .fin num den =>
    match roundRat p emin emax num.natAbs den with
    | some (q, ex) =>
      let nd := ratOf (num < 0) q ex
      if nd.1 == 0 then .zero (num < 0) else .fin nd.1 nd.2
    | none => .inf (num < 0)

/-- The IEEE bit pattern (sign included) of a format-rounded exact value. -/
private def fvalBits (fk : FloatKind) (v : FVal) : Nat :=
  let pe := fkPE fk
  let signPos := pe.1 + pe.2
  match v with
  | .nan neg => encSpecial fk neg false
  | .inf neg => encSpecial fk neg true
  | .zero neg => if neg then 1 <<< signPos else 0
  | .fin num den =>
    let fmt := fkFmt fk
    match roundRat fmt.1 fmt.2.1 fmt.2.2 num.natAbs den with
    | some (q, ex) => encFloat fk (num < 0) q ex
    | none => encSpecial fk (num < 0) true

/-- Fold a float-typed expression to its exact IEEE value (Annex F.8.2): every node is
    rounded through its own type's format; NaN / inf / ±0 are first-class. `none` if not
    constant. -/
private partial def foldFVal? (tags : TagTable) (e : TExpr) : Option FVal :=
  let v : Option FVal :=
    match e.kind with
    | .floatConst f => some (fvalOfBits f)
    | .unary .neg x => (foldFVal? tags x).map fNeg
    | .binary op a b => do
      let x ← foldFVal? tags a
      let y ← foldFVal? tags b
      fBin? op x y
    | .cast .intToFloat x => do
      let v ← evalIntE? tags x
      some (FVal.fin v 1)
    | .cast .floatToFloat x => foldFVal? tags x
    | .cast .noop x => foldFVal? tags x
    | _ => none
  match v with
  | none => none
  | some r =>
    match fkFmtOf e.ty.ty with
    | some p => some (fvalRound p.1 p.2.1 p.2.2 r)
    | none => none

/-- Bytes (little-endian) of a constant `float`-typed initializer, or `none`. -/
private def floatStatic? (tags : TagTable) (e : TExpr) : Option (List DataItem) :=
  match e.ty.ty with
  | .float fk =>
    -- a literal of the target format keeps its exact bits (covers inf / NaN, which
    -- have no rational value to round); also through a float↔float conversion
    let litBits : Option Nat :=
      match e.kind with
      | .floatConst f => floatSpecialBits? fk f
      | .cast .floatToFloat arg =>
        match arg.kind with
        | .floatConst f => floatSpecialBits? fk f
        | _ => none
      | _ => none
    match litBits with
    | some b => some [.bytes (intToBytes fk.size (Int.ofNat b))]
    | none =>
      match foldFVal? tags e with
      | some v => some [.bytes (intToBytes fk.size (Int.ofNat (fvalBits fk v)))]
      | none => none
  | _ => none

/-- Bytes (little-endian) of a constant scalar initializer, or an address constant.
    Like `evalStatic?` but with enum-aware integer folding and full float folding. -/
private def evalStaticE? (tags : TagTable) (e : TExpr) : Option (List DataItem) :=
  match e.ty.ty with
  | .int k =>
    match evalIntE? tags e with
    | some v => some [.bytes (intToBytes k.size v)]
    | none => none
  | .enum tag =>
    match tags[tag]? >>= (·.enumUnderlying) with
    | some k =>
      match evalIntE? tags e with
      | some v => some [.bytes (intToBytes k.size v)]
      | none => none
    | none => none
  | .float fk => floatStatic? tags e
  | .complex fk =>
    -- A complex constant is a compound literal of two stored float parts (§6.2.5p11,
    -- `mkComplexP`); each part folds like a float static initializer. A missing part in a
    -- zero-filled literal is +0.0. An lvalue / identity conversion may wrap the literal.
    let e := match e.kind with
      | .cast .lvalueToRvalue x => x
      | .cast .noop x => x
      | _ => e
    let partE (off : Nat) : Option TExpr :=
      match e.kind with
      | .compoundLit _ (TInit.mk zf items) =>
        match items.filterMap (fun it =>
          match it with
          | .store o pe none =>
            let pe := match pe.kind with | .cast .lvalueToRvalue x => x | _ => pe
            if o == off then some pe else none
          | _ => none) with
        | [pe] => some pe
        | _ => none
      | _ => none
    let part (off : Nat) : Option (List DataItem) :=
      match partE off with
      | some pe => floatStatic? tags pe
      | none => none
    match part 0, part fk.size with
    | some [DataItem.bytes b0], some [DataItem.bytes b1] =>
      some [DataItem.bytes (b0 ++ b1)]
    | _, _ => none
  | _ => evalStatic? tags e

/-- Little-endian value of the `n` bytes of `buf` at `off`. -/
private def bytesVal (buf : Array UInt8) (off : Nat) (n : Nat) : Int :=
  Int.ofNat ((buf.extract off (off + n)).foldl (fun acc b => acc * 256 + b.toNat) 0)

/-- Write the little-endian `n`-byte value `v` into `buf` at `off`. -/
private def writeBytes (buf : Array UInt8) (off : Nat) (n : Nat) (v : Int) : Array UInt8 :=
  buf.extract 0 off ++ intToBytes n v ++ buf.extract (off + n) buf.size

/-- Build the zero-initialised byte buffer and the address relocations of a static object
    from its initializer items. -/
private def staticBytes (tags : TagTable) (size : Nat) (its : List InitItem) :
    SemaM (Array UInt8 × List (Nat × String × Int)) := do
  let mut buf : Array UInt8 := (List.replicate size 0).toArray
  let mut relocs : List (Nat × String × Int) := []
  for it in its do
    match it with
    | .store off e none =>
      -- an lvalue conversion may wrap the compound literal (§6.3.2.1)
      let e := match e.kind with | .cast .lvalueToRvalue x => x | _ => e
      match e.kind with
      | .compoundLit (.global name) _ =>
        -- C23 6.5.2.5p5: a file-scope compound literal is a static object with a
        -- constant value; as a static initializer its data is copied in place.
        match ((← get).globals.find? (fun g => g.name == name)) >>= (·.init) with
        | some items =>
          let mut off := off
          for d in items do
            match d with
            | .bytes b =>
              for i in [0:b.size] do
                buf := buf.set! (off + i) b[i]!
            | .zero _ => pure ()          -- the buffer is already zero-filled
            | .addr sym addend _ => relocs := relocs ++ [(off, sym, addend)]
            off := off + d.size
        | none => semaFail e.loc "initializer element is not a compile-time constant"
      | _ =>
        match evalStaticE? tags e with
        | some [.bytes b] =>
          for i in [0:b.size] do
            buf := buf.set! (off + i) b[i]!
        | some [.addr sym addend _] => relocs := relocs ++ [(off, sym, addend)]
        | some _ => pure ()                        -- a null pointer: the bytes stay zero
        | none => semaFail e.loc "initializer element is not a compile-time constant"
    | .store off e (some bf) =>
      match evalIntE? tags e with
      | some v =>
        -- read-modify-write the storage unit of the bit-field
        let usz := match e.ty.ty with | .int k => k.size | _ => 8
        let unit : BitVec 64 := BitVec.ofInt 64 (bytesVal buf off usz)
        let mask : BitVec 64 := (BitVec.ofInt 64 1 <<< bf.width - 1) <<< bf.bitOffset
        let fld : BitVec 64 := BitVec.ofInt 64 v <<< bf.bitOffset
        let u' := (unit &&& ~~~mask) ||| (fld &&& mask)
        buf := writeBytes buf off usz (Int.ofNat u'.toNat)
      | none => semaFail e.loc "initializer element is not a compile-time constant"
    | .string off units usz cnt =>
      for i in [0:cnt] do
        let v := if i < units.size then (units[i]! : Int) else 0
        buf := writeBytes buf (off + i * usz) usz v
  return (buf, relocs)

/-- Insert a relocation by increasing offset. -/
private def insertReloc (r : Nat × String × Int) :
    List (Nat × String × Int) → List (Nat × String × Int)
  | [] => [r]
  | r1 :: rs => if r.1 ≤ r1.1 then r :: r1 :: rs else r1 :: insertReloc r rs

/-- Sort relocations by increasing offset. -/
private def sortRelocs : List (Nat × String × Int) → List (Nat × String × Int)
  | [] => []
  | r :: rs => insertReloc r (sortRelocs rs)

/-- Recursive step of `emitData`. -/
private partial def emitGo (buf : Array UInt8) (size : Nat) (i : Nat)
    (rs : List (Nat × String × Int)) (acc : List DataItem) : List DataItem :=
  if i ≥ size then acc.reverse
  else
    match rs with
    | (o, sym, addend) :: rest =>
      if o ≤ i then
        -- the relocation at (or before — duplicate) the current offset
        emitGo buf size (i + 8) rest (DataItem.addr sym addend 8 :: acc)
      else
        let j := min o size
        let chunk := buf.extract i j
        let item := if chunk.all (· == 0) then DataItem.zero (j - i) else DataItem.bytes chunk
        emitGo buf size j rs (item :: acc)
    | [] =>
      let chunk := buf.extract i size
      let item := if chunk.all (· == 0) then DataItem.zero (size - i) else DataItem.bytes chunk
      (item :: acc).reverse

/-- Emit the exact data of a static object from its byte buffer and relocations:
    byte runs, zero runs and 8-byte address relocations covering exactly `size` bytes. -/
private def emitData (buf : Array UInt8) (relocs : List (Nat × String × Int)) (size : Nat) :
    List DataItem :=
  emitGo buf size 0 relocs []

/-! ### Constant objects (`constexpr`, §6.7.2) -/

/-- The constant source of a converted initializer: the innermost constant before the
    (value-preserving) conversion casts. -/
private partial def constSrc? (e : TExpr) : TExpr :=
  match e.kind with
  | .cast .intToInt x | .cast .floatToInt x | .cast .intToFloat x
  | .cast .floatToFloat x | .cast .toBool x | .cast .noop x => constSrc? x
  | _ => e

/-- True when `e` contains no floating-point node.  In an integer constant expression a
    floating constant may only appear as the direct operand of a cast, and an explicit
    cast of a floating constant is folded to an integer constant when the expression is
    checked — so any floating node left in the tree is a violation. -/
private partial def isIntConstTree (e : TExpr) : Bool :=
  if e.ty.ty.isFloating then false
  else
    match e.kind with
    | .unary _ x => isIntConstTree x
    | .binary _ a b => isIntConstTree a && isIntConstTree b
    | .cmp _ a b => isIntConstTree a && isIntConstTree b
    | .intConst _ | .floatConst _ | .strLit _ | .var _ => true
    | .logAnd a b | .logOr a b => isIntConstTree a && isIntConstTree b
    | .cond c t e => isIntConstTree c && isIntConstTree t && isIntConstTree e
    | .comma a b => isIntConstTree a && isIntConstTree b
    | .cast _ x | .addrOf x | .deref x | .incDec _ _ x _ => isIntConstTree x
    | .member base _ _ => isIntConstTree base
    | .call f args => isIntConstTree f && args.all isIntConstTree
    | .builtin _ args => args.all isIntConstTree
    | .ptrAdd p i _ _ _ => isIntConstTree p && isIntConstTree i
    | .ptrDiff a b _ _ => isIntConstTree a && isIntConstTree b
    | .compoundAssign _ x y _ _ => isIntConstTree x && isIntConstTree y
    | .assign x y => isIntConstTree x && isIntConstTree y
    | .vlaSizeof x | .vaArg x => isIntConstTree x
    | _ => true

/-- Check that the converted scalar initializer `e` is a constant exactly representable in
    its own (already converted) type (§6.7.2p5, gcc 13: "'constexpr' initializer not
    representable in type of object"). -/
private def checkConstexprScalar (name : String) (e : TExpr) (loc : SrcLoc) : SemaM Unit := do
  let tags := (← get).tags
  let rep : SemaM Unit :=
    semaFail loc s!"'constexpr' initializer not representable in type of object '{name}'"
  let nonConst : SemaM Unit :=
    semaFail loc s!"initializer of '{name}' is not a constant expression"
  match tintKindE? tags e.ty.ty with
  | some k0 =>
    -- §6.7.1: the initializer of an integer-typed `constexpr` object (or sub-object) must
    -- be an integer constant expression (gcc 13: "'constexpr' integer initializer is not
    -- an integer constant expression")
    unless isIntConstTree e do
      semaFail loc "'constexpr' integer initializer is not an integer constant expression"
    -- the source value must round-trip through the target type
    let src := constSrc? e
    if src.ty.ty.isFloating then
      match foldFloat? tags src with
      | none => nonConst
      | some (n, d) =>
        if d == 1 || n.natAbs % d == 0 then
          let v := n / Int.ofNat d
          unless k0.inRange v do rep
        else rep
    else
      match evalIntE? tags src with
      | none => nonConst
      | some v =>
        let k1 := (tintKindE? tags src.ty.ty).getD .int
        unless k1.wrap (k0.wrap v) == v do rep
  | none =>
    match e.ty.ty with
    | .float fk =>
      let src := constSrc? e
      let rs : Option (Int × Nat) :=
        if src.ty.ty.isFloating then foldFloat? tags src
        else (evalIntE? tags src).map (fun v => (v, 1))
      match rs with
      | none => nonConst
      | some (n, d) =>
        let (p, emin, emax) := fkFmt fk
        match roundRat p emin emax n.natAbs d with
        | none => rep
        -- compare as values: both sides are unreduced fractions (den > 0)
        | some (q, ex) =>
          let (m, dd) := ratOf (n < 0) q ex
          unless m * Int.ofNat d == n * (dd : Int) do rep
    | _ =>
      -- pointer / nullptr_t: the initializer must be a null pointer constant (§6.7.2p5)
      unless isNullPtr? e do
        semaFail loc "'constexpr' pointer initializer is not null"

/-- Check that the initializer leaf `e` is a constant exactly representable in its type
    (§6.7.2p5): an aggregate (or `_Complex`) value must be a compound literal whose leaves
    are checked recursively; a scalar must be a constant. -/
private partial def checkConstexprLeaf (name : String) (e0 : TExpr) (loc : SrcLoc) :
    SemaM Unit := do
  let e := match e0.kind with
    | .cast .lvalueToRvalue x => x
    | .cast .noop x => x
    | _ => e0
  match e.kind with
  | .compoundLit _ (TInit.mk _ items) =>
    for it in items do
      match it with
      | .store _ e2 _ => checkConstexprLeaf name e2 loc
      | .string _ _ _ _ => pure ()   -- string literal code units are constant (§6.7.10)
  | _ =>
    if isArrayTy e.ty.ty || isRecTy e.ty.ty then
      semaFail loc s!"initializer of '{name}' is not a constant expression"
    else
      checkConstexprScalar name e loc

/-- The compile-time value of a `constexpr` object (§6.7.2): checks that the initializer is
    a constant expression exactly representable in the object's type and returns the
    const-qualified type and the value expression — the converted constant for scalars, an
    aggregate value tree (a compound literal referring to the object's own storage, so
    runtime uses read the real bytes) for aggregates. -/
def constexprObjValue (h : SemaHooks) (ty : QType) (name : String) (sym : String)
    (ini : AST.Initializer) : SemaM (QType × TExpr) := do
  let loc := initLoc ini
  let (ty1, tinit) ← h.localInit ty ini
  let (TInit.mk zf items) := tinit
  for it in items do
    match it with
    | .store _ e _ => checkConstexprLeaf name e loc
    | .string _ _ _ _ => pure ()
  let tyC := ty1.withQuals { ty1.quals with const := true }
  if isArrayTy tyC.ty || isRecTy tyC.ty then
    -- aggregate: the value is the object's own storage contents
    pure (tyC, TExpr.mk (.compoundLit (.global sym) tinit) tyC loc)
  else
    match items with
    | [InitItem.store _ e _] => pure (tyC, e)
    | _ => pure (tyC, zeroConstOf tyC loc)   -- `{}`: zero

/-! ### Entry points -/
/-- Initializer for an automatic object (§6.7.10): the (possibly completed) type and the
    flattened stores / string copies; `zeroFill` covers the bytes no item initializes. -/
def checkLocalInit (h : SemaHooks) (ty : QType) (ini : AST.Initializer) :
    SemaM (QType × TInit) := do
  let (its, _, ty1, full) ← initObj true h ty ini []
  return (ty1, TInit.mk (!full) its)

/-- Initializer for a static-storage object (§6.7.10): the (possibly completed) type and
    the exact data — byte runs, zero runs and address relocations. -/
def checkStaticInit (h : SemaHooks) (ty : QType) (ini : AST.Initializer) :
    SemaM (QType × List DataItem) := do
  let (its, _, ty1, _) ← initObj true h ty ini []
  let tags := (← get).tags
  match ty1.ty.sizeOf? tags with
  | none => semaFail (initLoc ini) "initializer for an object of incomplete type"
  | some size => do
    let (buf, relocs) ← staticBytes tags size its
    return (ty1, emitData buf (sortRelocs relocs) size)

end C23.Sema
