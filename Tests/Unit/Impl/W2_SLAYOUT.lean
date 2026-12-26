/-
  Tests.Unit.Impl.W2_SLAYOUT — implementer-owned unit tests of task W2-SLAYOUT (group "impl-w2-slayout").
  Add focused tests for your own code here (test-driven). Every case must pass.

  Covers the pure `layoutFields` core beyond the locked `semacore` vectors (empty records,
  straddling bit-field chains, zero-width bit-fields, mixed unions) and `layoutRecord`
  (offset/bitField filling, alignas, flexible array members, nested records, error cases).
-/
import C23
import C23.Test.Unit

namespace Tests.Unit.Impl.W2_SLAYOUT
open C23 C23.Test C23.Sema

/-! ## Helpers -/

private def fld (size align : Nat) : FieldSpec := { size := size, align := align }
private def bfld (size align w : Nat) : FieldSpec :=
  { size := size, align := align, bitWidth := some w }
private def zwld (size : Nat) : FieldSpec := { size := size, align := 1, bitWidth := some 0 }
private def fp (offset : Nat) (bitOffset : Nat := 0) : FieldPos :=
  { offset := offset, bitOffset := bitOffset }

private def lcase (name : String) (isUnion : Bool) (fs : List FieldSpec)
    (ps : List FieldPos) (size align : Nat) : Case :=
  eq name (fun _ => layoutFields isUnion fs)
    ({ fields := ps, size := size, align := align } : LayoutResult)

private def mem (n : String) (ty : CType) : Member := { name := some n, ty := ty.q }
private def bmem (n : String) (ty : CType) (w : Nat) : Member :=
  { name := some n, ty := ty.q, bitWidth := some w }
private def zmem (ty : CType) : Member := { name := none, ty := ty.q, bitWidth := some 0 }

private def tagS (name : String) (ms : List Member) : TagInfo :=
  { kind := .struct, name := some name, members := ms }
private def tagU (name : String) (ms : List Member) : TagInfo :=
  { kind := .union, name := some name, members := ms }

/-- Compare a `CResult TagInfo` against the expectation (no `BEq (Except ..)` in core). -/
private def eqTag (name : String) (actual expected : CResult TagInfo) : Case :=
  check name (fun _ =>
    match actual, expected with
    | .ok a, .ok b => a == b
    | .error e, .error f => e == f
    | _, _ => false) "layoutRecord result mismatch"

/-! ## Expected `layoutRecord` results -/

private def expCharIntDouble : TagInfo :=
  { kind := .struct, name := some "S", complete := true, size := 16, align := 8,
    members := [
      { name := some "c", ty := CType.charT.q, offset := 0 },
      { name := some "i", ty := CType.intT.q, offset := 4 },
      { name := some "d", ty := CType.doubleT.q, offset := 8 } ] }

private def expUnionCharDouble : TagInfo :=
  { kind := .union, name := some "U", complete := true, size := 8, align := 8,
    members := [
      { name := some "c", ty := CType.charT.q, offset := 0 },
      { name := some "d", ty := CType.doubleT.q, offset := 0 } ] }

private def expBitfields : TagInfo :=
  { kind := .struct, name := some "B", complete := true, size := 4, align := 4,
    members := [
      { name := some "a", ty := CType.intT.q, bitWidth := some 5, offset := 0,
        bitField := some { width := 5, storageOffset := 0, bitOffset := 0 } },
      { name := some "b", ty := CType.intT.q, bitWidth := some 5, offset := 0,
        bitField := some { width := 5, storageOffset := 0, bitOffset := 5 } },
      { name := some "c", ty := CType.charT.q, offset := 2 } ] }

private def expZeroWidth : TagInfo :=
  { kind := .struct, name := some "Z", complete := true, size := 8, align := 4,
    members := [
      { name := some "a", ty := CType.intT.q, bitWidth := some 5, offset := 0,
        bitField := some { width := 5, storageOffset := 0, bitOffset := 0 } },
      { name := none, ty := CType.intT.q, bitWidth := some 0, offset := 4,
        bitField := some { width := 0, storageOffset := 4, bitOffset := 0 } },
      { name := some "b", ty := CType.intT.q, bitWidth := some 5, offset := 4,
        bitField := some { width := 5, storageOffset := 4, bitOffset := 0 } } ] }

private def expAlignas : TagInfo :=
  { kind := .struct, name := some "A", complete := true, size := 16, align := 8,
    members := [
      { name := some "c", ty := CType.charT.q, offset := 0 },
      { name := some "i", ty := CType.intT.q, offset := 8 } ] }

private def expFlexLong : TagInfo :=
  { kind := .struct, name := some "F", complete := true, size := 8, align := 8,
    hasFlexArray := true,
    members := [
      { name := some "n", ty := CType.intT.q, offset := 0 },
      { name := some "a", ty := (CType.array (CType.int .long).q .unknown).q, offset := 8 } ] }

private def expFlexInt : TagInfo :=
  { kind := .struct, name := some "G", complete := true, size := 4, align := 4,
    hasFlexArray := true,
    members := [
      { name := some "c", ty := CType.charT.q, offset := 0 },
      { name := some "a", ty := (CType.array (CType.int .int).q .unknown).q, offset := 4 } ] }

