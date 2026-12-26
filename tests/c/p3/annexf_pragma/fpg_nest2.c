/* fpg_nest2
   Nested FENV_ROUND scopes with fesetround calls: a call inside the
   inner scope runs in and updates the dynamic rounding mode held by
   the outermost scope's saved value, while the innermost scope's
   constant mode is restored after the call; each scope exit restores
   the (possibly updated) dynamic mode (C23 7.6.2p4). */
// FEATURES: lang.type.float-arith lang.lex.float-hex
// ORACLE: none
#include "fpg_fenv.h"

int main(void) {
  volatile double va = 0x1.0000000000000p+0, vb = 0x1.0000000000000p-60;
  double r_in, r_mid, r_out;
  int m_in, m_out;
  {
#pragma STDC FENV_ROUND FE_DOWNWARD
    fesetround(FE_UPWARD);
    {
#pragma STDC FENV_ROUND FE_UPWARD
      fesetround(FE_DOWNWARD);
      r_in = va + vb;    /* inner constant UPWARD: 0x1.0000000000001p+0 */
      m_in = fegetround(); /* dynamic mode: FE_DOWNWARD */
    }
    r_mid = va + vb;     /* outer constant DOWNWARD: 0x1p+0 */
  }
  r_out = va + vb;       /* dynamic DOWNWARD: 0x1p+0 */
  m_out = fegetround();  /* FE_DOWNWARD */
  fpg_d("r_in", r_in);
  fpg_i("m_in", m_in);
  fpg_d("r_mid", r_mid);
  fpg_d("r_out", r_out);
  fpg_i("m_out", m_out);
  return 0;
}
