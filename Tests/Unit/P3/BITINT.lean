/-
  Tests.Unit.P3.BITINT — unit tests of task PH3-BITINT-W1 (group "p3-bitint", ELEC-500 U2/BW1): wide `_BitInt(N)` (N > 64) types — the limb model (`IntKind.isWideBitInt`/`limbs`, ceil(N/64) 64-bit chunks, alignment 8), conversion ranks and the usual arithmetic conversions, and value ranges.
-/
import C23
import C23.Test.Unit

namespace Tests.Unit.P3.BITINT
open C23 C23.Test C23.Sema

/-! ## Helpers -/

private def kWide (w : Nat) : IntKind := IntKind.bitInt true w
private def kWideU (w : Nat) : IntKind := IntKind.bitInt false w

private def test (name : String) (b : Bool) : Case :=
  check name (fun _ => b) "assertion failed"

/-! ## The cases -/

def cases : List Case := [
  -- the wide predicate (N > 64)
  test "p3-bitint: N=64 is not wide" (!IntKind.isWideBitInt (kWide 64)),
  test "p3-bitint: N=65 is wide" (IntKind.isWideBitInt (kWide 65)),
  test "p3-bitint: N=65535 is wide" (IntKind.isWideBitInt (kWide 65535)),
  test "p3-bitint: int is not wide" (!IntKind.isWideBitInt .int),

  -- the limb count: ceil(N/64) 64-bit chunks, 1 for every other kind
  test "p3-bitint: limbs N=128 = 2" (IntKind.limbs (kWide 128) == 2),
  test "p3-bitint: limbs N=65 = 2" (IntKind.limbs (kWide 65) == 2),
  test "p3-bitint: limbs N=64 = 1" (IntKind.limbs (kWide 64) == 1),
  test "p3-bitint: limbs of int = 1" (IntKind.limbs .int == 1),

  -- storage: ceil(N/64) 8-byte limbs, alignment 8
  test "sizeof _BitInt(128) = 16" (IntKind.size (kWide 128) == 16),
  test "sizeof _BitInt(100) = 16" (IntKind.size (kWide 100) == 16),
  test "sizeof _BitInt(65535) = 8192" (IntKind.size (kWide 65535) == 8192),
  test "width of _BitInt(128) = 128" (IntKind.width (kWide 128) == 128),

  -- rank (§6.3.1.1): 10*N-1, below a standard type of the same width
  test "rank _BitInt(64) below long" (IntKind.rank (kWide 64) < IntKind.rank .long),
  test "rank _BitInt(128) above long long" (IntKind.rank (kWide 128) > IntKind.rank .llong),

  -- usual arithmetic conversions (§6.3.1.8)
  test "uac wide signed + int = wide" (uacInt (kWide 128) .int == kWide 128),
  test "uac int + wide signed = wide" (uacInt .int (kWide 128) == kWide 128),
  test "uac wide signed + wide unsigned = unsigned" (uacInt (kWide 128) (kWideU 128) == kWideU 128),
  test "uac narrow bitint + int = int" (uacInt (kWide 32) .int == .int),
  test "uac wide + itself = itself" (uacInt (kWide 100) (kWide 100) == kWide 100),

  -- value range and two's-complement wrap
  test "minVal _BitInt(128) = -2^127" (IntKind.minVal (kWide 128) == -(2 : Int) ^ 127),
  test "maxVal _BitInt(128) = 2^127-1" (IntKind.maxVal (kWide 128) == (2 : Int) ^ 127 - 1),
  test "2^98 in range of _BitInt(100)" (IntKind.inRange (kWide 100) ((2 : Int) ^ 98)),
  test "2^99 out of range of _BitInt(100)" (!IntKind.inRange (kWide 100) ((2 : Int) ^ 99)),
  test "wrap unsigned _BitInt(100)" (IntKind.wrap (kWideU 100) ((2 : Int) ^ 100 + 1) == 1),
]

def group : Group := { name := "p3-bitint", cases := cases }

end Tests.Unit.P3.BITINT
