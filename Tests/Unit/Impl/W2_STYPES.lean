/-
  Tests.Unit.Impl.W2_STYPES — implementer-owned unit tests of task W2-STYPES (group "impl-w2-stypes").
  Focused tests for the type-relation layer: integer promotions (§6.3.1.1), usual arithmetic
  conversions (§6.3.1.8), default argument promotions (§6.5.3.3), compatible and composite
  types (§6.2.7).
-/
import C23
import C23.Test.Unit

namespace Tests.Unit.Impl.W2_STYPES
open C23 C23.Test

def group : Group := { name := "impl-w2-stypes", cases := cases }
where
  cases : List Case :=
  [
    -- §6.3.1.1p2: standard types of rank below `int` promote to `int`
    eq "promote-bool" (fun _ => Sema.integerPromote .bool) .int,
    eq "promote-char" (fun _ => Sema.integerPromote .char) .int,
    eq "promote-schar" (fun _ => Sema.integerPromote .schar) .int,
    eq "promote-uchar" (fun _ => Sema.integerPromote .uchar) .int,
    eq "promote-short" (fun _ => Sema.integerPromote .short) .int,
    eq "promote-ushort" (fun _ => Sema.integerPromote .ushort) .int,
    -- §6.3.1.1p2: `int` and higher ranks, and `_BitInt`, are unchanged
    eq "promote-int-id" (fun _ => Sema.integerPromote .int) .int,
    eq "promote-long-id" (fun _ => Sema.integerPromote .long) .long,
    eq "promote-ullong-id" (fun _ => Sema.integerPromote .ullong) .ullong,
    eq "promote-bitint-id" (fun _ => Sema.integerPromote (.bitInt true 24)) (.bitInt true 24),
    eq "promote-idem" (fun _ => Sema.integerPromote (Sema.integerPromote .ushort)) (Sema.integerPromote .ushort),

    -- §6.3.1.8: usual arithmetic conversions between integer kinds
    eq "uac-int-uint" (fun _ => Sema.uacInt .int .uint) .uint,
    eq "uac-uint-int" (fun _ => Sema.uacInt .uint .int) .uint,
    eq "uac-int-long" (fun _ => Sema.uacInt .int .long) .long,
    eq "uac-long-uint" (fun _ => Sema.uacInt .long .uint) .long,
    eq "uac-uint-llong" (fun _ => Sema.uacInt .uint .llong) .llong,
    eq "uac-llong-ulong" (fun _ => Sema.uacInt .llong .ulong) .ullong,
    -- sub-int operands promote first (§6.3.1.1p2 before §6.3.1.8)
    eq "uac-schar-uchar" (fun _ => Sema.usualArith (.int .schar) (.int .uchar)) (.int .int),
    -- rank of `_BitInt(32)` is 10*32-1 = 319 < 320 = rank of `int`
    eq "uac-bitint32s-int" (fun _ => Sema.uacInt (.bitInt true 32) .int) .int,
    eq "uac-bitint32u-int" (fun _ => Sema.uacInt (.bitInt false 32) .int) .uint,
    eq "uac-same-kind" (fun _ => Sema.uacInt .short .short) .short,

    -- §6.2.7: compatible types
    eq "compat-same" (fun _ => Sema.compatible TagTable.initial CType.intT.q CType.intT.q) true,
    eq "compat-quals-eq" (fun _ => Sema.compatible TagTable.initial
      (QType.mk .intT { const := true }) (QType.mk .intT { const := true })) true,
    eq "compat-quals-differ" (fun _ => Sema.compatible TagTable.initial
      (QType.mk .intT { const := true }) CType.intT.q) false,
    eq "compat-int-uint" (fun _ => Sema.compatible TagTable.initial CType.intT.q CType.uintT.q) false,
    eq "compat-array-known" (fun _ => Sema.compatible TagTable.initial
      (QType.mk (.array CType.intT.q (.known 5)) {}) (QType.mk (.array CType.intT.q (.known 5)) {})) true,
    eq "compat-array-unknown" (fun _ => Sema.compatible TagTable.initial
      (QType.mk (.array CType.intT.q .unknown) {}) (QType.mk (.array CType.intT.q (.known 5)) {})) true,
    eq "compat-array-size-differ" (fun _ => Sema.compatible TagTable.initial
      (QType.mk (.array CType.intT.q (.known 5)) {}) (QType.mk (.array CType.intT.q (.known 6)) {})) false,
    eq "compat-pointer" (fun _ => Sema.compatible TagTable.initial
      (QType.mk (.pointer CType.intT.q) {}) (QType.mk (.pointer CType.intT.q) {})) true,
    eq "compat-pointer-pointee-differ" (fun _ => Sema.compatible TagTable.initial
      (QType.mk (.pointer CType.intT.q) {}) (QType.mk (.pointer CType.longT.q) {})) false,
    eq "compat-struct-same-tag" (fun _ => Sema.compatible TagTable.initial
      (QType.mk (.struct 1) {}) (QType.mk (.struct 1) {})) true,
    eq "compat-struct-differ-tag" (fun _ => Sema.compatible TagTable.initial
      (QType.mk (.struct 1) {}) (QType.mk (.struct 2) {})) false,

    -- §6.2.7p3: composite types
    eq "composite-array-known-wins" (fun _ => Sema.lensComposite .unknown (.known 5)) (.known 5),
    eq "composite-array-known-first" (fun _ => Sema.lensComposite (.known 5) .unknown) (.known 5),
    -- the known (constant) size wins over a VLA size (§6.2.7p3)
    eq "composite-array-known-over-vla" (fun _ => Sema.lensComposite (.known 5) (.vla 3)) (.known 5),
    eq "composite-array-unknown" (fun _ => Sema.lensComposite .unknown .unknown) .unknown,
    eq "composite-array-type" (fun _ => Sema.composite TagTable.initial
      (QType.mk (.array CType.intT.q .unknown) {})
      (QType.mk (.array CType.intT.q (.known 5)) {}))
      (QType.mk (.array CType.intT.q (.known 5)) {}),
    eq "composite-pointer-quals" (fun _ => Sema.composite TagTable.initial
      (QType.mk (.pointer CType.intT.q) { const := true })
      (QType.mk (.pointer CType.intT.q) {}))
      (QType.mk (.pointer CType.intT.q) { const := true }),
    eq "composite-identical" (fun _ => Sema.composite TagTable.initial CType.doubleT.q CType.doubleT.q) CType.doubleT.q,

    -- default argument promotions (§6.5.3.3p7)
    eq "dap-char" (fun _ => Sema.defaultArgPromote (.int .char)) (.int .int),
    eq "dap-float" (fun _ => Sema.defaultArgPromote (.float .float)) (.float .double),
    eq "dap-double-id" (fun _ => Sema.defaultArgPromote (.float .double)) (.float .double),
    eq "dap-long-id" (fun _ => Sema.defaultArgPromote (.int .long)) (.int .long)
  ]

end Tests.Unit.Impl.W2_STYPES
