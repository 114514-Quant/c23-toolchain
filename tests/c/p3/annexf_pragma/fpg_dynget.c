/* fpg_dynget
   fegetround inside a FENV_ROUND scope returns the dynamic rounding
   mode, not the scope's constant mode (C23 7.6.2p4: function calls
   not listed in the <math.h> table are affected by and only affect
   the dynamic rounding mode).  With no fesetround call in the scope
   the dynamic mode is still the pre-scope one. */
// FEATURES: lang.type.float-arith lang.lex.float-hex
// ORACLE: none
#include "fpg_fenv.h"

int main(void) {
  int m_in, m_after;
  {
#pragma STDC FENV_ROUND FE_DOWNWARD
    m_in = fegetround();  /* dynamic mode: FE_TONEAREST (pre-scope) */
  }
  m_after = fegetround(); /* still FE_TONEAREST */
  fpg_i("m_in", m_in);
  fpg_i("m_after", m_after);
  return 0;
}
