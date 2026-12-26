/* fpg_switch
   Well-formed FENV_ACCESS, FP_CONTRACT and CX_LIMITED_RANGE pragmas
   are accepted.  This implementation always has FENV_ACCESS on, never
   contracts (FP_CONTRACT OFF semantics even when ON is requested), and
   may ignore CX_LIMITED_RANGE ON; results stay exactly rounded. */
// FEATURES: lang.type.float-arith lang.lex.float-hex
// ORACLE: none
#pragma STDC FENV_ACCESS ON
#pragma STDC FP_CONTRACT OFF
#pragma STDC CX_LIMITED_RANGE ON
#include "fpg_fenv.h"
int main(void) {
  volatile double va = 0x1.0000000000000p+0, vb = 0x1.0000000000000p-53;
  fpg_d("no_fuse", va + vb);
#pragma STDC FP_CONTRACT ON
  fpg_d("no_fma", va + vb);
  return 0;
}
