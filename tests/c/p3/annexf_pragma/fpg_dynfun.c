/* fpg_dynfun
   The same dynamic-mode window applies to user-defined functions:
   a call to a function that itself calls fesetround changes only the
   dynamic rounding mode, and a call to a function that reads the mode
   with fegetround sees the dynamic mode, not the scope's constant
   mode (C23 7.6.2p4). */
// FEATURES: lang.type.float-arith lang.lex.float-hex
// ORACLE: none
#include "fpg_fenv.h"

static void set_up(void) { fesetround(FE_UPWARD); }
static int get_mode(void) { return fegetround(); }

int main(void) {
  volatile double va = 0x1.0000000000000p+0, vb = 0x1.0000000000000p-60;
  double r_after;
  int m_in, m_after;
  {
#pragma STDC FENV_ROUND FE_DOWNWARD
    set_up();
    m_in = get_mode();   /* dynamic mode: FE_UPWARD */
  }
  r_after = va + vb;     /* dynamic UPWARD: 0x1.0000000000001p+0 */
  m_after = get_mode();
  fpg_i("m_in", m_in);
  fpg_d("r_after", r_after);
  fpg_i("m_after", m_after);
  return 0;
}
