/-
  C23.Sema.Layout — System V AMD64 layout of structs and unions (§6.7.3.2, psABI §3.1.2):
  member offsets, alignment (incl. `alignas`), bit-field allocation (storage units of the declared
  type, no straddling of a unit boundary, zero-width bit-fields), flexible array members, anonymous
  members, total size rounded to alignment.

  OWNER: task W2-SLAYOUT. SEED STATUS: implemented.
  Proof obligations: `Obl.layout_*` (alignment, non-overlap, size bounds), proved in
  `C23/Proofs/SLayout.lean` against the pure core below.

  Model (matches the locked `semacore` vectors in Tests/Unit/SemaCore.lean bit for bit):
  * struct: members are placed in order. A non-bit-field member of size S / align A goes to
    the next A-aligned byte offset ≥ the current bit cursor (cursor rounded up to a byte).
  * A bit-field of declared type size S lives in a storage unit ("tile") of S bytes anchored
    at a multiple of S. It is placed at the current bit position when it fits in the tile
    containing that position without straddling the tile end, otherwise at the start of the
    next tile; `FieldPos.offset` is the tile start, `FieldPos.bitOffset` the bit position
    within the tile.
  * A zero-width bit-field (`bitWidth = some 0`) advances the cursor to the next tile boundary
    and takes `FieldPos (boundary, 0)`; it contributes no alignment.
  * The struct size is the maximum member extent (non-bit-field: offset + S; bit-field: end of
    its tile) rounded up to the alignment.
  * The alignment is the least common multiple of all member alignments (for the power-of-two
    alignments of the x86-64 ABI this is the maximum member alignment), ≥ 1.
  * union: every member is at offset 0 (bit-fields at bit 0); size = max member size
    rounded up to the alignment.
-/
import C23.Core.Types

namespace C23.Sema

/-! ## Pure layout core -/

/-- Input description of one member for the pure layout core. -/
structure FieldSpec where
  size : Nat
  align : Nat           -- ≥ 1 (includes any alignas requirement)
  /-- `some w` for a bit-field of width `w` (declared type has `size`/`align`). -/
  bitWidth : Option Nat := none
  deriving Repr, BEq, Inhabited, DecidableEq

structure FieldPos where
  offset : Nat
  /-- For bit-fields: bit offset within the storage unit starting at `offset`. -/
  bitOffset : Nat := 0
  deriving Repr, BEq, Inhabited, DecidableEq

structure LayoutResult where
  fields : List FieldPos
  size : Nat
  align : Nat
  deriving Repr, BEq, Inhabited, DecidableEq

/-- Round `x` up to a multiple of `m` (for `m = 0` the result is `0`). -/
def layoutAlignUp (x m : Nat) : Nat := (x + m - 1) / m * m

/-- The record alignment: the least common multiple of all member alignments (for the
    power-of-two alignments of the x86-64 ABI this equals the maximum member alignment). -/
def layoutAlign : List FieldSpec → Nat
  | [] => 1
  | f :: fs => Nat.lcm f.align (layoutAlign fs)

/-- Layout state of the struct fold: the bit cursor, the byte extent of the object so far,
    and the maximum of `(offset + size) * 8` over the already placed non-bit-field members
    (carried for the disjointness proof). -/
structure LayoutState where
  cursor : Nat
  extent : Nat
  maxNF : Nat
  deriving Repr, Inhabited

/-- One struct-layout step: the updated state and the position of member `f`. -/
def layoutStep (st : LayoutState) (f : FieldSpec) : LayoutState × FieldPos :=
  match f.bitWidth with
  | none =>
    let off := layoutAlignUp ((st.cursor + 7) / 8) f.align
    ({ cursor := (off + f.size) * 8, extent := max st.extent (off + f.size),
        maxNF := max st.maxNF ((off + f.size) * 8) },
      { offset := off, bitOffset := 0 })
  | some w =>
    if w = 0 then
      let b := layoutAlignUp st.cursor (f.size * 8)
      ({ cursor := max st.cursor b, extent := max st.extent (b / 8 + f.size),
          maxNF := st.maxNF },
        { offset := b / 8, bitOffset := 0 })
    else
      let tile := f.size * 8
      let t := st.cursor / tile * tile
      if st.cursor + w ≤ t + tile then
        ({ cursor := st.cursor + w, extent := max st.extent (t / 8 + f.size),
            maxNF := st.maxNF },
          { offset := t / 8, bitOffset := st.cursor - t })
      else
        ({ cursor := max st.cursor (t + tile + w),
            extent := max st.extent ((t + tile) / 8 + f.size),
            maxNF := st.maxNF },
          { offset := (t + tile) / 8, bitOffset := 0 })

/-- Struct layout: fold `layoutStep` over the members, left to right. -/
def layoutStruct (st : LayoutState) : List FieldSpec → LayoutState × List FieldPos
  | [] => (st, [])
  | f :: fs =>
    ((layoutStruct (layoutStep st f).1 fs).1,
      (layoutStep st f).2 :: (layoutStruct (layoutStep st f).1 fs).2)

/-- Union layout: the extent of the object is the maximum member size. -/
def layoutUnionExtent : List FieldSpec → Nat
  | [] => 0
  | f :: fs => max f.size (layoutUnionExtent fs)

