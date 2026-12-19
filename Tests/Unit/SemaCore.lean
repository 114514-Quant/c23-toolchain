/-
  Tests.Unit.SemaCore — unit test group "semacore". pure Sema vectors: promotions, usual arithmetic conversions, layoutFields.
  OWNER: see tasks_manifest.json (Wave 1 writes the vectors; Wave 2 implementations must pass them).

  These expected values are normative for the Wave-2 tasks W2-STYPES / W2-SLAYOUT / W2-SCONST.
  They follow C23 (ISO/IEC 9899:2024) under the target decisions of docs/DESIGN.md §2 (LP64,
  `char` signed, `long double` = x87 80-bit) and were cross-checked case by case against the
  System V AMD64 psABI as implemented by the host C compiler for x86_64.

  `types:` — integer promotions (§6.3.1.1p2), usual arithmetic conversions (§6.3.1.8) and
  default argument promotions, as full tables over `IntKind`/`ArithType`, including `_BitInt`
  (never promoted; rank 10*N-1 per C23.Core.Types) and the standard signed/unsigned family.
  Note the §6.3.1.8 rule: equal ranks with mixed signedness → the UNSIGNED type wins
  (`long` + `unsigned long` → `unsigned long`); a higher-ranked signed type wins only when it
  can represent every value of the unsigned type, else the unsigned type is used
  (`long long` + `unsigned long` → `unsigned long long`).

  `layout` — `Sema.layoutFields`, the pure System V AMD64 layout core. Model (matches the
  host compiler bit-for-bit on every case below):
    * struct: members are placed in order. A non-bit-field member of size S / align A goes to
      the next A-aligned byte offset ≥ the current bit cursor (cursor rounded up to a byte).
    * A bit-field of declared type size S lives in a storage unit ("tile") of S bytes anchored
      at a multiple of S. It is placed at the current bit position when it fits in the tile
      containing that position without straddling the tile end, otherwise at the start of the
      next tile; `FieldPos.offset` is the tile start, `FieldPos.bitOffset` the bit position
      within the tile.
    * A zero-width bit-field (`bitWidth = some 0`) advances the cursor to the next tile
      boundary and takes `FieldPos (boundary, 0)`; it contributes no alignment (pass align 1).
    * The struct size is the maximum member extent (non-bit-field: offset + S; bit-field: end
      of its tile; zero-width: the forced boundary) rounded up to the alignment.
    * The alignment is the maximum member alignment (≥ 1).
    * union: every member is at offset 0 (bit-fields at bit 0); size = max member size
      rounded up to the alignment.

  `const:` — `IntKind.wrap` (two's-complement conversion, §6.3.1.3) and `IntKind.wrap` via
  `Sema.evalInt?` on the typed AST: integer constants, integer casts (wrap), + - * / %,
  shifts, bit ops, comparisons, logical operators and the conditional expression. Undefined
  cases (division by zero, INT_MIN / -1, shift count ≥ width, negative shift count) evaluate
  to `none`, matching the LOCKED reference semantics `C23.Spec.IRSem.evalIntBin`; division
  and remainder truncate toward zero; `>>` of a negative value is an arithmetic shift.
-/
import C23.Test.Unit
import C23.Sema.Types
import C23.Sema.Layout
import C23.Sema.ConstEval

namespace Tests.Unit.SemaCore
open C23 C23.Test C23.TAST

/-! ## Helpers -/

private def ai (k : IntKind) : ArithType := .int k
private def af (k : FloatKind) : ArithType := .float k

private def fld (size align : Nat) : Sema.FieldSpec := { size := size, align := align }
private def bfld (size align w : Nat) : Sema.FieldSpec := { size := size, align := align, bitWidth := some w }
private def zwld (size : Nat) : Sema.FieldSpec := { size := size, align := 1, bitWidth := some 0 }
private def fp (offset : Nat) (bitOffset : Nat := 0) : Sema.FieldPos := { offset := offset, bitOffset := bitOffset }

private def layoutCase (name : String) (isUnion : Bool) (fs : List Sema.FieldSpec)
    (ps : List Sema.FieldPos) (size align : Nat) : Case :=
  eq name (fun _ => Sema.layoutFields isUnion fs)
    ({ fields := ps, size := size, align := align } : Sema.LayoutResult)

private def qInt (k : IntKind) : QType := QType.mk (.int k) {}
private def qFloat (k : FloatKind) : QType := QType.mk (.float k) {}
private def ic (v : Int) (k : IntKind) : TExpr := TExpr.mk (.intConst v) (qInt k) {}
private def cst (k : CastKind) (e : TExpr) (ty : QType) : TExpr := TExpr.mk (.cast k e) ty {}
private def bop (op : BinOp) (a b : TExpr) (k : IntKind) : TExpr := TExpr.mk (.binary op a b) (qInt k) {}
private def uop (op : UnOp) (e : TExpr) (k : IntKind) : TExpr := TExpr.mk (.unary op e) (qInt k) {}
private def cop (op : CmpOp) (a b : TExpr) : TExpr := TExpr.mk (.cmp op a b) (qInt .int) {}
private def land (a b : TExpr) : TExpr := TExpr.mk (.logAnd a b) (qInt .int) {}
private def lor (a b : TExpr) : TExpr := TExpr.mk (.logOr a b) (qInt .int) {}
private def condE (c t e : TExpr) : TExpr := TExpr.mk (.cond c t e) (qInt .int) {}

def ev (name : String) (e : TExpr) (expected : Option Int) : Case :=
  eq name (fun _ => Sema.evalInt? e) expected
def wr (name : String) (k : IntKind) (v expected : Int) : Case :=
  eq name (fun _ => k.wrap v) expected
def prm (name : String) (k expected : IntKind) : Case :=
  eq name (fun _ => Sema.integerPromote k) expected
def ua (name : String) (a b expected : ArithType) : Case :=
  eq name (fun _ => Sema.usualArith a b) expected
def dap (name : String) (a expected : ArithType) : Case :=
  eq name (fun _ => Sema.defaultArgPromote a) expected

def group : Group := { name := "semacore", cases := cases }
where
  cases : List Case := [
    -- ### integer promotions (§6.3.1.1p2): sub-`int` standard types promote to `int`
    prm "types: promote bool" .bool .int,
    prm "types: promote char" .char .int,
    prm "types: promote schar" .schar .int,
    prm "types: promote uchar" .uchar .int,
    prm "types: promote short" .short .int,
    prm "types: promote ushort" .ushort .int,
    -- types of rank ≥ int are unchanged
    prm "types: promote int" .int .int,
    prm "types: promote uint" .uint .uint,
    prm "types: promote long" .long .long,
    prm "types: promote ulong" .ulong .ulong,
    prm "types: promote llong" .llong .llong,
    prm "types: promote ullong" .ullong .ullong,
    -- `_BitInt` is never promoted (C23 §6.3.1.1p2)
    prm "types: promote bitInt signed 5" (.bitInt true 5) (.bitInt true 5),
    prm "types: promote bitInt unsigned 5" (.bitInt false 5) (.bitInt false 5),
    prm "types: promote bitInt signed 8" (.bitInt true 8) (.bitInt true 8),
    prm "types: promote bitInt unsigned 16" (.bitInt false 16) (.bitInt false 16),
    prm "types: promote bitInt signed 32" (.bitInt true 32) (.bitInt true 32),
    prm "types: promote bitInt unsigned 33" (.bitInt false 33) (.bitInt false 33),
    prm "types: promote bitInt signed 64" (.bitInt true 64) (.bitInt true 64),
    prm "types: promote bitInt unsigned 64" (.bitInt false 64) (.bitInt false 64),
    -- idempotence and agreement on the promoted value
    eq "types: promote idempotent char"
      (fun _ => Sema.integerPromote (Sema.integerPromote .char)) .int,
    eq "types: promote idempotent bitInt"
      (fun _ => Sema.integerPromote (Sema.integerPromote (.bitInt false 7))) (.bitInt false 7),
    eq "types: promote schar = promote uchar"
      (fun _ => Sema.integerPromote .schar) (Sema.integerPromote .uchar),
    eq "types: promote short = promote ushort"
      (fun _ => Sema.integerPromote .short) (Sema.integerPromote .ushort),
    eq "types: promote bool = promote char"
      (fun _ => Sema.integerPromote .bool) (Sema.integerPromote .char),

    -- ### default argument promotions (§6.5.3.3p7)
    dap "types: argpromote bool" (ai .bool) (ai .int),
    dap "types: argpromote char" (ai .char) (ai .int),
    dap "types: argpromote schar" (ai .schar) (ai .int),
    dap "types: argpromote uchar" (ai .uchar) (ai .int),
    dap "types: argpromote short" (ai .short) (ai .int),
    dap "types: argpromote ushort" (ai .ushort) (ai .int),
    dap "types: argpromote int" (ai .int) (ai .int),
    dap "types: argpromote uint" (ai .uint) (ai .uint),
    dap "types: argpromote long" (ai .long) (ai .long),
    dap "types: argpromote ulong" (ai .ulong) (ai .ulong),
    dap "types: argpromote llong" (ai .llong) (ai .llong),
    dap "types: argpromote ullong" (ai .ullong) (ai .ullong),
    dap "types: argpromote bitInt" (ai (.bitInt true 20)) (ai (.bitInt true 20)),
    dap "types: argpromote float" (af .float) (af .double),
    dap "types: argpromote double" (af .double) (af .double),
    dap "types: argpromote long double" (af .longDouble) (af .longDouble),

    -- ### usual arithmetic conversions: floating ladder (§6.3.1.8)
    ua "types: uac float float" (af .float) (af .float) (af .float),
    ua "types: uac float double" (af .float) (af .double) (af .double),
    ua "types: uac double float" (af .double) (af .float) (af .double),
    ua "types: uac float long double" (af .float) (af .longDouble) (af .longDouble),
    ua "types: uac long double float" (af .longDouble) (af .float) (af .longDouble),
    ua "types: uac double long double" (af .double) (af .longDouble) (af .longDouble),
    ua "types: uac long double double" (af .longDouble) (af .double) (af .longDouble),
    ua "types: uac double double" (af .double) (af .double) (af .double),
    ua "types: uac long double long double" (af .longDouble) (af .longDouble) (af .longDouble),
    ua "types: uac float int" (af .float) (ai .int) (af .float),
    ua "types: uac double uint" (af .double) (ai .uint) (af .double),
    ua "types: uac long double char" (af .longDouble) (ai .char) (af .longDouble),
    ua "types: uac float bitInt" (af .float) (ai (.bitInt true 64)) (af .float),

    -- ### usual arithmetic conversions: standard integer pairs
    ua "types: uac int int" (ai .int) (ai .int) (ai .int),
    ua "types: uac int uint" (ai .int) (ai .uint) (ai .uint),
    ua "types: uac uint int" (ai .uint) (ai .int) (ai .uint),
    ua "types: uac int long" (ai .int) (ai .long) (ai .long),
    ua "types: uac long int" (ai .long) (ai .int) (ai .long),
    ua "types: uac long uint" (ai .long) (ai .uint) (ai .long),
    ua "types: uac uint long" (ai .uint) (ai .long) (ai .long),
    ua "types: uac int ulong" (ai .int) (ai .ulong) (ai .ulong),
    ua "types: uac ulong int" (ai .ulong) (ai .int) (ai .ulong),
    ua "types: uac long ulong" (ai .long) (ai .ulong) (ai .ulong),
    ua "types: uac ulong long" (ai .ulong) (ai .long) (ai .ulong),
    ua "types: uac llong ulong" (ai .llong) (ai .ulong) (ai .ullong),
    ua "types: uac ulong llong" (ai .ulong) (ai .llong) (ai .ullong),
    ua "types: uac int llong" (ai .int) (ai .llong) (ai .llong),
    ua "types: uac llong int" (ai .llong) (ai .int) (ai .llong),
    ua "types: uac uint llong" (ai .uint) (ai .llong) (ai .llong),
    ua "types: uac llong uint" (ai .llong) (ai .uint) (ai .llong),
    ua "types: uac uint uint" (ai .uint) (ai .uint) (ai .uint),
    ua "types: uac ulong ulong" (ai .ulong) (ai .ulong) (ai .ulong),
    ua "types: uac ullong ullong" (ai .ullong) (ai .ullong) (ai .ullong),
    ua "types: uac long long" (ai .long) (ai .long) (ai .long),
    ua "types: uac llong llong" (ai .llong) (ai .llong) (ai .llong),
    ua "types: uac long llong" (ai .long) (ai .llong) (ai .llong),
    ua "types: uac llong long" (ai .llong) (ai .long) (ai .llong),

    -- ### usual arithmetic conversions: sub-int operands promote first
    ua "types: uac char short" (ai .char) (ai .short) (ai .int),
    ua "types: uac short uint" (ai .short) (ai .uint) (ai .uint),
    ua "types: uac bool uint" (ai .bool) (ai .uint) (ai .uint),
    ua "types: uac uchar long" (ai .uchar) (ai .long) (ai .long),
    ua "types: uac schar ulong" (ai .schar) (ai .ulong) (ai .ulong),
    ua "types: uac ushort int" (ai .ushort) (ai .int) (ai .int),
    ua "types: uac char char" (ai .char) (ai .char) (ai .int),
    ua "types: uac bool bool" (ai .bool) (ai .bool) (ai .int),
    ua "types: uac short short" (ai .short) (ai .short) (ai .int),
    ua "types: uac uchar ushort" (ai .uchar) (ai .ushort) (ai .int),

    -- ### usual arithmetic conversions: `_BitInt` pairs (rank 10*N-1)
    ua "types: uac bitInt33s int" (ai (.bitInt true 33)) (ai .int) (ai (.bitInt true 33)),
    ua "types: uac bitInt33u int" (ai (.bitInt false 33)) (ai .int) (ai (.bitInt false 33)),
    ua "types: uac bitInt33s uint" (ai (.bitInt true 33)) (ai .uint) (ai (.bitInt true 33)),
    ua "types: uac bitInt33s long" (ai (.bitInt true 33)) (ai .long) (ai .long),
    ua "types: uac bitInt33s ulong" (ai (.bitInt true 33)) (ai .ulong) (ai .ulong),
    ua "types: uac bitInt70s llong" (ai (.bitInt true 70)) (ai .llong) (ai (.bitInt true 70)),
    ua "types: uac bitInt70s ulong" (ai (.bitInt true 70)) (ai .ulong) (ai (.bitInt true 70)),
    ua "types: uac bitInt64s llong" (ai (.bitInt true 64)) (ai .llong) (ai .llong),
    ua "types: uac bitInt64s ulong" (ai (.bitInt true 64)) (ai .ulong) (ai .ulong),
    ua "types: uac bitInt65s ulong" (ai (.bitInt true 65)) (ai .ulong) (ai (.bitInt true 65)),
    ua "types: uac bitInt20u int" (ai (.bitInt false 20)) (ai .int) (ai .int),
    ua "types: uac bitInt20u bitInt30s" (ai (.bitInt false 20)) (ai (.bitInt true 30)) (ai (.bitInt true 30)),
    ua "types: uac bitInt20s bitInt33u" (ai (.bitInt true 20)) (ai (.bitInt false 33)) (ai (.bitInt false 33)),
    ua "types: uac bitInt20s bitInt30s" (ai (.bitInt true 20)) (ai (.bitInt true 30)) (ai (.bitInt true 30)),
    ua "types: uac bitInt20u bitInt20u" (ai (.bitInt false 20)) (ai (.bitInt false 20)) (ai (.bitInt false 20)),

    -- ### layoutFields: structs without bit-fields
    layoutCase "layout: struct char" false [fld 1 1] [fp 0] 1 1,
    layoutCase "layout: struct char char" false [fld 1 1, fld 1 1] [fp 0, fp 1] 2 1,
    layoutCase "layout: struct char short" false [fld 1 1, fld 2 2] [fp 0, fp 2] 4 2,
    layoutCase "layout: struct char int" false [fld 1 1, fld 4 4] [fp 0, fp 4] 8 4,
    layoutCase "layout: struct char short char" false [fld 1 1, fld 2 2, fld 1 1] [fp 0, fp 2, fp 4] 6 2,
    layoutCase "layout: struct char int char double" false [fld 1 1, fld 4 4, fld 1 1, fld 8 8]
      [fp 0, fp 4, fp 8, fp 16] 24 8,
    layoutCase "layout: struct double char" false [fld 8 8, fld 1 1] [fp 0, fp 8] 16 8,
    layoutCase "layout: struct char double" false [fld 1 1, fld 8 8] [fp 0, fp 8] 16 8,
    layoutCase "layout: struct char short char int" false [fld 1 1, fld 2 2, fld 1 1, fld 4 4]
      [fp 0, fp 2, fp 4, fp 8] 12 4,
    layoutCase "layout: struct long double" false [fld 16 16] [fp 0] 16 16,
    layoutCase "layout: struct char long double" false [fld 1 1, fld 16 16] [fp 0, fp 16] 32 16,

    -- ### layoutFields: unions
    layoutCase "layout: union char int" true [fld 1 1, fld 4 4] [fp 0, fp 0] 4 4,
    layoutCase "layout: union char double" true [fld 1 1, fld 8 8] [fp 0, fp 0] 8 8,
    layoutCase "layout: union char short" true [fld 1 1, fld 2 2] [fp 0, fp 0] 2 2,
    layoutCase "layout: union double long double" true [fld 8 8, fld 16 16] [fp 0, fp 0] 16 16,

    -- ### layoutFields: structs with bit-fields
    layoutCase "layout: struct int:5" false [bfld 4 4 5] [fp 0] 4 4,
    layoutCase "layout: struct int:5 int:5" false [bfld 4 4 5, bfld 4 4 5] [fp 0, fp 0 5] 4 4,
    layoutCase "layout: struct int:30 int:5" false [bfld 4 4 30, bfld 4 4 5] [fp 0, fp 4] 8 4,
    layoutCase "layout: struct int:5 int:0 int:5" false [bfld 4 4 5, zwld 4, bfld 4 4 5]
      [fp 0, fp 4, fp 4] 8 4,
    layoutCase "layout: struct char:7 char:7" false [bfld 1 1 7, bfld 1 1 7] [fp 0, fp 1] 2 1,
    layoutCase "layout: struct short:9 short:7" false [bfld 2 2 9, bfld 2 2 7] [fp 0, fp 0 9] 2 2,
    layoutCase "layout: struct short:9 short:9" false [bfld 2 2 9, bfld 2 2 9] [fp 0, fp 2] 4 2,
    layoutCase "layout: struct char int:5" false [fld 1 1, bfld 4 4 5] [fp 0, fp 0 8] 4 4,
    layoutCase "layout: struct int:5 char" false [bfld 4 4 5, fld 1 1] [fp 0, fp 1] 4 4,
    layoutCase "layout: struct int:5 char int:5" false [bfld 4 4 5, fld 1 1, bfld 4 4 5]
      [fp 0, fp 1, fp 0 16] 4 4,
    layoutCase "layout: struct char char:4 char" false [fld 1 1, bfld 1 1 4, fld 1 1]
      [fp 0, fp 1, fp 2] 3 1,
    layoutCase "layout: struct int:12 int:12 int:12" false [bfld 4 4 12, bfld 4 4 12, bfld 4 4 12]
      [fp 0, fp 0 12, fp 4] 8 4,
    layoutCase "layout: struct long:40 long:40" false [bfld 8 8 40, bfld 8 8 40] [fp 0, fp 8] 16 8,
    layoutCase "layout: struct char short:9" false [fld 1 1, bfld 2 2 9] [fp 0, fp 2] 4 2,
    layoutCase "layout: struct char short:9 char" false [fld 1 1, bfld 2 2 9, fld 1 1]
      [fp 0, fp 2, fp 4] 6 2,
    layoutCase "layout: struct llong:1 char" false [bfld 8 8 1, fld 1 1] [fp 0, fp 1] 8 8,
    layoutCase "layout: struct short char:5" false [fld 2 2, bfld 1 1 5] [fp 0, fp 2] 4 2,
    layoutCase "layout: struct char int:0 char[4]" false [fld 1 1, zwld 4, fld 4 1] [fp 0, fp 4, fp 4] 8 1,
    layoutCase "layout: struct char char:4" false [fld 1 1, bfld 1 1 4] [fp 0, fp 1] 2 1,
    layoutCase "layout: struct int:20 int:20" false [bfld 4 4 20, bfld 4 4 20] [fp 0, fp 4] 8 4,
    layoutCase "layout: struct char:7" false [bfld 1 1 7] [fp 0] 1 1,
    layoutCase "layout: struct short:16" false [bfld 2 2 16] [fp 0] 2 2,
    layoutCase "layout: struct int:32" false [bfld 4 4 32] [fp 0] 4 4,

    -- ### layoutFields: unions with bit-fields
    layoutCase "layout: union int:5 char" true [bfld 4 4 5, fld 1 1] [fp 0, fp 0] 4 4,
    layoutCase "layout: union short:9 char" true [bfld 2 2 9, fld 1 1] [fp 0, fp 0] 2 2,
    layoutCase "layout: union int:5 int:5" true [bfld 4 4 5, bfld 4 4 5] [fp 0, fp 0] 4 4,

    -- ### IntKind.wrap: two's-complement conversion (§6.3.1.3)
    wr "const: wrap uchar 300" .uchar 300 44,
    wr "const: wrap uchar 255" .uchar 255 255,
    wr "const: wrap uchar 256" .uchar 256 0,
    wr "const: wrap uchar -1" .uchar (-1) 255,
    wr "const: wrap schar 200" .schar 200 (-56),
    wr "const: wrap schar 128" .schar 128 (-128),
    wr "const: wrap schar -129" .schar (-129) 127,
    wr "const: wrap char 200" .char 200 (-56),
    wr "const: wrap bool 0" .bool 0 0,
    wr "const: wrap bool 2" .bool 2 1,
    wr "const: wrap bool -1" .bool (-1) 1,
    wr "const: wrap int 2^31" .int 2147483648 (-2147483648),
    wr "const: wrap int -2^31-1" .int (-2147483649) 2147483647,
    wr "const: wrap uint -1" .uint (-1) 4294967295,
    wr "const: wrap uint 2^32" .uint 4294967296 0,
    wr "const: wrap ulong -1" .ulong (-1) 18446744073709551615,
    wr "const: wrap llong -2^63-1" .llong (-9223372036854775809) 9223372036854775807,
    wr "const: wrap short 32768" .short 32768 (-32768),
    wr "const: wrap ushort 65536" .ushort 65536 0,
    wr "const: wrap bitInt12s 2048" (.bitInt true 12) 2048 (-2048),
    wr "const: wrap bitInt12s 4095" (.bitInt true 12) 4095 (-1),
    wr "const: wrap bitInt12s -2049" (.bitInt true 12) (-2049) 2047,
    wr "const: wrap bitInt12u 4096" (.bitInt false 12) 4096 0,
    wr "const: wrap bitInt12u -1" (.bitInt false 12) (-1) 4095,
    wr "const: wrap bitInt33s 2^32" (.bitInt true 33) 4294967296 (-4294967296),

    -- ### evalInt?: constants and casts
    ev "const: eval intConst" (ic 5 .int) (some 5),
    ev "const: eval intConst negative" (ic (-3) .int) (some (-3)),
    ev "const: eval intConst uchar" (ic 44 .uchar) (some 44),
    ev "const: eval cast intToInt uchar" (cst .intToInt (ic 300 .int) (qInt .uchar)) (some 44),
    ev "const: eval cast intToInt uchar 255" (cst .intToInt (ic 255 .int) (qInt .uchar)) (some 255),
    ev "const: eval cast intToInt uint" (cst .intToInt (ic (-1) .int) (qInt .uint)) (some 4294967295),
    ev "const: eval cast intToInt bool" (cst .intToInt (ic 5 .int) (qInt .bool)) (some 1),
    ev "const: eval cast intToInt bool zero" (cst .intToInt (ic 0 .int) (qInt .bool)) (some 0),
    ev "const: eval cast noop" (cst .noop (ic 7 .long) (qInt .long)) (some 7),

    -- ### evalInt?: arithmetic
    ev "const: eval add" (bop .add (ic 2 .int) (ic 3 .int) .int) (some 5),
    ev "const: eval sub" (bop .sub (ic 2 .int) (ic 5 .int) .int) (some (-3)),
    ev "const: eval mul" (bop .mul (ic 100000 .int) (ic 100000 .int) .int) (some 1410065408),
    ev "const: eval add wrap int" (bop .add (ic 2147483647 .int) (ic 1 .int) .int) (some (-2147483648)),
    ev "const: eval add long" (bop .add (ic 2147483647 .int) (ic 1 .int) .long) (some 2147483648),
    ev "const: eval div" (bop .div (ic 7 .int) (ic 2 .int) .int) (some 3),
    ev "const: eval div trunc neg" (bop .div (ic (-7) .int) (ic 2 .int) .int) (some (-3)),
    ev "const: eval div neg neg" (bop .div (ic (-7) .int) (ic (-2) .int) .int) (some 3),
    ev "const: eval mod" (bop .mod (ic (-7) .int) (ic 2 .int) .int) (some (-1)),
    ev "const: eval mod neg divisor" (bop .mod (ic 7 .int) (ic (-2) .int) .int) (some 1),
    ev "const: eval div by zero" (bop .div (ic 1 .int) (ic 0 .int) .int) none,
    ev "const: eval mod by zero" (bop .mod (ic 1 .int) (ic 0 .int) .int) none,
    ev "const: eval div intmin -1" (bop .div (ic (-2147483648) .int) (ic (-1) .int) .int) none,

    -- ### evalInt?: shifts and bit operations
    ev "const: eval shl" (bop .shl (ic 1 .int) (ic 4 .int) .int) (some 16),
    ev "const: eval shl uint" (bop .shl (ic 1 .uint) (ic 31 .uint) .uint) (some 2147483648),
    ev "const: eval shl count >= width" (bop .shl (ic 1 .int) (ic 32 .int) .int) none,
    ev "const: eval shl negative count" (bop .shl (ic 1 .int) (ic (-1) .int) .int) none,
    ev "const: eval shr" (bop .shr (ic 16 .int) (ic 2 .int) .int) (some 4),
    ev "const: eval shr arithmetic" (bop .shr (ic (-16) .int) (ic 2 .int) .int) (some (-4)),
    ev "const: eval shr minus one" (bop .shr (ic (-1) .int) (ic 1 .int) .int) (some (-1)),
    ev "const: eval shr count >= width" (bop .shr (ic 1 .int) (ic 32 .int) .int) none,
    ev "const: eval bitAnd" (bop .bitAnd (ic 6 .int) (ic 3 .int) .int) (some 2),
    ev "const: eval bitXor" (bop .bitXor (ic 6 .int) (ic 3 .int) .int) (some 5),
    ev "const: eval bitOr" (bop .bitOr (ic 6 .int) (ic 3 .int) .int) (some 7),

    -- ### evalInt?: comparisons, logical operators, conditional
    ev "const: eval cmp lt" (cop .lt (ic 2 .int) (ic 3 .int)) (some 1),
    ev "const: eval cmp eq" (cop .eq (ic 2 .int) (ic 3 .int)) (some 0),
    ev "const: eval cmp ge" (cop .ge (ic 2 .int) (ic 3 .int)) (some 0),
    ev "const: eval cmp ne" (cop .ne (ic (-1) .int) (ic 1 .int)) (some 1),
    ev "const: eval neg" (uop .neg (ic 5 .int) .int) (some (-5)),
    ev "const: eval neg intmin" (uop .neg (ic (-2147483648) .int) .int) (some (-2147483648)),
    ev "const: eval bitNot zero" (uop .bitNot (ic 0 .int) .int) (some (-1)),
    ev "const: eval bitNot" (uop .bitNot (ic 5 .int) .int) (some (-6)),
    ev "const: eval logNot zero" (uop .logNot (ic 0 .int) .int) (some 1),
    ev "const: eval logNot" (uop .logNot (ic 5 .int) .int) (some 0),
    ev "const: eval logAnd false" (land (ic 0 .int) (ic 3 .int)) (some 0),
    ev "const: eval logAnd" (land (ic 2 .int) (ic 3 .int)) (some 1),
    ev "const: eval logOr false" (lor (ic 0 .int) (ic 0 .int)) (some 0),
    ev "const: eval logOr" (lor (ic 0 .int) (ic 2 .int)) (some 1),
    ev "const: eval cond then" (condE (ic 1 .int) (ic 2 .int) (ic 3 .int)) (some 2),
    ev "const: eval cond else" (condE (ic 0 .int) (ic 2 .int) (ic 3 .int)) (some 3),

    -- ### evalInt?: non-constant expressions
    ev "const: eval var not const" (TExpr.mk (.var (.local 0)) (qInt .int) {}) none,
    ev "const: eval cast intToFloat not int" (cst .intToFloat (ic 5 .int) (qFloat .float)) none,
    ev "const: eval floatConst not int"
      (TExpr.mk (.floatConst { kind := .float, bits := 0 }) (qFloat .float) {}) none,
    ev "const: eval nested cast add char"
      (cst .intToInt (bop .add (ic 100 .char) (ic 60 .char) .char) (qInt .int)) (some (-96)),
    ev "const: eval add nonconst operand"
      (bop .add (ic 5 .int) (TExpr.mk (.var (.local 0)) (qInt .int) {}) .int) none
  ]

end Tests.Unit.SemaCore
