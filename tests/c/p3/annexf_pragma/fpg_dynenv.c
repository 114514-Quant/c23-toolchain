/* fpg_dynenv
   fegetenv / fesetenv inside a FENV_ROUND scope observe and restore
   the dynamic rounding mode: the environment captured inside the
   scope holds the mode set by fesetround, and restoring it after the
   scope puts that mode back (C23 7.6.2p4: function calls not listed
   in the <math.h> table are affected by and only affect the dynamic
   rounding mode). */
// FEATURES: lang.type.float-arith lang.lex.float-hex
// ORACLE: none
#include "fpg_fenv.h"

int main(void) {
  volatile double va = 0x1.0000000000000p+0, vb = 0x1.0000000000000p-60;
  fpg_fenv_t env;
  int m1, m2;
  {
#pragma STDC FENV_ROUND FE_DOWNWARD
    fesetround(FE_UPWARD);
    fegetenv(&env);      /* captures the dynamic mode FE_UPWARD */
  }
  m1 = fegetround();     /* FE_UPWARD */
  fesetenv(&env);        /* restore the captured environment */
  m2 = fegetround();     /* FE_UPWARD again */
  fpg_i("m1", m1);
  fpg_i("m2", m2);
  return 0;
}