/-- Pure System V layout core used by `layoutRecord` (and by the proof obligations
    `Obl.layout_*`). For a struct, members are placed in order at the next suitably aligned offset;
    for a union all offsets are 0. `size` is rounded up to `align`, the least common multiple of
    the member alignments (the maximum member alignment for the ABI's power-of-two alignments). -/
def layoutFields (isUnion : Bool) (fs : List FieldSpec) : LayoutResult :=
  match isUnion with
  | true =>
    { fields := fs.map (fun _ => { offset := 0, bitOffset := 0 }),
      size := layoutAlignUp (layoutUnionExtent fs) (layoutAlign fs),
      align := layoutAlign fs }
  | false =>
    let r := layoutStruct ⟨0, 0, 0⟩ fs
    { fields := r.2, size := layoutAlignUp r.1.extent (layoutAlign fs), align := layoutAlign fs }

/-! ## Record layout -/

/-- Is `ty` a flexible array member type `T[]`? -/
private def isFlexArrayType (ty : CType) : Bool :=
  match ty with
  | .array _ .unknown => true
  | _ => false

/-- Effective alignment of one member: `packed` (record-level, or on the member itself) lowers
    the natural alignment to 1; an explicit requirement (`alignas` / member `aligned(N)`,
    0 = none) can only raise it. -/
private def memberAlignEff (natural alignReq : Nat) (mPacked packed : Bool) : Nat :=
  let base := if packed || mPacked then 1 else natural
  if alignReq > 0 then max alignReq base else base

/-- Size/alignment contribution of one member. A flexible array member (`T[]`, legal only as the
    last member) contributes size 0 but the alignment of its element type. `alignReq` (0 = none)
    is the explicit `alignas`/`aligned(N)` requirement; `packed` lowers the natural alignment
    to 1 unless the requirement raises it again. -/
private def memberAlignOf (loc : SrcLoc) (tags : TagTable) (m : Member) (alignReq : Nat)
    (mPacked packed : Bool) : CResult FieldSpec :=
  match m.ty.ty with
  | .array e .unknown =>
    match e.ty.alignOf? tags with
    | some a => .ok { size := 0, align := memberAlignEff a alignReq mPacked packed, bitWidth := m.bitWidth }
    | none => failAt loc "flexible array member has incomplete element type"
  | t =>
    match t.sizeOf? tags, t.alignOf? tags with
    | some s, some a => .ok { size := s, align := memberAlignEff a alignReq mPacked packed, bitWidth := m.bitWidth }
    | _, _ => failAt loc "member has incomplete type"

/-- `FieldSpec` list of all members; `memberAligns` supplies the explicit alignment requirement
    per member (0 = none) and `memberPacked` says which members carry `packed`, both aligned
    with `members` by position (shorter lists default to 0/`false`). -/
private def memberSpecs (loc : SrcLoc) (tags : TagTable) :
    List Member → List Nat → List Bool → Bool → CResult (List FieldSpec)
  | [], _, _, _ => .ok []
  | m :: ms, as, ps, packed =>
    match memberAlignOf loc tags m (as.getD 0 0) (ps.getD 0 false) packed with
    | .error e => .error e
    | .ok spec =>
      match memberSpecs loc tags ms as.tail ps.tail packed with
      | .error e => .error e
      | .ok specs => .ok (spec :: specs)

/-- Fill in `offset`/`bitField` of each member from its computed position. -/
private def fillMembers : List Member → List FieldPos → List Member
  | [], _ => []
  | m :: ms, p :: ps =>
    let bf := m.bitWidth.map
      (fun w => { width := w, storageOffset := p.offset, bitOffset := p.bitOffset })
    { m with offset := p.offset, bitField := bf } :: fillMembers ms ps
  | _ :: _, [] => []

/-- Is the last member a flexible array `T[]`? -/
private def lastIsFlex : List Member → Bool
  | [] => false
  | [m] => isFlexArrayType m.ty.ty
  | _ :: ms => lastIsFlex ms

/-- Lay out a complete struct/union. Input `ti.members` have names/types/bitWidth; output has
    `offset`, `bitField`, `size`, `align`, `hasFlexArray`, `complete := true`.
    `memberAligns` gives an explicit `alignas` requirement per member (0 = none);
    `packed` is the record-level `__attribute__((packed))` (member alignments drop to 1, the
    record alignment to 1, no tail padding); `alignOverride` is a record-level
    `__attribute__((aligned(N)))` (0 = none; bare `aligned` arrives as 16). -/
def layoutRecord (tags : TagTable) (ti : TagInfo) (memberAligns : List Nat)
    (packed : Bool := false) (memberPacked : List Bool := []) (alignOverride : Nat := 0) :
    CResult TagInfo :=
  if ti.kind == .enum then
    failAt ti.loc "cannot lay out an enum with struct/union layout"
  else
    match memberSpecs ti.loc tags ti.members memberAligns memberPacked packed with
    | .error e => .error e
    | .ok specs =>
      let r := layoutFields (ti.kind == .union) specs
      let align := max r.align alignOverride
      .ok { ti with
        members := fillMembers ti.members r.fields
        complete := true
        size := layoutAlignUp r.size align
        align := align
        hasFlexArray := lastIsFlex ti.members }

end C23.Sema
