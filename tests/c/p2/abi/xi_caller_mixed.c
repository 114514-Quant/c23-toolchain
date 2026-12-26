// p2/abi/xi_caller_mixed: c23cc callee, clang caller passes 7 ints + 10 doubles
// FEATURES: lang.func.many-args lang.func.float-args
// FILES: aux/xi_caller_mixed.s
#include <stdio.h>
extern long run(void);
long m(long i1, long i2, long i3, long i4, long i5, long i6, long i7,
       double d1, double d2, double d3, double d4, double d5,
       double d6, double d7, double d8, double d9, double d10) {
  return (i1 + 2 * i2 + 3 * i3 + 4 * i4 + 5 * i5 + 6 * i6 + 7 * i7)
       + (long)(d1 + 2 * d2 + 3 * d3 + 4 * d4 + 5 * d5 + 6 * d6 + 7 * d7
                + 8 * d8 + 9 * d9 + 10 * d10);
}
int main(void) {
  long r = run();
  printf("%ld %d\n", r, r == 525);
  return 0;
}
