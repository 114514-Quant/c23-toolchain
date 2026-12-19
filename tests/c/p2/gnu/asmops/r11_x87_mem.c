// FEATURES: lang.gnu.asm-extended
// MODE: run
// x87 "t" output on a global and a local, plus an x87 input that is an
// rvalue (materialised into a scratch slot by the generator).
#include <stdio.h>
static long double gld = 1.5L;
int main(void) {
  __asm__ volatile ("fld1\n\tfaddp" : "+t"(gld));
  int ok1 = (gld == 2.5L);
  long double loc = 10.0L;
  double half = 0.5;
  __asm__ volatile ("fld1\n\tfmulp\n\tfld1\n\tfaddp" : "+t"(loc) : "u"(half * 2.0));
  int ok2 = (loc == 11.0L);
  printf("%d %d\n", ok1, ok2);
  return 0;
}
