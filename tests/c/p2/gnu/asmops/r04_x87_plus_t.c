// FEATURES: lang.gnu.asm-extended
// MODE: run
#include <stdio.h>
int main(void) {
  /* "+t": a long double read-modify-write x87 output, loaded before and
     stored back after the body */
  long double x = 4.0L;
  __asm__ volatile ("fld1\n\tfaddp" : "+t"(x));
  int ok1 = (x == 5.0L);
  /* "=t": a write-only x87 output; the body leaves the result on top */
  double r = 0.0;
  __asm__ ("fld1" : "=t"(r));
  int ok2 = (r == 1.0);
  printf("%d %d\n", ok1, ok2);
  return 0;
}