private def inStructTag : TagInfo :=
  { kind := .struct, name := some "In", complete := true, size := 16, align := 8,
    members := [
      { name := some "a", ty := CType.charT.q, offset := 0 },
      { name := some "b", ty := CType.doubleT.q, offset := 8 } ] }

private def expNested : TagInfo :=
  { kind := .struct, name := some "Out", complete := true, size := 24, align := 8,
    members := [
      { name := some "c", ty := CType.charT.q, offset := 0 },
      { name := some "m", ty := (CType.struct 1).q, offset := 8 } ] }

private def enumTag : TagInfo :=
  { kind := .enum, name := some "E", enumUnderlying := some .int,
    enumerators := [("A", 0)] }

private def incStruct : TagInfo := tagS "I" [mem "x" (.struct 5)]

/-! ## Cases -/

def group : Group := { name := "impl-w2-slayout", cases := cases }
where
  cases : List Case := [
    -- empty records: size 0, alignment 1
    lcase "layout: impl empty struct" false [] [] 0 1,
    lcase "layout: impl empty union" true [] [] 0 1,
    -- plain members
    lcase "layout: impl struct double char double" false [fld 8 8, fld 1 1, fld 8 8]
      [fp 0, fp 8, fp 16] 24 8,
    -- bit-field chain straddling into successive tiles
    lcase "layout: impl struct int:3 int:30 int:30" false [bfld 4 4 3, bfld 4 4 30, bfld 4 4 30]
      [fp 0, fp 4, fp 8] 12 4,
    -- union of bit-fields and a wide member
    lcase "layout: impl union short:9 int:5 double" true [bfld 2 2 9, bfld 4 4 5, fld 8 8]
      [fp 0, fp 0, fp 0] 8 8,
    -- zero-width bit-fields
    lcase "layout: impl struct int:0 only" false [zwld 4] [fp 0] 4 1,
    lcase "layout: impl struct char long:0" false [fld 1 1, zwld 8] [fp 0, fp 8] 16 1,
    -- every ABI width in one record
    eq "layout: impl struct all widths" (fun _ =>
        layoutFields false [fld 1 1, fld 2 2, fld 4 4, fld 8 8, fld 16 16])
      ({ fields := [fp 0, fp 2, fp 4, fp 8, fp 16], size := 32, align := 16 } : LayoutResult),

    -- struct { char c; int i; double d; }: offsets 0/4/8, size 16, align 8
    eqTag "layout: record struct char int double"
      (layoutRecord TagTable.initial
        (tagS "S" [mem "c" .charT, mem "i" .intT, mem "d" .doubleT]) [])
      (.ok expCharIntDouble),
    -- union { char c; double d; }: both at 0, size 8, align 8
    eqTag "layout: record union char double"
      (layoutRecord TagTable.initial (tagU "U" [mem "c" .charT, mem "d" .doubleT]) [])
      (.ok expUnionCharDouble),
    -- struct { int a:5; int b:5; char c; }: shared storage unit, char at 2, size 4
    eqTag "layout: record struct bitfields"
      (layoutRecord TagTable.initial
        (tagS "B" [bmem "a" .intT 5, bmem "b" .intT 5, mem "c" .charT]) [])
      (.ok expBitfields),
    -- struct { int a:5; int :0; int b:5; }: zero-width forces the next unit
    eqTag "layout: record struct zero-width"
      (layoutRecord TagTable.initial
        (tagS "Z" [bmem "a" .intT 5, zmem .intT, bmem "b" .intT 5]) [])
      (.ok expZeroWidth),
    -- alignas: struct { char c; int i; } with _Alignas(8) on i
    eqTag "layout: record alignas int 8"
      (layoutRecord TagTable.initial (tagS "A" [mem "c" .charT, mem "i" .intT]) [0, 8])
      (.ok expAlignas),
    -- flexible array member: struct { int n; long a[]; } → size 8, align 8, FAM at 8
    eqTag "layout: record flex array long"
      (layoutRecord TagTable.initial
        (tagS "F" [mem "n" .intT, mem "a" (CType.array (CType.int .long).q .unknown)]) [])
      (.ok expFlexLong),
    -- FAM with narrower element: struct { char c; int a[]; } → size 4, align 4, FAM at 4
    eqTag "layout: record flex array int"
      (layoutRecord TagTable.initial
        (tagS "G" [mem "c" .charT, mem "a" (CType.array (CType.int .int).q .unknown)]) [])
      (.ok expFlexInt),
    -- incomplete member type is an error
    eqTag "layout: record incomplete member"
      (layoutRecord TagTable.initial incStruct [])
      (.error { loc := incStruct.loc, msg := "member has incomplete type" }),
    -- enums are not records
    eqTag "layout: record enum rejected"
      (layoutRecord TagTable.initial enumTag [])
      (.error { loc := enumTag.loc, msg := "cannot lay out an enum with struct/union layout" }),
    -- nested record member: inner struct must already be laid out in the tag table
    eqTag "layout: record nested struct"
      (layoutRecord (TagTable.initial.push inStructTag)
        (tagS "Out" [mem "c" .charT, mem "m" (.struct 1)]) [])
      (.ok expNested)
  ]

end Tests.Unit.Impl.W2_SLAYOUT
