// FEATURES: lang.gnu.asm-extended
// MODE: run
#include <stdio.h>
int main(void) {
  /* float operand under "=t" with a matching "0" input */
  float f = 2.5f, g = 0.0f;
  __asm__ ("fld1\n\tfaddp" : "=t"(g) : "0"(f));
  int ok1 = (g == 3.5f);
  /* double input, long double output */
  double d = 3.0;
  long double ld = 0.0L;
  __asm__ ("fld1\n\tfmulp\n\tfld1\n\tfaddp" : "=t"(ld) : "0"(d));
  int ok2 = (ld == 4.0L);
  printf("%d %d\n", ok1, ok2);
  return 0;
}
