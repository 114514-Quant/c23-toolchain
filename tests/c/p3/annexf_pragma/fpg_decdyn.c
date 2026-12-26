/* fpg_decdyn
   fe_dec_setround inside a FENV_DEC_ROUND scope changes only the
   dynamic decimal rounding mode: fe_dec_getround inside the scope
   returns the value set by the call, and after the scope ends the
   decimal mode is still the one set inside it (C23 7.6.2p4).  Binary
   double arithmetic keeps its default (nearest) results. */
// FEATURES: lang.type.float-arith lang.lex.float-hex
// ORACLE: none
#include "fpg_fenv.h"

int main(void) {
  volatile double va = 0x1.0000000000000p+0, vb = 0x1.0000000000000p-60;
  double r_in;
  int m_in, m_after;
  {
#pragma STDC FENV_DEC_ROUND FE_DEC_DOWNWARD
    fe_dec_setround(FE_DEC_UPWARD);
    m_in = fe_dec_getround();  /* dynamic decimal mode: FE_DEC_UPWARD */
  }
  r_in = va + vb;              /* nearest, unaffected by the decimal mode */
  m_after = fe_dec_getround(); /* still FE_DEC_UPWARD after the scope */
  fpg_d("r_in", r_in);
  fpg_i("m_in", m_in);
  fpg_i("m_after", m_after);
  return 0;
}
