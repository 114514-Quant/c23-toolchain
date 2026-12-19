// p2/abi/self_longdouble_stack: 10 long double args (x87, stack passing)
// FEATURES: lang.type.long-double lang.func.many-args
#include <stdio.h>
static long double ld10(long double a1, long double a2, long double a3, long double a4,
                        long double a5, long double a6, long double a7, long double a8,
                        long double a9, long double a10) {
  return a1 + 2*a2 + 3*a3 + 4*a4 + 5*a5 + 6*a6 + 7*a7 + 8*a8 + 9*a9 + 10*a10;
}
int main(void) {
  long double r = ld10(1, 2, 3, 4, 5, 6, 7, 8, 9, 10);
  printf("%ld %d\n", (long)r, r == 385.0L);
  return 0;
}
