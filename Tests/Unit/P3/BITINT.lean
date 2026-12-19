/-
  Tests.Unit.P3.BITINT — unit tests of task PH3-BITINT-W1 (group "p3-bitint", ELEC-500 U2/BW1): wide `_BitInt(N)` (N > 64) types, literals, constant folding, conversions and the lowering to limb aggregates and runtime helper calls.
  Case names must start with the prefix "p3-bitint:" (verify_task selects the cases by group).
  CONTRACT STATUS: empty group.
-/
import C23
import C23.Test.Unit

namespace Tests.Unit.P3.BITINT
open C23 C23.Test

def cases : List Case := []

def group : Group := { name := "p3-bitint", cases := cases }

end Tests.Unit.P3.BITINT
